#define NOMINMAX
#include "document.hpp"
#include "worker_protocol.hpp"
#include <windows.h>
#include <winrt/base.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
void writeAll(HANDLE handle, std::span<const std::uint8_t> bytes) {
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto count = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - offset, 1024 * 1024));
        DWORD written = 0;
        if (!WriteFile(handle, bytes.data() + offset, count, &written, nullptr) || !written)
            throw std::runtime_error("Cannot write worker response");
        offset += written;
    }
}

bool readExact(HANDLE handle, std::span<std::uint8_t> bytes) {
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        DWORD read = 0;
        if (!ReadFile(handle, bytes.data() + offset,
                      static_cast<DWORD>(std::min<std::size_t>(bytes.size() - offset, 1024 * 1024)),
                      &read, nullptr) || !read) return false;
        offset += read;
    }
    return true;
}

std::uint32_t readU32(const std::array<std::uint8_t, 5>& header) {
    return std::uint32_t(header[1]) | (std::uint32_t(header[2]) << 8) |
           (std::uint32_t(header[3]) << 16) | (std::uint32_t(header[4]) << 24);
}

void writeFrame(HANDLE output, sy::worker::FrameType type, std::span<const std::uint8_t> payload) {
    const auto frame = sy::worker::encodeFrame(type, payload);
    writeAll(output, frame);
}

int runWorker() {
    const auto input = GetStdHandle(STD_INPUT_HANDLE);
    const auto output = GetStdHandle(STD_OUTPUT_HANDLE);
    try {
        std::array<std::uint8_t, 5> header{};
        if (!readExact(input, header)) return 2;
        const auto length = readU32(header);
        if (header[0] != static_cast<std::uint8_t>(sy::worker::FrameType::request) ||
            length > sy::worker::maxRequestPathBytes * 3 + 16)
            throw std::runtime_error("Invalid worker request frame");
        std::vector<std::uint8_t> payload(length);
        if (!readExact(input, payload)) throw std::runtime_error("Truncated worker request");
        const auto request = sy::worker::decodeRequest(payload);

        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
        SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        winrt::init_apartment();
        struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
        sy::AnalysisControl control{{}, [output](unsigned completed, unsigned total) {
            const std::array<std::uint8_t, 8> progress{
                static_cast<std::uint8_t>(completed), static_cast<std::uint8_t>(completed >> 8),
                static_cast<std::uint8_t>(completed >> 16), static_cast<std::uint8_t>(completed >> 24),
                static_cast<std::uint8_t>(total), static_cast<std::uint8_t>(total >> 8),
                static_cast<std::uint8_t>(total >> 16), static_cast<std::uint8_t>(total >> 24)};
            writeFrame(output, sy::worker::FrameType::progress, progress);
        }};
        auto document = sy::inspect(request.input, request.tessdata, request.model, control);
        const auto result = sy::worker::encodeDocument(document);
        writeFrame(output, sy::worker::FrameType::result, result);
        return 0;
    } catch (const winrt::hresult_error& error) {
        auto message = winrt::to_string(error.message());
        if (message.size() > 4096) message.resize(4096);
        try { writeFrame(output, sy::worker::FrameType::error,
                         std::span(reinterpret_cast<const std::uint8_t*>(message.data()), message.size())); } catch (...) {}
    } catch (const std::exception& error) {
        std::string message = error.what();
        if (message.empty()) message = "Document analysis failed";
        if (message.size() > 4096) message.resize(4096);
        try { writeFrame(output, sy::worker::FrameType::error,
                         std::span(reinterpret_cast<const std::uint8_t*>(message.data()), message.size())); } catch (...) {}
    } catch (...) {
        constexpr char message[] = "Unknown worker error";
        try { writeFrame(output, sy::worker::FrameType::error,
                         std::span(reinterpret_cast<const std::uint8_t*>(message), sizeof(message) - 1)); } catch (...) {}
    }
    return 1;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 2 || std::wstring_view(argv[1]) != L"--worker") return 2;
    return runWorker();
}
