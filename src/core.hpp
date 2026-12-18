#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace sy {
struct Image {
 int w{},h{}; std::vector<uint8_t> rgb;
 void validate() const;
};
struct Region { int x,y,w,h; std::string engine; double signal; };
enum class EngineStatus : std::uint8_t { analyzed=1, not_applicable=2, insufficient_input=3, unavailable=4 };
struct EngineResult {
 std::string id,version;
 EngineStatus status{EngineStatus::unavailable};
 std::optional<std::uint32_t> page_index;
 std::optional<Region> region;
 std::optional<double> raw_signal;
 std::string signal_description;
 std::vector<std::string> evidence,limitations;
 std::vector<std::pair<std::string,std::string>> settings;
 std::uint64_t elapsed_ms{};
};
struct Page { int width{},height{}; bool evaluable{}; std::vector<Region> regions; std::vector<std::string> notes; };
std::string sha256(std::span<const uint8_t> bytes);
Page analyze(const Image& image, const Image* jpegRoundtrip=nullptr);
std::string escape(std::string_view s);
}
