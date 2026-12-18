#pragma once

#include "jpeg_dct_reader.h"
#include <cstddef>
#include <cstdint>

namespace sy::detail {

inline constexpr std::size_t jpegDctFrequencyCount = SY_JPEG_DCT_FREQUENCY_COUNT;
inline constexpr std::size_t jpegDctCoefficientBins = SY_JPEG_DCT_COEFFICIENT_BINS;
inline constexpr std::uint32_t minimumHistogramSamples = SY_JPEG_DCT_MINIMUM_HISTOGRAM_SAMPLES;

enum class JpegDctReadStatus : std::uint8_t {
    decode_error = SY_JPEG_DCT_DECODE_ERROR,
    header_unavailable = SY_JPEG_DCT_HEADER_UNAVAILABLE,
    unsupported_layout = SY_JPEG_DCT_UNSUPPORTED_LAYOUT,
    dimensions_exceed_limit = SY_JPEG_DCT_DIMENSIONS_EXCEED_LIMIT,
    no_coefficients = SY_JPEG_DCT_NO_COEFFICIENTS,
    success = SY_JPEG_DCT_SUCCESS,
};

using JpegDctReadData = sy_jpeg_dct_read_data;

inline void readJpegDctCoefficients(const std::uint8_t* source, unsigned long source_size,
                                    JpegDctReadData* output) noexcept {
    sy_read_jpeg_dct_coefficients(source, source_size, output);
}

} // namespace sy::detail
