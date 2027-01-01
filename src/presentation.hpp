#pragma once

#include "core.hpp"
#include <cstddef>
#include <string>
#include <string_view>

namespace sy {

struct FindingDescription {
    std::string title;
    std::string explanation;
    std::string caution;
};

struct ScreeningAssessment {
    std::size_t localizedFindingCount{};
    std::size_t methodFamilyCount{};
    std::string label;
    std::string explanation;
};

FindingDescription describeFinding(const Region& region);
ScreeningAssessment assessScreening(const std::vector<Page>& pages);
std::string engineDisplayName(std::string_view id);
std::string engineSummary(std::string_view id);
std::string engineStatusLabel(EngineStatus status);
std::string localizeNote(std::string_view note);

} // namespace sy
