#include "worker_protocol.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sy::worker {
namespace {
constexpr std::size_t frameHeaderBytes = 5;
constexpr std::size_t maxPages = 50;
constexpr std::size_t maxRegions = 250000;
constexpr std::size_t maxDocumentNotes = 128;
constexpr std::size_t maxPageNotes = 64;
constexpr std::size_t maxNoteBytes = 4096;
constexpr std::size_t maxFormatBytes = 16;
constexpr std::size_t maxHashBytes = 64;
constexpr std::size_t maxEngineResults = 128;
constexpr std::size_t maxEngineEvidence = 64;
constexpr std::size_t maxEngineLimitations = 32;
constexpr std::size_t maxEngineSettings = 32;
constexpr std::size_t maxEngineFieldBytes = 4096;
constexpr std::size_t maxEngineMetadataBytes = 1024 * 1024;
constexpr std::size_t maxBarcodePayloads = 64;
constexpr std::size_t maxBarcodePreviewBytesPerSymbol = 2048;
constexpr std::size_t maxBarcodeHashBytes = 16 * 1024;

void ensureAppendSpace(const std::vector<std::uint8_t>& out, std::size_t length) {
    if (out.size() > maxFramePayload || length > maxFramePayload - out.size())
        throw std::runtime_error("Worker message exceeds its size limit");
}

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    ensureAppendSpace(out, 4);
    for (unsigned shift = 0; shift < 32; shift += 8) out.push_back(static_cast<std::uint8_t>(value >> shift));
}

void appendU64(std::vector<std::uint8_t>& out, std::uint64_t value) {
    ensureAppendSpace(out, 8);
    for (unsigned shift = 0; shift < 64; shift += 8) out.push_back(static_cast<std::uint8_t>(value >> shift));
}

void appendBytes(std::vector<std::uint8_t>& out, std::span<const std::uint8_t> bytes) {
    ensureAppendSpace(out, bytes.size());
    out.insert(out.end(), bytes.begin(), bytes.end());
}

void appendString(std::vector<std::uint8_t>& out, std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.size() > std::numeric_limits<std::uint32_t>::max() ||
        value.find('\0') != std::string_view::npos)
        throw std::runtime_error("Worker string exceeds its size limit");
    appendU32(out, static_cast<std::uint32_t>(value.size()));
    appendBytes(out, std::span(reinterpret_cast<const std::uint8_t*>(value.data()), value.size()));
}

std::uint32_t readU32(std::span<const std::uint8_t> bytes, std::size_t& offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4) throw std::runtime_error("Truncated worker message");
    const auto value = std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8) |
                       (std::uint32_t(bytes[offset + 2]) << 16) | (std::uint32_t(bytes[offset + 3]) << 24);
    offset += 4;
    return value;
}

std::uint64_t readU64(std::span<const std::uint8_t> bytes, std::size_t& offset) {
    if (offset > bytes.size() || bytes.size() - offset < 8) throw std::runtime_error("Truncated worker message");
    std::uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) value |= std::uint64_t(bytes[offset + i]) << (8 * i);
    offset += 8;
    return value;
}

std::string readString(std::span<const std::uint8_t> bytes, std::size_t& offset, std::size_t limit) {
    const auto length = readU32(bytes, offset);
    if (length > limit || offset > bytes.size() || bytes.size() - offset < length)
        throw std::runtime_error("Invalid worker string length");
    std::string result(reinterpret_cast<const char*>(bytes.data() + offset), length);
    if (result.find('\0') != std::string::npos) throw std::runtime_error("NUL in worker string");
    offset += length;
    return result;
}

std::string pathUtf8(const std::filesystem::path& path) {
    const auto bytes = path.u8string();
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

std::filesystem::path pathFromUtf8(std::string_view bytes) {
    std::u8string value;
    value.reserve(bytes.size());
    for (const unsigned char byte : bytes) value.push_back(static_cast<char8_t>(byte));
    return std::filesystem::path(std::move(value));
}

void checkCount(std::uint32_t count, std::size_t cap, std::size_t remaining, std::size_t minimumBytes) {
    if (count > cap || (minimumBytes && count > remaining / minimumBytes))
        throw std::runtime_error("Invalid worker collection length");
}

void checkImage(const Image& image, std::size_t cap) {
    if (image.w <= 0 || image.h <= 0 || image.w > 1200 || image.h > 1200)
        throw std::runtime_error("Invalid worker preview dimensions");
    const auto size = std::uint64_t(image.w) * std::uint64_t(image.h) * 3;
    if (size > cap || size != image.rgb.size()) throw std::runtime_error("Invalid worker preview size");
}

bool isSha256(std::string_view hash) {
    return hash.size() == 64 && std::all_of(hash.begin(), hash.end(), [](unsigned char value) {
        return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
    });
}

bool validEngineStatus(EngineStatus status) {
    return status == EngineStatus::analyzed || status == EngineStatus::not_applicable ||
           status == EngineStatus::insufficient_input || status == EngineStatus::unavailable;
}

class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {
        if (bytes.size() > maxFramePayload) throw std::runtime_error("Worker document exceeds its size limit");
    }
    std::uint32_t u32() { return readU32(bytes_, offset_); }
    std::uint64_t u64() { return readU64(bytes_, offset_); }
    std::string string(std::size_t limit) { return readString(bytes_, offset_, limit); }
    std::span<const std::uint8_t> raw(std::size_t length) {
        if (offset_ > bytes_.size() || bytes_.size() - offset_ < length) throw std::runtime_error("Truncated worker document");
        auto result = bytes_.subspan(offset_, length);
        offset_ += length;
        return result;
    }
    std::size_t remaining() const { return bytes_.size() - offset_; }
    bool done() const { return offset_ == bytes_.size(); }
private:
    std::span<const std::uint8_t> bytes_;
    std::size_t offset_{};
};
} // namespace

std::vector<std::uint8_t> encodeFrame(FrameType type, std::span<const std::uint8_t> payload) {
    if (payload.size() > maxFramePayload || payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Worker frame exceeds its size limit");
    std::vector<std::uint8_t> frame;
    frame.reserve(frameHeaderBytes + payload.size());
    frame.push_back(static_cast<std::uint8_t>(type));
    appendU32(frame, static_cast<std::uint32_t>(payload.size()));
    frame.insert(frame.end(), payload.begin(), payload.end());
    return frame;
}

std::vector<std::uint8_t> encodeRequest(const Request& request) {
    const auto input = pathUtf8(request.input);
    const auto tessdata = pathUtf8(request.tessdata);
    const auto model = pathUtf8(request.model);
    if (input.empty()) throw std::runtime_error("Worker request is missing the input path");
    std::vector<std::uint8_t> out{'S', 'Y', 'R', 1};
    appendString(out, input, maxRequestPathBytes);
    appendString(out, tessdata, maxRequestPathBytes);
    appendString(out, model, maxRequestPathBytes);
    return out;
}

Request decodeRequest(std::span<const std::uint8_t> bytes) {
    if (bytes.size() > maxRequestPathBytes * 3 + 16 || bytes.size() < 4 ||
        bytes[0] != 'S' || bytes[1] != 'Y' || bytes[2] != 'R' || bytes[3] != 1)
        throw std::runtime_error("Invalid worker request header");
    Reader reader(bytes.subspan(4));
    Request request;
    auto input = reader.string(maxRequestPathBytes);
    auto tessdata = reader.string(maxRequestPathBytes);
    auto model = reader.string(maxRequestPathBytes);
    if (!reader.done() || input.empty()) throw std::runtime_error("Invalid worker request fields");
    request.input = pathFromUtf8(input);
    request.tessdata = pathFromUtf8(tessdata);
    request.model = pathFromUtf8(model);
    return request;
}

std::vector<std::uint8_t> encodeDocument(const Document& document) {
    if (!isSha256(document.hash) || document.format.empty() || document.format.size() > maxFormatBytes ||
        document.pages.empty() || document.pages.size() > maxPages ||
        document.previews.size() != document.pages.size() || document.ocr.size() != document.pages.size() ||
        document.notes.size() > maxDocumentNotes || document.engine_results.size() > maxEngineResults ||
        document.barcode_payloads.size() > maxBarcodePayloads)
        throw std::runtime_error("Invalid worker document fields");

    std::vector<std::uint8_t> out{'S', 'Y', 'D', 3};
    appendString(out, document.hash, maxHashBytes);
    appendString(out, document.format, maxFormatBytes);
    appendU32(out, static_cast<std::uint32_t>(document.pages.size()));
    std::size_t regionTotal = 0;
    std::size_t noteTotal = 0;
    std::size_t previewTotal = 0;
    for (std::size_t i = 0; i < document.pages.size(); ++i) {
        const auto& page = document.pages[i];
        const auto& preview = document.previews[i];
        if (page.width <= 0 || page.height <= 0 || page.width > 12000 || page.height > 12000 ||
            page.regions.size() > maxRegions - regionTotal || page.notes.size() > maxPageNotes)
            throw std::runtime_error("Invalid worker page fields");
        checkImage(preview, maxPreviewBytes - previewTotal);
        regionTotal += page.regions.size();
        previewTotal += preview.rgb.size();
        out.push_back(page.evaluable ? 1 : 0);
        appendU32(out, static_cast<std::uint32_t>(page.width));
        appendU32(out, static_cast<std::uint32_t>(page.height));
        appendU32(out, static_cast<std::uint32_t>(page.regions.size()));
        for (const auto& region : page.regions) {
            if (region.x < 0 || region.y < 0 || region.w <= 0 || region.h <= 0 ||
                std::int64_t(region.x) + region.w > page.width || std::int64_t(region.y) + region.h > page.height ||
                region.engine.empty() || region.engine.size() > 128 || !std::isfinite(region.signal))
                throw std::runtime_error("Invalid worker region");
            appendU32(out, static_cast<std::uint32_t>(region.x));
            appendU32(out, static_cast<std::uint32_t>(region.y));
            appendU32(out, static_cast<std::uint32_t>(region.w));
            appendU32(out, static_cast<std::uint32_t>(region.h));
            appendString(out, region.engine, 128);
            appendU64(out, std::bit_cast<std::uint64_t>(region.signal));
        }
        appendU32(out, static_cast<std::uint32_t>(page.notes.size()));
        for (const auto& note : page.notes) {
            if (note.size() > maxNoteBytes || noteTotal > 1024 * 1024 - note.size())
                throw std::runtime_error("Worker notes exceed their size limit");
            noteTotal += note.size();
            appendString(out, note, maxNoteBytes);
        }
        appendU32(out, static_cast<std::uint32_t>(preview.w));
        appendU32(out, static_cast<std::uint32_t>(preview.h));
        appendU32(out, static_cast<std::uint32_t>(preview.rgb.size()));
        appendBytes(out, preview.rgb);
        const auto& text = document.ocr[i];
        if (text.size() > maxStoredOcrBytesPerPage) throw std::runtime_error("Worker OCR exceeds its size limit");
        appendString(out, text, maxStoredOcrBytesPerPage);
    }
    appendU32(out, static_cast<std::uint32_t>(document.notes.size()));
    for (const auto& note : document.notes) {
        if (note.size() > maxNoteBytes || noteTotal > 1024 * 1024 - note.size())
            throw std::runtime_error("Worker notes exceed their size limit");
        noteTotal += note.size();
        appendString(out, note, maxNoteBytes);
    }
    appendU32(out, static_cast<std::uint32_t>(document.engine_results.size()));
    std::size_t engineMetadataBytes = 0;
    auto appendEngineField = [&](std::string_view value) {
        if (value.size() > maxEngineFieldBytes || engineMetadataBytes > maxEngineMetadataBytes - value.size())
            throw std::runtime_error("Worker engine metadata exceeds its size limit");
        engineMetadataBytes += value.size();
        appendString(out, value, maxEngineFieldBytes);
    };
    for (const auto& result : document.engine_results) {
        if (result.id.empty() || result.id.size() > 128 || result.version.empty() || result.version.size() > 32 ||
            !validEngineStatus(result.status) || result.elapsed_ms > 15ull * 60 * 1000 ||
            (result.raw_signal && !std::isfinite(*result.raw_signal)) ||
            (!result.raw_signal && !result.signal_description.empty()) ||
            (result.page_index && *result.page_index >= document.pages.size()) ||
            (result.region && !result.page_index) || result.evidence.size() > maxEngineEvidence ||
            result.limitations.size() > maxEngineLimitations || result.settings.size() > maxEngineSettings)
            throw std::runtime_error("Invalid worker engine result");
        appendEngineField(result.id);
        appendEngineField(result.version);
        out.push_back(static_cast<std::uint8_t>(result.status));
        out.push_back(result.page_index ? 1 : 0);
        if (result.page_index) appendU32(out, *result.page_index);
        out.push_back(result.region ? 1 : 0);
        if (result.region) {
            const auto& region = *result.region;
            const auto& page = document.pages[*result.page_index];
            if (region.x < 0 || region.y < 0 || region.w <= 0 || region.h <= 0 ||
                std::int64_t(region.x) + region.w > page.width || std::int64_t(region.y) + region.h > page.height ||
                region.engine.empty() || region.engine.size() > 128 || !std::isfinite(region.signal))
                throw std::runtime_error("Invalid worker engine region");
            appendU32(out, static_cast<std::uint32_t>(region.x));
            appendU32(out, static_cast<std::uint32_t>(region.y));
            appendU32(out, static_cast<std::uint32_t>(region.w));
            appendU32(out, static_cast<std::uint32_t>(region.h));
            appendEngineField(region.engine);
            appendU64(out, std::bit_cast<std::uint64_t>(region.signal));
        }
        out.push_back(result.raw_signal ? 1 : 0);
        if (result.raw_signal) appendU64(out, std::bit_cast<std::uint64_t>(*result.raw_signal));
        appendEngineField(result.signal_description);
        appendU64(out, result.elapsed_ms);
        appendU32(out, static_cast<std::uint32_t>(result.evidence.size()));
        for (const auto& item : result.evidence) appendEngineField(item);
        appendU32(out, static_cast<std::uint32_t>(result.limitations.size()));
        for (const auto& item : result.limitations) appendEngineField(item);
        appendU32(out, static_cast<std::uint32_t>(result.settings.size()));
        for (const auto& [key, value] : result.settings) {
            if (key.empty()) throw std::runtime_error("Invalid worker engine setting");
            appendEngineField(key);
            appendEngineField(value);
        }
    }
    appendU32(out, static_cast<std::uint32_t>(document.barcode_payloads.size()));
    std::size_t barcodePreviewBytes = 0;
    for (const auto& payload : document.barcode_payloads) {
        if (payload.page_index >= document.pages.size() || payload.format.empty() || payload.format.size() > 32 ||
            payload.byte_count > 64ull * 1024 * 1024 || payload.preview.size() > maxBarcodePreviewBytesPerSymbol ||
            barcodePreviewBytes > maxBarcodePayloads * maxBarcodePreviewBytesPerSymbol - payload.preview.size() ||
            (payload.sha256.empty() ? payload.byte_count <= maxBarcodeHashBytes
                                    : (!isSha256(payload.sha256) || payload.byte_count > maxBarcodeHashBytes)))
            throw std::runtime_error("Invalid worker barcode payload evidence");
        barcodePreviewBytes += payload.preview.size();
        appendU32(out, payload.page_index);
        appendString(out, payload.format, 32);
        appendU64(out, payload.byte_count);
        appendString(out, payload.sha256, 64);
        appendString(out, payload.preview, maxBarcodePreviewBytesPerSymbol);
        out.push_back(payload.truncated ? 1 : 0);
    }
    return out;
}

Document decodeDocument(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 4 || bytes.size() > maxFramePayload ||
        bytes[0] != 'S' || bytes[1] != 'Y' || bytes[2] != 'D' || bytes[3] != 3)
        throw std::runtime_error("Invalid worker document header");
    Reader reader(bytes.subspan(4));
    Document document;
    document.hash = reader.string(maxHashBytes);
    document.format = reader.string(maxFormatBytes);
    const auto pageCount = reader.u32();
    checkCount(pageCount, maxPages, reader.remaining(), 1 + 12);
    if (!isSha256(document.hash) || document.format.empty() || pageCount == 0)
        throw std::runtime_error("Invalid worker document metadata");
    document.pages.reserve(pageCount);
    document.previews.reserve(pageCount);
    document.ocr.reserve(pageCount);
    std::size_t regionTotal = 0, noteTotal = 0, previewTotal = 0;
    for (std::uint32_t i = 0; i < pageCount; ++i) {
        const auto evaluable = reader.raw(1)[0];
        if (evaluable > 1) throw std::runtime_error("Invalid worker page flag");
        Page page;
        page.evaluable = evaluable != 0;
        page.width = static_cast<int>(reader.u32());
        page.height = static_cast<int>(reader.u32());
        if (page.width <= 0 || page.height <= 0 || page.width > 12000 || page.height > 12000)
            throw std::runtime_error("Invalid worker page dimensions");
        const auto regionCount = reader.u32();
        if (regionCount > maxRegions - regionTotal) throw std::runtime_error("Too many worker regions");
        checkCount(regionCount, maxRegions, reader.remaining(), 28);
        regionTotal += regionCount;
        page.regions.reserve(regionCount);
        for (std::uint32_t r = 0; r < regionCount; ++r) {
            Region region{};
            region.x = static_cast<int>(reader.u32());
            region.y = static_cast<int>(reader.u32());
            region.w = static_cast<int>(reader.u32());
            region.h = static_cast<int>(reader.u32());
            region.engine = reader.string(128);
            region.signal = std::bit_cast<double>(reader.u64());
            if (region.x < 0 || region.y < 0 || region.w <= 0 || region.h <= 0 ||
                std::int64_t(region.x) + region.w > page.width || std::int64_t(region.y) + region.h > page.height ||
                region.engine.empty() || !std::isfinite(region.signal))
                throw std::runtime_error("Invalid worker region");
            page.regions.push_back(std::move(region));
        }
        const auto pageNoteCount = reader.u32();
        checkCount(pageNoteCount, maxPageNotes, reader.remaining(), 4);
        page.notes.reserve(pageNoteCount);
        for (std::uint32_t n = 0; n < pageNoteCount; ++n) {
            auto note = reader.string(maxNoteBytes);
            if (noteTotal > 1024 * 1024 - note.size()) throw std::runtime_error("Worker notes exceed their size limit");
            noteTotal += note.size();
            page.notes.push_back(std::move(note));
        }
        Image preview;
        preview.w = static_cast<int>(reader.u32());
        preview.h = static_cast<int>(reader.u32());
        const auto previewSize = reader.u32();
        if (preview.w <= 0 || preview.h <= 0 || preview.w > 1200 || preview.h > 1200 ||
            std::uint64_t(preview.w) * preview.h * 3 != previewSize ||
            previewTotal > maxPreviewBytes - previewSize)
            throw std::runtime_error("Invalid worker preview dimensions");
        previewTotal += previewSize;
        const auto data = reader.raw(previewSize);
        preview.rgb.assign(data.begin(), data.end());
        auto text = reader.string(maxStoredOcrBytesPerPage);
        document.pages.push_back(std::move(page));
        document.previews.push_back(std::move(preview));
        document.ocr.push_back(std::move(text));
    }
    const auto noteCount = reader.u32();
    checkCount(noteCount, maxDocumentNotes, reader.remaining(), 4);
    document.notes.reserve(noteCount);
    for (std::uint32_t n = 0; n < noteCount; ++n) {
        auto note = reader.string(maxNoteBytes);
        if (noteTotal > 1024 * 1024 - note.size()) throw std::runtime_error("Worker notes exceed their size limit");
        noteTotal += note.size();
        document.notes.push_back(std::move(note));
    }
    const auto engineCount = reader.u32();
    checkCount(engineCount, maxEngineResults, reader.remaining(), 4);
    document.engine_results.reserve(engineCount);
    std::size_t engineMetadataBytes = 0;
    auto readEngineField = [&]() {
        auto value = reader.string(maxEngineFieldBytes);
        if (engineMetadataBytes > maxEngineMetadataBytes - value.size())
            throw std::runtime_error("Worker engine metadata exceeds its size limit");
        engineMetadataBytes += value.size();
        return value;
    };
    for (std::uint32_t i = 0; i < engineCount; ++i) {
        EngineResult result;
        result.id = readEngineField();
        result.version = readEngineField();
        const auto status = reader.raw(1)[0];
        result.status = static_cast<EngineStatus>(status);
        if (result.id.empty() || result.id.size() > 128 || result.version.empty() || result.version.size() > 32 ||
            !validEngineStatus(result.status))
            throw std::runtime_error("Invalid worker engine metadata");
        const auto hasPage = reader.raw(1)[0];
        if (hasPage > 1) throw std::runtime_error("Invalid worker engine page flag");
        if (hasPage) {
            const auto page = reader.u32();
            if (page >= document.pages.size()) throw std::runtime_error("Invalid worker engine page index");
            result.page_index = page;
        }
        const auto hasRegion = reader.raw(1)[0];
        if (hasRegion > 1) throw std::runtime_error("Invalid worker engine region flag");
        if (hasRegion) {
            if (!result.page_index) throw std::runtime_error("Worker engine region has no page");
            const auto x = reader.u32(), y = reader.u32(), w = reader.u32(), h = reader.u32();
            auto engine = readEngineField();
            const auto signal = std::bit_cast<double>(reader.u64());
            const auto& page = document.pages[*result.page_index];
            if (x > 12000 || y > 12000 || w == 0 || h == 0 || w > 12000 || h > 12000 ||
                std::uint64_t(x) + w > std::uint64_t(page.width) || std::uint64_t(y) + h > std::uint64_t(page.height) ||
                engine.empty() || engine.size() > 128 || !std::isfinite(signal))
                throw std::runtime_error("Invalid worker engine region");
            result.region = Region{static_cast<int>(x), static_cast<int>(y), static_cast<int>(w), static_cast<int>(h),
                                   std::move(engine), signal};
        }
        const auto hasSignal = reader.raw(1)[0];
        if (hasSignal > 1) throw std::runtime_error("Invalid worker raw signal flag");
        if (hasSignal) {
            const auto signal = std::bit_cast<double>(reader.u64());
            if (!std::isfinite(signal)) throw std::runtime_error("Invalid worker raw signal");
            result.raw_signal = signal;
        }
        result.signal_description = readEngineField();
        if (!result.raw_signal && !result.signal_description.empty())
            throw std::runtime_error("Worker signal description without signal");
        result.elapsed_ms = reader.u64();
        if (result.elapsed_ms > 15ull * 60 * 1000) throw std::runtime_error("Invalid worker engine duration");
        const auto evidenceCount = reader.u32();
        checkCount(evidenceCount, maxEngineEvidence, reader.remaining(), 4);
        result.evidence.reserve(evidenceCount);
        for (std::uint32_t n = 0; n < evidenceCount; ++n) result.evidence.push_back(readEngineField());
        const auto limitationCount = reader.u32();
        checkCount(limitationCount, maxEngineLimitations, reader.remaining(), 4);
        result.limitations.reserve(limitationCount);
        for (std::uint32_t n = 0; n < limitationCount; ++n) result.limitations.push_back(readEngineField());
        const auto settingCount = reader.u32();
        checkCount(settingCount, maxEngineSettings, reader.remaining(), 8);
        result.settings.reserve(settingCount);
        for (std::uint32_t n = 0; n < settingCount; ++n) {
            auto key = readEngineField();
            auto value = readEngineField();
            if (key.empty()) throw std::runtime_error("Invalid worker engine setting");
            result.settings.emplace_back(std::move(key), std::move(value));
        }
        document.engine_results.push_back(std::move(result));
    }
    const auto barcodePayloadCount = reader.u32();
    checkCount(barcodePayloadCount, maxBarcodePayloads, reader.remaining(), 1);
    document.barcode_payloads.reserve(barcodePayloadCount);
    std::size_t barcodePreviewBytes = 0;
    for (std::uint32_t i = 0; i < barcodePayloadCount; ++i) {
        BarcodePayload payload;
        payload.page_index = reader.u32();
        payload.format = reader.string(32);
        payload.byte_count = reader.u64();
        payload.sha256 = reader.string(64);
        payload.preview = reader.string(maxBarcodePreviewBytesPerSymbol);
        const auto truncated = reader.raw(1)[0];
        if (payload.page_index >= document.pages.size() || payload.format.empty() || payload.byte_count > 64ull * 1024 * 1024 ||
            (payload.sha256.empty() ? payload.byte_count <= maxBarcodeHashBytes
                                    : (!isSha256(payload.sha256) || payload.byte_count > maxBarcodeHashBytes)) ||
            truncated > 1 || barcodePreviewBytes > maxBarcodePayloads * maxBarcodePreviewBytesPerSymbol - payload.preview.size())
            throw std::runtime_error("Invalid worker barcode payload evidence");
        barcodePreviewBytes += payload.preview.size();
        payload.truncated = truncated != 0;
        document.barcode_payloads.push_back(std::move(payload));
    }
    if (!reader.done()) throw std::runtime_error("Trailing bytes in worker document");
    return document;
}

void FrameParser::feed(std::span<const std::uint8_t> bytes) {
    if (offset_ && (offset_ >= 64 * 1024 || offset_ * 2 >= buffer_.size())) {
        buffer_.erase(buffer_.begin(), buffer_.begin() + static_cast<std::ptrdiff_t>(offset_));
        offset_ = 0;
    }
    const auto pending = buffer_.size() - offset_;
    if (bytes.size() > maxFramePayload + frameHeaderBytes - std::min(maxFramePayload + frameHeaderBytes, pending))
        throw std::runtime_error("Worker output exceeds its size limit");
    buffer_.insert(buffer_.end(), bytes.begin(), bytes.end());
}

bool FrameParser::next(Frame& frame) {
    const auto pending = buffer_.size() - offset_;
    if (pending < frameHeaderBytes) return false;
    const auto type = buffer_[offset_];
    const auto length = std::uint32_t(buffer_[offset_ + 1]) | (std::uint32_t(buffer_[offset_ + 2]) << 8) |
                        (std::uint32_t(buffer_[offset_ + 3]) << 16) | (std::uint32_t(buffer_[offset_ + 4]) << 24);
    if (type < static_cast<std::uint8_t>(FrameType::request) || type > static_cast<std::uint8_t>(FrameType::error) ||
        length > maxFramePayload)
        throw std::runtime_error("Invalid worker frame header");
    if (pending - frameHeaderBytes < length) return false;
    frame.type = static_cast<FrameType>(type);
    const auto begin = buffer_.begin() + static_cast<std::ptrdiff_t>(offset_ + frameHeaderBytes);
    frame.payload.assign(begin, begin + static_cast<std::ptrdiff_t>(length));
    offset_ += frameHeaderBytes + length;
    return true;
}

void FrameParser::finish() const {
    if (buffer_.size() != offset_) throw std::runtime_error("Truncated worker output frame");
}

} // namespace sy::worker
