#pragma once

#include "core.hpp"
#include <cstdint>
#include <span>

namespace sy {

struct PeriodicityPeak {
    double amplitude{};
    unsigned period{};
};

namespace detail {
PeriodicityPeak histogramPeriodicity(std::span<const std::uint32_t> histogram);
}

EngineResult inspectJpegDctPeriodicity(std::span<const std::uint8_t> bytes);

} // namespace sy
