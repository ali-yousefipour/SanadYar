#pragma once
#include "core.hpp"
#include "analysis_control.hpp"
#include <filesystem>
namespace sy {
struct Document {
 std::string hash,format;
 std::vector<Page> pages;
 std::vector<Image> previews; // reduced RGB, same aspect ratio as analysis
 std::vector<std::string> notes,ocr;
 std::vector<EngineResult> engine_results;
};
Document inspect(const std::filesystem::path& path,const std::filesystem::path& tessdata={},const std::filesystem::path& model={},const AnalysisControl& control={});
std::string report(const Document&);
void saveReport(const std::filesystem::path&,const std::string&);
}
