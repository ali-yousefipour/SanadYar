#include "worker_protocol.hpp"
#include <iostream>
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

int main() {
    sy::Document source;
    source.hash = std::string(64, 'a');
    source.format = "PNG";
    source.pages.push_back({320, 240, true, {{3, 4, 20, 30, "block-mad", 0.625}}, {"synthetic note"}});
    source.previews.push_back({2, 1, {1, 2, 3, 4, 5, 6}});
    source.notes.push_back("offline test");
    source.ocr.push_back("سلام");

    auto encoded = sy::worker::encodeDocument(source);
    auto decoded = sy::worker::decodeDocument(encoded);
    CHECK(decoded.hash == source.hash && decoded.format == source.format);
    CHECK(decoded.pages.size() == 1 && decoded.pages[0].regions.size() == 1);
    CHECK(decoded.pages[0].regions[0].engine == "block-mad");
    CHECK(decoded.pages[0].regions[0].signal == 0.625);
    CHECK(decoded.previews[0].rgb == source.previews[0].rgb);
    CHECK(decoded.ocr[0] == source.ocr[0] && decoded.notes == source.notes);

    auto requestBytes = sy::worker::encodeRequest({std::filesystem::u8path(u8"C:/اسناد/نمونه.png"),
                                                    std::filesystem::u8path(u8"C:/برنامه/tessdata"), {}});
    auto request = sy::worker::decodeRequest(requestBytes);
    CHECK(request.input == std::filesystem::u8path(u8"C:/اسناد/نمونه.png"));
    CHECK(request.tessdata == std::filesystem::u8path(u8"C:/برنامه/tessdata"));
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

    const std::uint8_t oversized[] = {3, 0xff, 0xff, 0xff, 0x7f};
    rejected = false;
    try { sy::worker::FrameParser bad; bad.feed(oversized); (void)bad.next(result); }
    catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    std::cout << "worker protocol checks passed\n";
}
