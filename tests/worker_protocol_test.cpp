#include "worker_protocol.hpp"
#include <iostream>
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

int main() {
    sy::Document source;
    source.hash = std::string(64, 'a');
    source.format = "PNG";
    source.pages.push_back({320, 240, true, {{3, 4, 20, 30, "block-mad", 0.625}}, {"synthetic note"}});
    source.previews.push_back({2048, 1, std::vector<std::uint8_t>(6144, 7)});
    source.notes.push_back("offline test");
    source.ocr.push_back("سلام");
    sy::EngineResult engine;
    engine.id = "jpeg-quantization-tables";
    engine.version = "1.0";
    engine.status = sy::EngineStatus::analyzed;
    engine.page_index = 0;
    engine.region = sy::Region{10, 11, 12, 13, "jpeg-quantization-tables", 0.25};
    engine.raw_signal = 0.25;
    engine.signal_description = "raw uncalibrated fixture signal";
    engine.evidence = {"DQT id=0 precision=8-bit"};
    engine.limitations = {"Descriptive only"};
    engine.settings = {{"source", "original bytes"}};
    engine.elapsed_ms = 2;
    source.engine_results.push_back(engine);
    source.barcode_payloads.push_back({0, "QR_CODE", 4, std::string(64, 'b'), "test", false});

    auto encoded = sy::worker::encodeDocument(source);
    auto decoded = sy::worker::decodeDocument(encoded);
    CHECK(decoded.hash == source.hash && decoded.format == source.format);
    CHECK(decoded.pages.size() == 1 && decoded.pages[0].regions.size() == 1);
    CHECK(decoded.pages[0].regions[0].engine == "block-mad");
    CHECK(decoded.pages[0].regions[0].signal == 0.625);
    CHECK(decoded.previews[0].rgb == source.previews[0].rgb);
    CHECK(decoded.ocr[0] == source.ocr[0] && decoded.notes == source.notes);
    CHECK(decoded.engine_results.size() == 1);
    CHECK(decoded.engine_results[0].id == engine.id && decoded.engine_results[0].version == engine.version);
    CHECK(decoded.engine_results[0].status == sy::EngineStatus::analyzed);
    CHECK(decoded.engine_results[0].evidence == engine.evidence && decoded.engine_results[0].settings == engine.settings);
    CHECK(decoded.engine_results[0].elapsed_ms == engine.elapsed_ms);
    CHECK(decoded.engine_results[0].page_index == engine.page_index);
    CHECK(decoded.engine_results[0].region->x == 10 && decoded.engine_results[0].region->h == 13);
    CHECK(decoded.engine_results[0].raw_signal == engine.raw_signal);
    CHECK(decoded.engine_results[0].signal_description == engine.signal_description);
    CHECK(decoded.barcode_payloads.size() == 1);
    CHECK(decoded.barcode_payloads[0].page_index == 0 && decoded.barcode_payloads[0].format == "QR_CODE");
    CHECK(decoded.barcode_payloads[0].byte_count == 4 && decoded.barcode_payloads[0].sha256 == std::string(64, 'b'));
    CHECK(decoded.barcode_payloads[0].preview == "test" && !decoded.barcode_payloads[0].truncated);

    auto requestBytes = sy::worker::encodeRequest({std::filesystem::path(u8"C:/اسناد/نمونه.png"),
                                                    std::filesystem::path(u8"C:/برنامه/tessdata"), {}});
    auto request = sy::worker::decodeRequest(requestBytes);
    CHECK(request.input == std::filesystem::path(u8"C:/اسناد/نمونه.png"));
    CHECK(request.tessdata == std::filesystem::path(u8"C:/برنامه/tessdata"));
    CHECK(request.model.empty());

    const std::uint8_t progress[] = {1, 0, 0, 0, 2, 0, 0, 0};
    auto framed = sy::worker::encodeFrame(sy::worker::FrameType::progress, progress);
    sy::worker::FrameParser parser;
    parser.feed(std::span(framed).first(3));
    sy::worker::Frame result;
    CHECK(!parser.next(result));
    parser.feed(std::span(framed).subspan(3));
    CHECK(parser.next(result));
    CHECK(result.type == sy::worker::FrameType::progress && result.payload.size() == sizeof(progress));
    CHECK(result.payload[0] == 1 && result.payload[4] == 2);
    CHECK(!parser.next(result));
    parser.finish();

    auto malformed = encoded;
    malformed[0] = 'X';
    bool rejected = false;
    try { (void)sy::worker::decodeDocument(malformed); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    malformed = encoded;
    malformed.push_back(0);
    rejected = false;
    try { (void)sy::worker::decodeDocument(malformed); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    malformed = encoded;
    malformed[8] = 'z'; // SHA-256 field must be lowercase hexadecimal.
    rejected = false;
    try { (void)sy::worker::decodeDocument(malformed); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);

    auto invalidDocument = source;
    invalidDocument.pages[0].regions[0].engine.clear();
    rejected = false;
    try { (void)sy::worker::encodeDocument(invalidDocument); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    invalidDocument = source;
    invalidDocument.engine_results[0].status = static_cast<sy::EngineStatus>(9);
    rejected = false;
    try { (void)sy::worker::encodeDocument(invalidDocument); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    invalidDocument = source;
    invalidDocument.engine_results[0].region = sy::Region{319, 0, 2, 1, "bad", 1.0};
    invalidDocument.engine_results[0].page_index = 0;
    rejected = false;
    try { (void)sy::worker::encodeDocument(invalidDocument); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    invalidDocument = source;
    invalidDocument.barcode_payloads[0].page_index = 1;
    rejected = false;
    try { (void)sy::worker::encodeDocument(invalidDocument); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    invalidDocument = source;
    invalidDocument.previews[0].w = 2049;
    invalidDocument.previews[0].rgb.resize(2049 * 3);
    rejected = false;
    try { (void)sy::worker::encodeDocument(invalidDocument); } catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);

    const std::uint8_t oversized[] = {3, 0xff, 0xff, 0xff, 0x7f};
    rejected = false;
    try { sy::worker::FrameParser bad; bad.feed(oversized); (void)bad.next(result); }
    catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    std::cout << "worker protocol checks passed\n";
}
