#include "pdf_forensics.hpp"

#include <qpdf/QPDFObjectHandle.hh>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <exception>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sy {
namespace {

constexpr std::size_t maxStartXrefSearchBytes = 1024 * 1024;
constexpr std::size_t maxStartXrefEntryBytes = 128;
constexpr std::size_t maxXrefDictionarySearchBytes = 16 * 1024 * 1024;
constexpr std::size_t maxXrefStreamHeaderBytes = 4096;
constexpr std::size_t maxRevisionCount = 64;
constexpr std::size_t maxFieldNodes = 4096;
constexpr std::size_t maxSignatures = 32;
constexpr std::size_t maxByteRangeValues = 32;

bool isPdfWhitespace(char c)
{
    return c == '\0' || c == '\t' || c == '\n' || c == '\f' || c == '\r' || c == ' ';
}

bool isPdfDelimiter(char c)
{
    return isPdfWhitespace(c) || c == '(' || c == ')' || c == '<' || c == '>' || c == '[' || c == ']' ||
        c == '{' || c == '}' || c == '/' || c == '%';
}

std::size_t skipWhitespaceAndComments(std::string_view data, std::size_t position, std::size_t end)
{
    end = std::min(end, data.size());
    while (position < end) {
        if (isPdfWhitespace(data[position])) {
            ++position;
            continue;
        }
        if (data[position] == '%') {
            while (position < end && data[position] != '\n' && data[position] != '\r') ++position;
            continue;
        }
        break;
    }
    return position;
}

std::size_t skipWhitespaceAndCommentsBeforeEof(std::string_view data, std::size_t position, std::size_t end)
{
    end = std::min(end, data.size());
    while (position < end) {
        if (isPdfWhitespace(data[position])) {
            ++position;
            continue;
        }
        if (end - position >= 5 && data.substr(position, 5) == "%%EOF") break;
        if (data[position] == '%') {
            while (position < end && data[position] != '\n' && data[position] != '\r') ++position;
            continue;
        }
        break;
    }
    return position;
}

bool hasKeywordAt(std::string_view data, std::size_t position, std::string_view keyword)
{
    if (position > data.size() || keyword.size() > data.size() - position ||
        data.substr(position, keyword.size()) != keyword) {
        return false;
    }
    return (position == 0 || isPdfDelimiter(data[position - 1])) &&
        (position + keyword.size() == data.size() || isPdfDelimiter(data[position + keyword.size()]));
}

std::optional<std::size_t> findLatestStartXref(std::string_view data)
{
    const auto lowerBound = data.size() > maxStartXrefSearchBytes ? data.size() - maxStartXrefSearchBytes : 0;
    std::size_t searchBefore = data.size();
    while (searchBefore > lowerBound) {
        const auto position = data.rfind("startxref", searchBefore - 1);
        if (position == std::string_view::npos || position < lowerBound) break;
        if (hasKeywordAt(data, position, "startxref")) {
            const auto entryEnd = position + std::min(maxStartXrefEntryBytes, data.size() - position);
            auto cursor = skipWhitespaceAndComments(data, position + std::string_view("startxref").size(), entryEnd);
            const auto digitsBegin = cursor;
            while (cursor < entryEnd && data[cursor] >= '0' && data[cursor] <= '9') ++cursor;
            if (cursor > digitsBegin) {
                std::uint64_t offset{};
                const auto parsed = std::from_chars(data.data() + digitsBegin, data.data() + cursor, offset);
                auto tail = skipWhitespaceAndCommentsBeforeEof(data, cursor, entryEnd);
                if (parsed.ec == std::errc{} && hasKeywordAt(data, tail, "%%EOF") &&
                    offset < data.size()) {
                    return static_cast<std::size_t>(offset);
                }
            }
        }
        if (position == 0) break;
        searchBefore = position;
    }
    return std::nullopt;
}

std::optional<std::string_view> dictionaryAt(std::string_view data, std::size_t start, std::size_t end)
{
    if (start >= end || end > data.size() || end - start < 4 || data.substr(start, 2) != "<<") return std::nullopt;
    std::size_t depth = 1;
    int literalDepth = 0;
    bool escaped = false;
    bool inHexString = false;
    bool inComment = false;

    for (std::size_t position = start + 2; position < end; ++position) {
        const char c = data[position];
        if (inComment) {
            if (c == '\n' || c == '\r') inComment = false;
            continue;
        }
        if (literalDepth > 0) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '(') {
                ++literalDepth;
            } else if (c == ')') {
                --literalDepth;
            }
            continue;
        }
        if (inHexString) {
            if (c == '>') inHexString = false;
            continue;
        }
        if (c == '%') {
            inComment = true;
        } else if (c == '(') {
            literalDepth = 1;
        } else if (c == '<' && position + 1 < end && data[position + 1] == '<') {
            ++depth;
            ++position;
        } else if (c == '<') {
            inHexString = true;
        } else if (c == '>' && position + 1 < end && data[position + 1] == '>') {
            if (--depth == 0) return data.substr(start, position + 2 - start);
            ++position;
        }
    }
    return std::nullopt;
}

std::optional<std::string_view> nextToken(std::string_view data, std::size_t& position, std::size_t end)
{
    position = skipWhitespaceAndComments(data, position, end);
    if (position >= end) return std::nullopt;
    const auto start = position;
    while (position < end && !isPdfDelimiter(data[position])) ++position;
    if (position == start) return std::nullopt;
    return data.substr(start, position - start);
}

struct ParsedRevisionDictionary {
    QPDFObjectHandle object;
    bool crossReferenceStream{};
    bool hybrid{};
    std::size_t bytesScanned{};
};

bool unsignedInteger(QPDFObjectHandle object, std::uint64_t& value)
{
    unsigned long long parsed{};
    if (!object.isInteger() || object.getIntValue() < 0 || !object.getValueAsUInt(parsed)) return false;
    value = static_cast<std::uint64_t>(parsed);
    return true;
}

std::optional<ParsedRevisionDictionary> parseRevisionDictionary(
    std::string_view data, std::size_t xrefOffset, std::size_t scanBudgetRemaining, QPDF* context)
{
    if (!context || xrefOffset >= data.size() || scanBudgetRemaining == 0) return std::nullopt;
    const auto searchEnd = xrefOffset + std::min({maxXrefDictionarySearchBytes, scanBudgetRemaining, data.size() - xrefOffset});
    auto cursor = skipWhitespaceAndComments(data, xrefOffset, searchEnd);
    std::optional<std::string_view> text;
    bool isStream = false;

    if (hasKeywordAt(data, cursor, "xref")) {
        cursor = skipWhitespaceAndComments(data, cursor + 4, searchEnd);
        std::size_t trailerPosition = std::string_view::npos;
        while (cursor < searchEnd) {
            const auto relative = data.substr(cursor, searchEnd - cursor).find("trailer");
            if (relative == std::string_view::npos) break;
            const auto candidate = cursor + relative;
            if (candidate + 7 < searchEnd && hasKeywordAt(data, candidate, "trailer")) {
                trailerPosition = candidate;
                break;
            }
            cursor = candidate + 7;
        }
        if (trailerPosition == std::string_view::npos) return std::nullopt;
        cursor = skipWhitespaceAndComments(data, trailerPosition + 7, searchEnd);
        text = dictionaryAt(data, cursor, searchEnd);
    } else {
        // A cross-reference stream is an indirect object at startxref. Read only its short
        // object header and dictionary; the stream payload is deliberately never decoded.
        const auto headerEnd = xrefOffset + std::min({maxXrefStreamHeaderBytes, scanBudgetRemaining, data.size() - xrefOffset});
        const auto objectNumber = nextToken(data, cursor, headerEnd);
        const auto generation = nextToken(data, cursor, headerEnd);
        const auto objectKeyword = nextToken(data, cursor, headerEnd);
        if (!objectNumber || !generation || !objectKeyword || *objectKeyword != "obj") return std::nullopt;
        cursor = skipWhitespaceAndComments(data, cursor, headerEnd);
        text = dictionaryAt(data, cursor, headerEnd);
        isStream = true;
    }

    if (!text) return std::nullopt;
    try {
        auto object = QPDFObjectHandle::parse(context, std::string(*text), "PDF cross-reference dictionary");
        if (!object.isDictionary()) return std::nullopt;
        const bool xrefStream = isStream && object.getKey("/Type").isNameAndEquals("/XRef");
        if (isStream && !xrefStream) return std::nullopt;
        const auto dictionaryEnd = static_cast<std::size_t>(text->data() - data.data()) + text->size();
        return ParsedRevisionDictionary{object, xrefStream, object.hasKey("/XRefStm"), dictionaryEnd - xrefOffset};
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void appendBounded(std::vector<std::string>& values, std::string value, std::size_t limit, bool& truncated)
{
    if (values.size() < limit) values.push_back(std::move(value));
    else truncated = true;
}

EngineResult inspectRevisionChain(QPDFObjectHandle trailer,
                                  std::span<const std::uint8_t> bytes,
                                  QPDF* context)
{
    const auto started = std::chrono::steady_clock::now();
    EngineResult result;
    result.id = "pdf-revision-chain";
    result.version = "1.0";
    result.status = EngineStatus::analyzed;
    result.settings = {{"source", "Original PDF bytes"},
                       {"max_revisions", std::to_string(maxRevisionCount)},
                       {"startxref_search_bytes", std::to_string(maxStartXrefSearchBytes)},
                       {"max_total_xref_scan_bytes", std::to_string(maxXrefDictionarySearchBytes)}};
    result.limitations = {"An incremental revision is not by itself evidence of alteration; signatures, annotations, and ordinary saves can append revisions.",
                          "Older object versions are not reconstructed or compared; only the bounded /Prev cross-reference chain is reported.",
                          "The final startxref search is bounded to the last 1 MiB of the original file."};

    const std::string_view source(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    const auto latest = findLatestStartXref(source);
    if (!latest || !context) {
        result.status = EngineStatus::insufficient_input;
        result.evidence.emplace_back("Could not locate a bounded final startxref pointer and parse context.");
        result.limitations.emplace_back("The PDF parser accepted the document, but the revision chain could not be independently enumerated from its original bytes.");
    } else {
        std::vector<std::size_t> revisions;
        std::vector<std::string> revisionTypes;
        std::vector<std::uint64_t> seen;
        std::optional<std::uint64_t> current = static_cast<std::uint64_t>(*latest);
        std::size_t totalXrefBytesScanned = 0;
        bool incomplete = false;
        bool truncated = false;
        bool latestCrossCheckDone = false;

        while (current && revisions.size() < maxRevisionCount) {
            if (*current >= bytes.size() || std::find(seen.begin(), seen.end(), *current) != seen.end()) {
                incomplete = true;
                result.limitations.emplace_back("The /Prev chain contains an out-of-range or repeated cross-reference offset.");
                break;
            }
            seen.push_back(*current);
            const auto parsed = parseRevisionDictionary(source,
                                                        static_cast<std::size_t>(*current),
                                                        maxXrefDictionarySearchBytes - totalXrefBytesScanned,
                                                        context);
            if (!parsed) {
                incomplete = true;
                result.evidence.emplace_back("Could not parse bounded cross-reference dictionary at byte=" + std::to_string(*current));
                result.limitations.emplace_back("The revision count is partial because a cross-reference dictionary could not be parsed within the total scan bound.");
                break;
            }

            totalXrefBytesScanned += parsed->bytesScanned;
            revisions.push_back(static_cast<std::size_t>(*current));
            revisionTypes.push_back(parsed->crossReferenceStream ? "xref-stream" : parsed->hybrid ? "hybrid-xref" : "classic-xref");
            if (!latestCrossCheckDone) {
                latestCrossCheckDone = true;
                const auto qpdfPrev = trailer.getKey("/Prev");
                const auto rawHasPrev = parsed->object.hasKey("/Prev");
                std::uint64_t rawPrevValue{};
                std::uint64_t qpdfPrevValue{};
                const bool rawPrevValid = rawHasPrev && unsignedInteger(parsed->object.getKey("/Prev"), rawPrevValue);
                const bool qpdfPrevValid = unsignedInteger(qpdfPrev, qpdfPrevValue);
                if (rawHasPrev != qpdfPrev.isInteger()) {
                    incomplete = true;
                    result.limitations.emplace_back("The final /Prev entry in the original byte stream differs from QPDF's parsed trailer view.");
                    break;
                }
                if (rawHasPrev && (!rawPrevValid || !qpdfPrevValid)) {
                    incomplete = true;
                    result.limitations.emplace_back("The final /Prev entry is negative or outside the supported unsigned integer range.");
                    break;
                }
                if (rawHasPrev && rawPrevValue != qpdfPrevValue) {
                    incomplete = true;
                    result.limitations.emplace_back("The final /Prev entry in the original byte stream differs from QPDF's parsed trailer view.");
                    break;
                }
            }

            if (!parsed->object.hasKey("/Prev")) {
                current.reset();
                break;
            }
            std::uint64_t previousOffset{};
            if (!unsignedInteger(parsed->object.getKey("/Prev"), previousOffset)) {
                incomplete = true;
                result.limitations.emplace_back("A /Prev value is not an unsigned integer cross-reference offset.");
                break;
            }
            if (previousOffset >= *current) {
                incomplete = true;
                result.limitations.emplace_back("A /Prev value does not point to an earlier byte offset.");
                break;
            }
            current = previousOffset;
        }
        if (current && revisions.size() >= maxRevisionCount) {
            incomplete = true;
            truncated = true;
            result.limitations.emplace_back("Revision traversal stopped at the configured 64-entry bound.");
        }

        for (std::size_t i = 0; i < revisions.size(); ++i) {
            appendBounded(result.evidence,
                          "revision[" + std::to_string(i + 1) + "] startxref=" + std::to_string(revisions[i]) +
                              " type=" + revisionTypes[i],
                          64,
                          truncated);
        }
        result.evidence.insert(result.evidence.begin(),
                               "parsed_revision_count=" + std::to_string(revisions.size()) +
                                   " file_bytes=" + std::to_string(bytes.size()));
        if (revisions.empty()) {
            result.status = EngineStatus::insufficient_input;
            result.evidence.emplace_back("No revision entry was recovered from the final startxref pointer.");
        } else if (incomplete) {
            result.status = EngineStatus::insufficient_input;
        }
        if (truncated) result.limitations.emplace_back("Revision evidence was capped to a bounded number of entries.");
    }

    result.elapsed_ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count());
    return result;
}

std::string byteRangeEvidence(QPDFObjectHandle signature,
                              std::size_t fileSize,
                              std::size_t signatureIndex,
                              std::vector<std::string>& limitations,
                              bool& limitationTruncated)
{
    const auto range = signature.getKey("/ByteRange");
    const auto prefix = "signature[" + std::to_string(signatureIndex) + "] ";
    if (!range.isArray()) return prefix + "ByteRange missing or not an array";
    const auto itemCount = range.getArrayNItems();
    if (itemCount < 4 || itemCount % 2 != 0 || static_cast<std::size_t>(itemCount) > maxByteRangeValues) {
        return prefix + "ByteRange shape invalid; values=" + std::to_string(itemCount);
    }

    std::uint64_t totalCovered = 0;
    std::uint64_t previousEnd = 0;
    std::uint64_t lastEnd = 0;
    std::uint64_t gapBytes = 0;
    std::size_t pairCount = 0;
    for (int i = 0; i < itemCount; i += 2) {
        std::uint64_t start{};
        std::uint64_t length{};
        if (!unsignedInteger(range.getArrayItem(i), start) || !unsignedInteger(range.getArrayItem(i + 1), length)) {
            return prefix + "ByteRange contains a non-integer, negative, or out-of-range value";
        }
        if ((i == 0 && start != 0) || start > fileSize || length > fileSize - start || (i > 0 && start < previousEnd)) {
            return prefix + "ByteRange has an invalid start, overlap, or range beyond the current file";
        }
        if (start > previousEnd) gapBytes += start - previousEnd;
        if (length > std::numeric_limits<std::uint64_t>::max() - totalCovered) {
            return prefix + "ByteRange covered-length arithmetic overflow";
        }
        totalCovered += length;
        previousEnd = start + length;
        lastEnd = previousEnd;
        ++pairCount;
    }

    const auto uncoveredTail = static_cast<std::uint64_t>(fileSize) - lastEnd;
    const auto uncoveredBytes = static_cast<std::uint64_t>(fileSize) - totalCovered;
    if (uncoveredTail > 0) {
        appendBounded(limitations,
                      "Some bytes follow this signature's final ByteRange segment; they can belong to a later incremental revision and are not by themselves evidence of tampering.",
                      32,
                      limitationTruncated);
    }
    return prefix + "ByteRange numeric ranges in-bounds; segments=" + std::to_string(pairCount) +
        " covered-by-this-signature=" + std::to_string(totalCovered) + " file_bytes=" + std::to_string(fileSize) +
        " uncovered_gap_bytes=" + std::to_string(gapBytes) + " uncovered_bytes=" + std::to_string(uncoveredBytes) +
        " uncovered_tail_bytes=" + std::to_string(uncoveredTail);
}

EngineResult inspectSignatureRanges(QPDFObjectHandle root, std::size_t fileSize)
{
    const auto started = std::chrono::steady_clock::now();
    EngineResult result;
    result.id = "pdf-signature-byte-range";
    result.version = "1.0";
    result.status = EngineStatus::analyzed;
    result.settings = {{"source", "Current QPDF AcroForm field tree"},
                       {"max_field_nodes", std::to_string(maxFieldNodes)},
                       {"max_signatures", std::to_string(maxSignatures)},
                       {"max_byte_range_values", std::to_string(maxByteRangeValues)}};
    result.limitations = {"ByteRange numeric structure is checked only; its omitted gap is not matched to /Contents. CMS digest/signature, certificate chain, trust time, revocation, and signer identity are not validated.",
                          "Only signature dictionaries reachable from the current AcroForm field tree are examined.",
                          "A structurally valid ByteRange does not establish that its signature is cryptographically valid or trusted."};
    bool limitationTruncated = false;
    bool evidenceTruncated = false;
    std::vector<QPDFObjectHandle> seenFields;
    std::vector<QPDFObjectHandle> seenSignatures;
    struct PendingField {
        QPDFObjectHandle object;
        bool inheritedSignature{};
    };
    std::vector<PendingField> pending;
    std::size_t visited = 0;
    std::size_t signatureFields = 0;
    std::size_t signatureDictionaries = 0;
    bool treeIncomplete = false;
    bool signatureLimitReached = false;

    const auto form = root.getKey("/AcroForm");
    const auto fields = form.isDictionary() ? form.getKey("/Fields") : QPDFObjectHandle::newNull();
    if (!form.isDictionary()) {
        result.evidence.emplace_back("No AcroForm dictionary is reachable from the current PDF catalog.");
    } else if (!fields.isArray()) {
        result.evidence.emplace_back("The current AcroForm has no readable /Fields array.");
        treeIncomplete = true;
        appendBounded(result.limitations,
                      "The AcroForm field tree is malformed or unavailable; signature-field inspection is incomplete.",
                      32,
                      limitationTruncated);
    } else {
        const auto fieldCount = fields.getArrayNItems();
        if (fieldCount > static_cast<int>(maxFieldNodes)) treeIncomplete = true;
        const auto initialCount = std::min(fieldCount, static_cast<int>(maxFieldNodes));
        for (int i = 0; i < initialCount; ++i) pending.push_back({fields.getArrayItem(i), false});

        while (!pending.empty() && visited < maxFieldNodes) {
            auto item = std::move(pending.back());
            pending.pop_back();
            if (!item.object.isDictionary()) {
                treeIncomplete = true;
                continue;
            }
            if (std::any_of(seenFields.begin(), seenFields.end(), [&](const auto& seen) { return seen.isSameObjectAs(item.object); })) {
                treeIncomplete = true;
                continue;
            }
            seenFields.push_back(item.object);
            ++visited;

            const auto fieldType = item.object.getKey("/FT");
            const bool signatureField = item.inheritedSignature || fieldType.isNameAndEquals("/Sig");
            const auto value = item.object.getKey("/V");
            const auto kids = item.object.getKey("/Kids");
            const bool hasFieldChildren = kids.isArray() && kids.getArrayNItems() > 0;
            const bool signatureDictionary = value.isDictionary() &&
                (value.getKey("/Type").isNameAndEquals("/Sig") || value.hasKey("/ByteRange"));
            if (signatureDictionary) {
                ++signatureFields;
                if (std::none_of(seenSignatures.begin(), seenSignatures.end(), [&](const auto& seen) {
                        return seen.isSameObjectAs(value);
                    })) {
                    if (seenSignatures.size() >= maxSignatures) {
                        signatureLimitReached = true;
                    } else {
                        seenSignatures.push_back(value);
                        ++signatureDictionaries;
                        appendBounded(result.evidence,
                                      byteRangeEvidence(value, fileSize, signatureDictionaries, result.limitations, limitationTruncated),
                                      64,
                                      evidenceTruncated);
                    }
                }
            } else if (fieldType.isNameAndEquals("/Sig") && !hasFieldChildren) {
                ++signatureFields;
                if (!value.isDictionary()) {
                    appendBounded(result.evidence,
                                  "signature_field[" + std::to_string(signatureFields) + "] has no populated signature dictionary",
                                  64,
                                  evidenceTruncated);
                } else {
                    treeIncomplete = true;
                    appendBounded(result.evidence,
                                  "signature_field[" + std::to_string(signatureFields) + "] has an unrecognized signature value dictionary",
                                  64,
                                  evidenceTruncated);
                }
            }

            if (kids.isArray()) {
                const auto childCount = kids.getArrayNItems();
                if (childCount > static_cast<int>(maxFieldNodes - std::min(visited + pending.size(), maxFieldNodes))) {
                    treeIncomplete = true;
                }
                const auto room = maxFieldNodes - std::min(visited + pending.size(), maxFieldNodes);
                const auto appendCount = std::min(childCount, static_cast<int>(room));
                for (int i = 0; i < appendCount; ++i) pending.push_back({kids.getArrayItem(i), signatureField});
            } else if (item.object.hasKey("/Kids")) {
                treeIncomplete = true;
            }
        }
        if (!pending.empty()) treeIncomplete = true;
    }

    result.evidence.insert(result.evidence.begin(),
                           "signature_fields_seen=" + std::to_string(signatureFields) +
                               " signature_dictionaries_checked=" + std::to_string(signatureDictionaries) +
                               " field_nodes_visited=" + std::to_string(visited));
    if (signatureDictionaries == 0 && signatureFields == 0 && form.isDictionary()) {
        appendBounded(result.evidence, "No populated signature dictionary was found in the accessible field tree.", 64, evidenceTruncated);
    }
    if (treeIncomplete) {
        result.status = EngineStatus::insufficient_input;
        appendBounded(result.limitations,
                      "Field-tree traversal was partial because of malformed references, cycles, or the configured node bound.",
                      32,
                      limitationTruncated);
    }
    if (signatureLimitReached) {
        result.status = EngineStatus::insufficient_input;
        appendBounded(result.limitations, "Signature inspection reached the configured 32-signature bound.", 32, limitationTruncated);
    }
    if (evidenceTruncated) appendBounded(result.limitations, "Signature evidence was capped to a bounded number of entries.", 32, limitationTruncated);
    if (limitationTruncated) result.limitations.emplace_back("Some limitation messages were omitted by the output cap.");
    result.elapsed_ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count());
    return result;
}

} // namespace

void inspectPdfForensics(QPDFObjectHandle trailer,
                         QPDFObjectHandle root,
                         QPDF* parserContext,
                         std::span<const std::uint8_t> originalBytes,
                         std::vector<EngineResult>& results)
{
    try {
        results.push_back(inspectRevisionChain(trailer, originalBytes, parserContext));
    } catch (const std::exception&) {
        EngineResult result;
        result.id = "pdf-revision-chain";
        result.version = "1.0";
        result.status = EngineStatus::insufficient_input;
        result.evidence.emplace_back("Bounded revision-chain inspection did not complete.");
        result.limitations.emplace_back("The PDF parser accepted the document, but an internal parser operation prevented independent revision-chain inspection.");
        results.push_back(std::move(result));
    }
    try {
        results.push_back(inspectSignatureRanges(root, originalBytes.size()));
    } catch (const std::exception&) {
        EngineResult result;
        result.id = "pdf-signature-byte-range";
        result.version = "1.0";
        result.status = EngineStatus::insufficient_input;
        result.evidence.emplace_back("Bounded AcroForm signature inspection did not complete.");
        result.limitations.emplace_back("The current PDF field tree could not be fully inspected; signature validity and trust are not established.");
        results.push_back(std::move(result));
    }
}

} // namespace sy
