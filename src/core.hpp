#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>
namespace sy {
struct Image {
 int w{},h{}; std::vector<uint8_t> rgb;
 void validate() const;
};
struct Region { int x,y,w,h; std::string engine; double signal; };
struct Page { int width{},height{}; bool evaluable{}; std::vector<Region> regions; std::vector<std::string> notes; };
std::string sha256(std::span<const uint8_t> bytes);
Page analyze(const Image& image, const Image* jpegRoundtrip=nullptr);
std::string escape(std::string_view s);
}
