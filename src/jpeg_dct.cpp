#include "jpeg_dct.hpp"
#include "jpeg_dct_reader.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace sy {
namespace {

constexpr std::array<std::pair<unsigned, unsigned>, detail::jpegDctFrequencyCount> frequencies{{
    {0, 1}, {1, 0}, {1, 1}, {0, 2}, {2, 0}, {1, 2}, {2, 1},
}};
constexpr std::size_t maxSourceBytes = 64u * 1024u * 1024u;

std::string amplitudeText(double value) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(6) << value;
    return stream.str();
}

void recordElapsed(EngineResult& result, std::chrono::steady_clock::time_point started) {
    result.elapsed_ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started).count());
}

} // namespace

PeriodicityPeak detail::histogramPeriodicity(std::span<const std::uint32_t> histogram) {
    constexpr std::size_t radius = 32;
    if (histogram.size() <= radius * 2) return {};

    std::uint64_t sampleCount = 0;
    std::vector<std::uint64_t> prefix(histogram.size() + 1);
    for (std::size_t i = 0; i < histogram.size(); ++i) {
        sampleCount += histogram[i];
        prefix[i + 1] = prefix[i] + histogram[i];
    }
    if (sampleCount < detail::minimumHistogramSamples) return {};

    constexpr unsigned minPeriod = 2;
    constexpr unsigned maxPeriod = 16;
    constexpr unsigned periodCount = maxPeriod - minPeriod + 1;
    std::array<double, periodCount> real{};
    std::array<double, periodCount> imaginary{};
    std::array<std::array<double, maxPeriod>, periodCount> cosine{};
    std::array<std::array<double, maxPeriod>, periodCount> sine{};
    for (unsigned index = 0; index < periodCount; ++index) {
        const unsigned period = minPeriod + index;
        for (unsigned phase = 0; phase < period; ++phase) {
            const double angle = (2.0 * std::numbers::pi * phase) / period;
            cosine[index][phase] = std::cos(angle);
            sine[index][phase] = std::sin(angle);
        }
    }

    for (std::size_t i = radius; i + radius < histogram.size(); ++i) {
        const std::uint64_t neighborhood =
            (prefix[i] - prefix[i - radius]) +
            (prefix[i + radius + 1] - prefix[i + 1]);
        const double residual = static_cast<double>(histogram[i]) -
                                static_cast<double>(neighborhood) / (radius * 2);
        for (unsigned index = 0; index < periodCount; ++index) {
            const unsigned period = minPeriod + index;
            const unsigned phase = static_cast<unsigned>(i % period);
            real[index] += residual * cosine[index][phase];
            imaginary[index] += residual * sine[index][phase];
        }
    }

    PeriodicityPeak peak;
    for (unsigned index = 0; index < periodCount; ++index) {
        const double amplitude = std::hypot(real[index], imaginary[index]) /
                                 static_cast<double>(sampleCount);
        if (amplitude > peak.amplitude) {
            peak.amplitude = amplitude;
            peak.period = minPeriod + index;
        }
    }
    return peak;
}

EngineResult inspectJpegDctPeriodicity(std::span<const std::uint8_t> bytes) {
    EngineResult result;
    result.id = "jpeg-dct-histogram-periodicity";
    result.version = "1.0";
    result.status = EngineStatus::insufficient_input;
    result.settings = {
        {"source", "Quantized DCT coefficients from original JPEG bytes"},
        {"component", "Component 0 only; often luma for YCbCr JPEG"},
        {"scope", "Selected AC frequencies on the encoded 8x8 block grid"},
        {"sampling", "At most 150000 component blocks; zero coefficients excluded"},
        {"minimum samples", "1024 nonzero coefficients per AC frequency"},
        {"resource limits", "Input <=64 MiB; JPEG raster <=12000 px per edge and <=24 MP"},
        {"periods", "Histogram residual harmonics 2 through 16"},
    };
    result.limitations = {
        "The raw global statistic is not a double-compression verdict, edit locator, probability, or proof of authenticity.",
        "No decision threshold has been calibrated; texture, quantization tables, alignment, resampling, and cropping affect the signal.",
        "Only component 0 and seven selected AC frequencies on the current JPEG block grid are examined; non-aligned traces are not searched.",
        "Small or low-texture images may not contain enough nonzero coefficients for a signal.",
    };

    const auto started = std::chrono::steady_clock::now();
    if (bytes.empty() || bytes.size() > maxSourceBytes) {
        result.evidence.push_back("JPEG source is empty or exceeds the 64 MiB analysis limit.");
        recordElapsed(result, started);
        return result;
    }

    auto coefficientData = std::make_unique<detail::JpegDctReadData>();
    detail::readJpegDctCoefficients(bytes.data(), static_cast<unsigned long>(bytes.size()),
                                    coefficientData.get());
    const auto readStatus = static_cast<detail::JpegDctReadStatus>(coefficientData->status);
    if (readStatus != detail::JpegDctReadStatus::success) {
        switch (readStatus) {
        case detail::JpegDctReadStatus::header_unavailable:
        case detail::JpegDctReadStatus::unsupported_layout:
        case detail::JpegDctReadStatus::dimensions_exceed_limit:
        case detail::JpegDctReadStatus::no_coefficients:
        case detail::JpegDctReadStatus::decode_error:
            result.evidence.push_back(std::string("DCT coefficient parsing incomplete: ") +
                                      (coefficientData->message[0] ? coefficientData->message : "JPEG decoder error."));
            break;
        case detail::JpegDctReadStatus::success:
            break;
        }
        recordElapsed(result, started);
        return result;
    }

    double maximumAmplitude = 0.0;
    unsigned validFrequencies = 0;
    for (std::size_t frequency = 0; frequency < frequencies.size(); ++frequency) {
        const auto nonzero = coefficientData->nonzero[frequency];
        if (nonzero < detail::minimumHistogramSamples) continue;
        const auto histogram = std::span<const std::uint32_t>(
            coefficientData->histograms[frequency], detail::jpegDctCoefficientBins);
        const auto peak = detail::histogramPeriodicity(histogram);
        if (peak.period == 0) continue;
        maximumAmplitude = std::max(maximumAmplitude, peak.amplitude);
        ++validFrequencies;
        const auto [v, u] = frequencies[frequency];
        result.evidence.push_back("component=0 AC-frequency=(" + std::to_string(v) + "," +
                                  std::to_string(u) + ") nonzero-coefficients=" +
                                  std::to_string(nonzero) + " sampled-blocks=" +
                                  std::to_string(coefficientData->sampled_blocks) + " dominant-period=" +
                                  std::to_string(peak.period) + " raw-amplitude=" +
                                  amplitudeText(peak.amplitude));
    }
    if (coefficientData->sampled_blocks > 0) {
        result.evidence.push_back("component=0 sampled DCT blocks=" +
                                  std::to_string(coefficientData->sampled_blocks) + " of " +
                                  std::to_string(coefficientData->total_blocks));
    }
    if (coefficientData->warning_count > 0) {
        result.limitations.push_back("The JPEG coefficient reader reported " +
                                     std::to_string(coefficientData->warning_count) + " warning(s).");
    }
    if (validFrequencies >= 3) {
        result.raw_signal = maximumAmplitude;
        result.signal_description =
            "Maximum normalized Fourier amplitude after subtracting the mean of 64 surrounding bins, "
            "over selected AC coefficient histograms and periods 2-16; unitless raw statistic, not probability.";
        result.status = coefficientData->warning_count == 0 ? EngineStatus::analyzed : EngineStatus::insufficient_input;
    } else {
        result.evidence.push_back("Insufficient nonzero AC coefficient samples for a periodicity signal.");
    }
    recordElapsed(result, started);
    return result;
}

} // namespace sy
