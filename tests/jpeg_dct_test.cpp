#include "jpeg_dct.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <vector>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

int main() {
    std::vector<std::uint32_t> single(4096, 0);
    std::vector<std::uint32_t> doubleQuantized(4096, 0);
    for (int coefficient = -160; coefficient <= 160; ++coefficient) {
        const auto smooth = static_cast<std::uint32_t>(1200 - 7 * std::abs(coefficient));
        const auto bin = static_cast<std::size_t>(2048 + coefficient);
        single[bin] = smooth;
        doubleQuantized[bin] = smooth + (coefficient % 4 == 0 ? 180u : 0u);
    }

    const auto singlePeak = sy::detail::histogramPeriodicity(single);
    const auto doublePeak = sy::detail::histogramPeriodicity(doubleQuantized);
    CHECK(singlePeak.period >= 2 && singlePeak.period <= 16);
    CHECK(doublePeak.period >= 2 && doublePeak.period <= 16);
    CHECK(singlePeak.amplitude < 0.01);
    CHECK(doublePeak.amplitude > 0.04);
    CHECK(doublePeak.amplitude > singlePeak.amplitude * 10.0);
    CHECK(sy::detail::histogramPeriodicity(std::vector<std::uint32_t>(4096, 0)).period == 0);
    return 0;
}
