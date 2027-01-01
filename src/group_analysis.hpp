#pragma once
#include "analysis_control.hpp"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sy {
struct GroupImageSummary {
    std::string filename, hash, format, error;
    int width{}, height{};
    std::optional<std::uint64_t> difference_hash;
    std::vector<std::pair<std::string, std::string>> metadata;
    std::vector<std::string> jpeg_quantization;
};

struct GroupComparison {
    std::vector<GroupImageSummary> images;
};

GroupComparison compareGroup(const std::vector<std::filesystem::path>& paths,
                             const std::filesystem::path& tessdata = {},
                             const std::filesystem::path& model = {},
                             const AnalysisControl& control = {});
std::string groupReport(const GroupComparison& group);
}
