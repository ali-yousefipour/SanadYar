#include "jpeg_dct_reader.h"

#include <limits.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jpeglib.h>

#define SY_JPEG_DCT_MAX_SOURCE_BYTES (64UL * 1024UL * 1024UL)
#define SY_JPEG_DCT_MAX_SAMPLED_BLOCKS 150000U
#define SY_JPEG_DCT_MAX_IMAGE_EDGE 12000U
#define SY_JPEG_DCT_MAX_IMAGE_PIXELS UINT64_C(24000000)
#define SY_JPEG_DCT_MESSAGE_CAPACITY 256

#if JMSG_LENGTH_MAX > SY_JPEG_DCT_MESSAGE_CAPACITY
#error "Increase SY_JPEG_DCT_MESSAGE_CAPACITY for this libjpeg-turbo build."
#endif

typedef struct sy_jpeg_dct_error {
    jmp_buf* jump;
    char message[SY_JPEG_DCT_MESSAGE_CAPACITY];
    uint32_t warnings;
} sy_jpeg_dct_error;

static const unsigned sy_jpeg_dct_frequencies[SY_JPEG_DCT_FREQUENCY_COUNT][2] = {
    {0, 1}, {1, 0}, {1, 1}, {0, 2}, {2, 0}, {1, 2}, {2, 1},
};

static void sy_copy_message(char destination[SY_JPEG_DCT_MESSAGE_CAPACITY], const char* source) {
    size_t index = 0;
    if (source != NULL) {
        while (index + 1U < SY_JPEG_DCT_MESSAGE_CAPACITY && source[index] != '\0') {
            destination[index] = source[index];
            ++index;
        }
    }
    destination[index] = '\0';
}

static void sy_destroy_reader(struct jpeg_decompress_struct* decoder, struct jpeg_error_mgr* manager,
                              jmp_buf* jump, sy_jpeg_dct_error* error) {
    if (decoder != NULL) {
        if (decoder->mem != NULL) jpeg_destroy_decompress(decoder);
        free(decoder);
    }
    free(manager);
    free(jump);
    free(error);
}

static void sy_jpeg_error_exit(j_common_ptr common) {
    sy_jpeg_dct_error* error = (sy_jpeg_dct_error*)common->client_data;
    (*common->err->format_message)(common, error->message);
    longjmp(*error->jump, 1);
}

static void sy_jpeg_emit_message(j_common_ptr common, int message_level) {
    if (message_level < 0) {
        sy_jpeg_dct_error* error = (sy_jpeg_dct_error*)common->client_data;
        if (error->warnings < UINT32_MAX) ++error->warnings;
    }
}

void sy_read_jpeg_dct_coefficients(const uint8_t* source, unsigned long source_size,
                                   sy_jpeg_dct_read_data* output) {
    struct jpeg_decompress_struct* decoder;
    struct jpeg_error_mgr* manager;
    jmp_buf* jump;
    sy_jpeg_dct_error* error;
    jvirt_barray_ptr* coefficient_arrays;
    JDIMENSION width;
    JDIMENSION height;
    uint64_t pixel_count;
    uint64_t block_count;
    JDIMENSION block_y;

    if (output == NULL) return;
    memset(output, 0, sizeof(*output));
    output->status = SY_JPEG_DCT_DECODE_ERROR;

    if (source == NULL || source_size == 0UL || source_size > SY_JPEG_DCT_MAX_SOURCE_BYTES) {
        sy_copy_message(output->message, "JPEG source is empty or exceeds the 64 MiB coefficient-reader limit.");
        return;
    }

    decoder = (struct jpeg_decompress_struct*)calloc(1U, sizeof(*decoder));
    manager = (struct jpeg_error_mgr*)calloc(1U, sizeof(*manager));
    jump = (jmp_buf*)malloc(sizeof(*jump));
    error = (sy_jpeg_dct_error*)calloc(1U, sizeof(*error));
    if (decoder == NULL || manager == NULL || jump == NULL || error == NULL) {
        sy_copy_message(output->message, "Unable to allocate the bounded JPEG reader state.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    error->jump = jump;
    decoder->client_data = error;
    decoder->err = jpeg_std_error(manager);
    manager->error_exit = sy_jpeg_error_exit;
    manager->emit_message = sy_jpeg_emit_message;

    if (setjmp(*jump) != 0) {
        output->warning_count = error->warnings;
        sy_copy_message(output->message, error->message[0] != '\0' ? error->message : "JPEG decoder error.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    jpeg_create_decompress(decoder);
    jpeg_mem_src(decoder, source, source_size);
    if (jpeg_read_header(decoder, TRUE) != JPEG_HEADER_OK) {
        output->status = SY_JPEG_DCT_HEADER_UNAVAILABLE;
        sy_copy_message(output->message, "JPEG image header is unavailable to the coefficient reader.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    if (decoder->data_precision != 8 || decoder->num_components <= 0) {
        output->status = SY_JPEG_DCT_UNSUPPORTED_LAYOUT;
        sy_copy_message(output->message, "Unsupported JPEG precision or component layout for DCT sampling.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    pixel_count = (uint64_t)decoder->image_width * (uint64_t)decoder->image_height;
    if (decoder->image_width == 0U || decoder->image_height == 0U ||
        decoder->image_width > SY_JPEG_DCT_MAX_IMAGE_EDGE ||
        decoder->image_height > SY_JPEG_DCT_MAX_IMAGE_EDGE ||
        pixel_count > SY_JPEG_DCT_MAX_IMAGE_PIXELS) {
        output->status = SY_JPEG_DCT_DIMENSIONS_EXCEED_LIMIT;
        sy_copy_message(output->message,
                        "JPEG raster dimensions exceed the 12000 px edge or 24 MP coefficient-reader limit.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    coefficient_arrays = jpeg_read_coefficients(decoder);
    if (coefficient_arrays == NULL || decoder->comp_info[0].width_in_blocks == 0U ||
        decoder->comp_info[0].height_in_blocks == 0U) {
        output->status = SY_JPEG_DCT_NO_COEFFICIENTS;
        sy_copy_message(output->message, "JPEG component 0 has no readable DCT coefficient blocks.");
        sy_destroy_reader(decoder, manager, jump, error);
        return;
    }

    width = decoder->comp_info[0].width_in_blocks;
    height = decoder->comp_info[0].height_in_blocks;
    block_count = (uint64_t)width * (uint64_t)height;
    output->total_blocks = block_count;

    for (block_y = 0U; block_y < height; ++block_y) {
        JBLOCKARRAY row = decoder->mem->access_virt_barray(
            (j_common_ptr)decoder, coefficient_arrays[0], block_y, (JDIMENSION)1U, FALSE);
        JDIMENSION block_x;
        for (block_x = 0U; block_x < width; ++block_x) {
            const uint64_t block_index = (uint64_t)block_y * (uint64_t)width + (uint64_t)block_x;
            int should_sample = block_count <= (uint64_t)SY_JPEG_DCT_MAX_SAMPLED_BLOCKS;
            if (!should_sample) {
                if (block_index == 0U) {
                    should_sample = 1;
                } else {
                    const uint64_t current_bucket =
                        block_index * (uint64_t)SY_JPEG_DCT_MAX_SAMPLED_BLOCKS / block_count;
                    const uint64_t previous_bucket =
                        (block_index - UINT64_C(1)) * (uint64_t)SY_JPEG_DCT_MAX_SAMPLED_BLOCKS / block_count;
                    should_sample = current_bucket != previous_bucket;
                }
            }
            if (!should_sample) continue;

            ++output->sampled_blocks;
            {
                const JBLOCK* block = &row[0][block_x];
                size_t frequency;
                for (frequency = 0U; frequency < SY_JPEG_DCT_FREQUENCY_COUNT; ++frequency) {
                    const unsigned v = sy_jpeg_dct_frequencies[frequency][0];
                    const unsigned u = sy_jpeg_dct_frequencies[frequency][1];
                    const int coefficient = (*block)[v * 8U + u];
                    if (coefficient != 0) {
                        const size_t bin = (size_t)(coefficient + 32768);
                        ++output->histograms[frequency][bin];
                        ++output->nonzero[frequency];
                    }
                }
            }
        }
    }

    output->warning_count = error->warnings;
    jpeg_finish_decompress(decoder);
    output->status = SY_JPEG_DCT_SUCCESS;
    sy_destroy_reader(decoder, manager, jump, error);
}
