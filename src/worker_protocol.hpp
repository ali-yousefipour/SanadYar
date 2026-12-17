#pragma once

#include "document.hpp"
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace sy::worker {

enum class FrameType : std::uint8_t { request = 1, progress = 2, result = 3, error = 4 };

inline constexpr std::size_t maxFramePayload = 160ull * 1024 * 1024;
inline constexpr std::size_t maxRequestPathBytes = 128ull * 1024;
inline constexpr std::size_t maxStoredOcrBytesPerPage = 1024ull * 1024;
inline constexpr std::size_t maxPreviewBytes = 64ull * 1024 * 1024;

struct Request {
    std::filesystem::path input;
    std::filesystem::path tessdata;
    std::filesystem::path model;
};

struct Frame {
    FrameType type{};
    std::vector<std::uint8_t> payload;
};

std::vector<std::uint8_t> encodeFrame(FrameType type, std::span<const std::uint8_t> payload);
std::vector<std::uint8_t> encodeRequest(const Request& request);
Request decodeRequest(std::span<const std::uint8_t> bytes);
std::vector<std::uint8_t> encodeDocument(const Document& document);
Document decodeDocument(std::span<const std::uint8_t> bytes);

class FrameParser {
public:
    void feed(std::span<const std::uint8_t> bytes);
    bool next(Frame& frame);
    void finish() const;

private:
    std::vector<std::uint8_t> buffer_;
    std::size_t offset_{};
};

} // namespace sy::worker
