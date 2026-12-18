#include "jpeg_dct.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iomanip>
#include <locale>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

#include <setjmp.h>

#include <jpeglib.h>

namespace sy {
namespace {

constexpr std::array<std::pair<unsigned, unsigned>, 7> frequencies{{
    {0, 1}, {1, 0}, {1, 1}, {0, 2}, {2, 0}, {1, 2}, {2, 1},
}};
constexpr std::size_t maxSampledBlocks = 150'000;
constexpr std::uint32_t minimumHistogramSamples = 1024;
constexpr std::size_t coefficientBins = 65'536;
constexpr std::size_t maxSourceBytes = 64u * 1024u * 1024u;
constexpr std::uint32_t maxImageEdge = 12'000;
constexpr std::uint64_t maxImagePixels = 24'000'000;

struct JpegError {
    jpeg_error_mgr manager{};
    jmp_buf jump{};
    char message[JMSG_LENGTH_MAX]{};
    unsigned warnings{};
};

struct CoefficientHistograms {
    std::array<std::array<std::uint32_t, coefficientBins>, frequencies.size()> values{};
    std::array<std::uint32_t, frequencies.size()> nonzero{};
    std::uint32_t blocks{};
};

void jpegErrorExit(j_common_ptr common) {
    auto* error = reinterpret_cast<JpegError*>(common->err);
    (*common->err->format_message)(common, error->message);
    longjmp(error->jump, 1);
}

void jpegEmitMessage(j_common_ptr common, int messageLevel) {
    if (messageLevel < 0) {
        auto* error = reinterpret_cast<JpegError*>(common->err);
        ++error->warnings;
    }
}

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
    if (sampleCount < minimumHistogramSamples) return {};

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
    auto decoder = std::make_unique<jpeg_decompress_struct>();
    auto error = std::make_unique<JpegError>();
    auto histograms = std::make_unique<CoefficientHistograms>();
    decoder->err = jpeg_std_error(&error->manager);
    error->manager.error_exit = &jpegErrorExit;
    error->manager.emit_message = &jpegEmitMessage;

    if (setjmp(error->jump)) {
        if (decoder->mem) jpeg_destroy_decompress(decoder.get());
        result.evidence.push_back(std::string("DCT coefficient parsing incomplete: ") +
                                  (error->message[0] ? error->message : "JPEG decoder error"));
        recordElapsed(result, started);
        return result;
    }

    jpeg_create_decompress(decoder.get());
    jpeg_mem_src(decoder.get(), bytes.data(), static_cast<unsigned long>(bytes.size()));
    if (jpeg_read_header(decoder.get(), TRUE) != JPEG_HEADER_OK) {
        jpeg_destroy_decompress(decoder.get());
        result.evidence.push_back("JPEG image header is unavailable to the coefficient reader.");
        recordElapsed(result, started);
        return result;
    }
    if (decoder->data_precision != 8 || decoder->num_components <= 0) {
        jpeg_destroy_decompress(decoder.get());
        result.evidence.push_back("Unsupported JPEG precision or component layout for DCT sampling.");
        recordElapsed(result, started);
        return result;
    }
    const std::uint64_t pixelCount = std::uint64_t(decoder->image_width) * decoder->image_height;
    if (decoder->image_width == 0 || decoder->image_height == 0 ||
        decoder->image_width > maxImageEdge || decoder->image_height > maxImageEdge ||
        pixelCount > maxImagePixels) {
        jpeg_destroy_decompress(decoder.get());
        result.evidence.push_back("JPEG raster dimensions exceed the 12000 px edge or 24 MP coefficient-reader limit.");
        recordElapsed(result, started);
        return result;
    }

    jvirt_barray_ptr* coefficientArrays = jpeg_read_coefficients(decoder.get());
    if (!coefficientArrays || decoder->comp_info[0].width_in_blocks == 0 ||
        decoder->comp_info[0].height_in_blocks == 0) {
        jpeg_destroy_decompress(decoder.get());
        result.evidence.push_back("JPEG component 0 has no readable DCT coefficient blocks.");
        recordElapsed(result, started);
        return result;
    }

    const JDIMENSION width = decoder->comp_info[0].width_in_blocks;
    const JDIMENSION height = decoder->comp_info[0].height_in_blocks;
    const std::uint64_t totalBlocks = std::uint64_t(width) * height;
    const JDIMENSION stride = totalBlocks > maxSampledBlocks ? 2 : 1;
    for (JDIMENSION blockY = 0; blockY < height && histograms->blocks < maxSampledBlocks;
         blockY += stride) {
        JBLOCKARRAY row = decoder->mem->access_virt_barray(
            reinterpret_cast<j_common_ptr>(decoder.get()), coefficientArrays[0], blockY, 1, FALSE);
        for (JDIMENSION blockX = 0; blockX < width && histograms->blocks < maxSampledBlocks;
             blockX += stride) {
            const JBLOCK& block = row[0][blockX];
            ++histograms->blocks;
            for (std::size_t frequency = 0; frequency < frequencies.size(); ++frequency) {
                const auto [v, u] = frequencies[frequency];
                const int coefficient = block[v * 8 + u];
                if (coefficient == 0) continue;
                const auto bin = static_cast<std::size_t>(coefficient + 32768);
                ++histograms->values[frequency][bin];
                ++histograms->nonzero[frequency];
            }
        }
    }
    const unsigned warningCount = error->warnings;
    jpeg_finish_decompress(decoder.get());
    jpeg_destroy_decompress(decoder.get());

    double maximumAmplitude = 0.0;
    unsigned validFrequencies = 0;
    for (std::size_t frequency = 0; frequency < frequencies.size(); ++frequency) {
        const auto nonzero = histograms->nonzero[frequency];
        if (nonzero < minimumHistogramSamples) continue;
        const auto peak = detail::histogramPeriodicity(histograms->values[frequency]);
        if (peak.period == 0) continue;
        maximumAmplitude = std::max(maximumAmplitude, peak.amplitude);
        ++validFrequencies;
        const auto [v, u] = frequencies[frequency];
        result.evidence.push_back("component=0 AC-frequency=(" + std::to_string(v) + "," +
                                  std::to_string(u) + ") nonzero-coefficients=" +
                                  std::to_string(nonzero) + " sampled-blocks=" +
                                  std::to_string(histograms->blocks) + " dominant-period=" +
                                  std::to_string(peak.period) + " raw-amplitude=" +
                                  amplitudeText(peak.amplitude));
    }
    if (histograms->blocks > 0) {
        result.evidence.push_back("component=0 sampled DCT blocks=" +
                                  std::to_string(histograms->blocks) + " of " +
                                  std::to_string(totalBlocks));
    }
    if (warningCount > 0) {
        result.limitations.push_back("The JPEG coefficient reader reported " +
                                     std::to_string(warningCount) + " warning(s).");
    }
    if (validFrequencies >= 3) {
        result.raw_signal = maximumAmplitude;
        result.signal_description =
            "Maximum normalized Fourier amplitude after subtracting the mean of 64 surrounding bins, "
            "over selected AC coefficient histograms and periods 2-16; unitless raw statistic, not probability.";
        result.status = warningCount == 0 ? EngineStatus::analyzed : EngineStatus::insufficient_input;
    } else {
        result.evidence.push_back("Insufficient nonzero AC coefficient samples for a periodicity signal.");
    }
    recordElapsed(result, started);
    return result;
}

} // namespace sy
