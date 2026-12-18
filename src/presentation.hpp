#pragma once

#include "core.hpp"
#include <string>
#include <string_view>

namespace sy {

struct FindingDescription {
    std::string title;
    std::string explanation;
    std::string caution;
};

FindingDescription describeFinding(const Region& region);
std::string engineDisplayName(std::string_view id);
std::string engineSummary(std::string_view id);
std::string engineStatusLabel(EngineStatus status);
std::string localizeNote(std::string_view note);

} // namespace sy
