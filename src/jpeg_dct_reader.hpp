#pragma once

#include <cstddef>
#include <cstdint>

namespace sy::detail {

inline constexpr std::size_t jpegDctFrequencyCount = 7;
inline constexpr std::size_t jpegDctCoefficientBins = 65'536;
inline constexpr std::uint32_t minimumHistogramSamples = 1024;

enum class JpegDctReadStatus : std::uint8_t {
    decode_error = 0,
    header_unavailable,
    unsupported_layout,
    dimensions_exceed_limit,
    no_coefficients,
    success,
};

struct JpegDctReadData {
    std::uint32_t histograms[jpegDctFrequencyCount][jpegDctCoefficientBins];
    std::uint32_t nonzero[jpegDctFrequencyCount];
    std::uint32_t sampled_blocks;
    std::uint64_t total_blocks;
    std::uint32_t warning_count;
    JpegDctReadStatus status;
    char message[256];
};

void readJpegDctCoefficients(const std::uint8_t* source, unsigned long source_size,
                             JpegDctReadData* output) noexcept;

} // namespace sy::detail
