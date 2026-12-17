#pragma once

#ifdef _WIN32
#include "document.hpp"
#include <filesystem>

namespace sy {
Document inspectIsolated(const std::filesystem::path& input,
                         const std::filesystem::path& tessdata = {},
                         const std::filesystem::path& model = {},
                         const AnalysisControl& control = {});
}
#endif
