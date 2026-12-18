#pragma once
#include "core.hpp"
#include "analysis_control.hpp"
#include <cstdint>
#include <filesystem>
namespace sy {
struct BarcodePayload {
 std::uint32_t page_index{};
 std::string format;
 std::uint64_t byte_count{};
 std::string sha256;
 std::string preview;
 bool truncated{};
};
struct Document {
 std::string hash,format;
 std::vector<Page> pages;
 std::vector<Image> previews; // reduced RGB, same aspect ratio as analysis
 std::vector<std::string> notes,ocr;
 std::vector<EngineResult> engine_results;
 std::vector<BarcodePayload> barcode_payloads; // local, bounded preview; omitted from reports by default
};
Document inspect(const std::filesystem::path& path,const std::filesystem::path& tessdata={},const std::filesystem::path& model={},const AnalysisControl& control={});
std::string report(const Document&,bool includeSensitiveBarcodePayload=false);
void saveReport(const std::filesystem::path&,const std::string&);
}
