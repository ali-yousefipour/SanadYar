#include "jpeg_dct_reader.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstdint>

#include <setjmp.h>
#include <jpeglib.h>

namespace sy::detail {
namespace {

constexpr std::size_t maxSampledBlocks = 150'000;
constexpr std::uint32_t maxImageEdge = 12'000;
constexpr std::uint64_t maxImagePixels = 24'000'000;
constexpr std::size_t messageCapacity = 256;
constexpr unsigned frequencies[jpegDctFrequencyCount][2] = {
    {0, 1}, {1, 0}, {1, 1}, {0, 2}, {2, 0}, {1, 2}, {2, 1},
};

struct JpegError {
    jpeg_error_mgr manager;
    jmp_buf* jump;
    char message[messageCapacity];
    unsigned warnings;
    unsigned reserved;
};

static_assert(JMSG_LENGTH_MAX <= messageCapacity);

void copyMessage(char* destination, const char* source) noexcept {
    if (!source) {
        destination[0] = '\0';
        return;
    }
    std::size_t index = 0;
    for (; index + 1 < messageCapacity && source[index] != '\0'; ++index) {
        destination[index] = source[index];
    }
    destination[index] = '\0';
}

void destroyReader(jpeg_decompress_struct* decoder, jmp_buf* jump, JpegError* error) noexcept {
    if (decoder && decoder->mem) jpeg_destroy_decompress(decoder);
    std::free(decoder);
    std::free(jump);
    std::free(error);
}

void jpegErrorExit(j_common_ptr common) {
    auto* error = reinterpret_cast<JpegError*>(common->err);
    (*common->err->format_message)(common, error->message);
    longjmp(*error->jump, 1);
}

void jpegEmitMessage(j_common_ptr common, int messageLevel) {
    if (messageLevel < 0) {
        auto* error = reinterpret_cast<JpegError*>(common->err);
        ++error->warnings;
    }
}

} // namespace

void readJpegDctCoefficients(const std::uint8_t* source, unsigned long source_size,
                             JpegDctReadData* output) noexcept {
    if (!output) return;
    output->status = JpegDctReadStatus::decode_error;
    output->message[0] = '\0';

    auto* decoder = static_cast<jpeg_decompress_struct*>(std::calloc(1, sizeof(jpeg_decompress_struct)));
    auto* jump = static_cast<jmp_buf*>(std::malloc(sizeof(jmp_buf)));
    auto* error = static_cast<JpegError*>(std::calloc(1, sizeof(JpegError)));
    if (!decoder || !jump || !error) {
        copyMessage(output->message, "Unable to allocate the bounded JPEG reader state.");
        destroyReader(decoder, jump, error);
        return;
    }

    error->jump = jump;
    decoder->err = jpeg_std_error(&error->manager);
    error->manager.error_exit = &jpegErrorExit;
    error->manager.emit_message = &jpegEmitMessage;

    if (setjmp(*jump)) {
        output->warning_count = error->warnings;
        copyMessage(output->message, error->message[0] ? error->message : "JPEG decoder error.");
        destroyReader(decoder, jump, error);
        return;
    }

    jpeg_create_decompress(decoder);
    jpeg_mem_src(decoder, source, source_size);
    if (jpeg_read_header(decoder, TRUE) != JPEG_HEADER_OK) {
        output->status = JpegDctReadStatus::header_unavailable;
        copyMessage(output->message, "JPEG image header is unavailable to the coefficient reader.");
        destroyReader(decoder, jump, error);
        return;
    }
    if (decoder->data_precision != 8 || decoder->num_components <= 0) {
        output->status = JpegDctReadStatus::unsupported_layout;
        copyMessage(output->message, "Unsupported JPEG precision or component layout for DCT sampling.");
        destroyReader(decoder, jump, error);
        return;
    }
    const std::uint64_t pixelCount = std::uint64_t(decoder->image_width) * decoder->image_height;
    if (decoder->image_width == 0 || decoder->image_height == 0 ||
        decoder->image_width > maxImageEdge || decoder->image_height > maxImageEdge ||
        pixelCount > maxImagePixels) {
        output->status = JpegDctReadStatus::dimensions_exceed_limit;
        copyMessage(output->message, "JPEG raster dimensions exceed the 12000 px edge or 24 MP coefficient-reader limit.");
        destroyReader(decoder, jump, error);
        return;
    }

    jvirt_barray_ptr* coefficientArrays = jpeg_read_coefficients(decoder);
    if (!coefficientArrays || decoder->comp_info[0].width_in_blocks == 0 ||
        decoder->comp_info[0].height_in_blocks == 0) {
        output->status = JpegDctReadStatus::no_coefficients;
        copyMessage(output->message, "JPEG component 0 has no readable DCT coefficient blocks.");
        destroyReader(decoder, jump, error);
        return;
    }

    const JDIMENSION width = decoder->comp_info[0].width_in_blocks;
    const JDIMENSION height = decoder->comp_info[0].height_in_blocks;
    output->total_blocks = std::uint64_t(width) * height;
    const JDIMENSION stride = output->total_blocks > maxSampledBlocks ? 2 : 1;
    for (JDIMENSION blockY = 0; blockY < height && output->sampled_blocks < maxSampledBlocks;
         blockY += stride) {
        JBLOCKARRAY row = decoder->mem->access_virt_barray(
            reinterpret_cast<j_common_ptr>(decoder), coefficientArrays[0], blockY, 1, FALSE);
        for (JDIMENSION blockX = 0; blockX < width && output->sampled_blocks < maxSampledBlocks;
             blockX += stride) {
            const JBLOCK& block = row[0][blockX];
            ++output->sampled_blocks;
            for (std::size_t frequency = 0; frequency < jpegDctFrequencyCount; ++frequency) {
                const unsigned v = frequencies[frequency][0];
                const unsigned u = frequencies[frequency][1];
                const int coefficient = block[v * 8 + u];
                if (coefficient == 0) continue;
                const std::size_t bin = static_cast<std::size_t>(coefficient + 32768);
                ++output->histograms[frequency][bin];
                ++output->nonzero[frequency];
            }
        }
    }

    output->warning_count = error->warnings;
    jpeg_finish_decompress(decoder);
    output->status = JpegDctReadStatus::success;
    jpeg_destroy_decompress(decoder);
    std::free(decoder);
    std::free(jump);
    std::free(error);
}

} // namespace sy::detail
