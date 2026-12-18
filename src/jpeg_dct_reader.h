#pragma once

#include <stdint.h>

#define SY_JPEG_DCT_FREQUENCY_COUNT 7
#define SY_JPEG_DCT_COEFFICIENT_BINS 65536
#define SY_JPEG_DCT_MINIMUM_HISTOGRAM_SAMPLES 1024

typedef enum sy_jpeg_dct_read_status {
    SY_JPEG_DCT_DECODE_ERROR = 0,
    SY_JPEG_DCT_HEADER_UNAVAILABLE = 1,
    SY_JPEG_DCT_UNSUPPORTED_LAYOUT = 2,
    SY_JPEG_DCT_DIMENSIONS_EXCEED_LIMIT = 3,
    SY_JPEG_DCT_NO_COEFFICIENTS = 4,
    SY_JPEG_DCT_SUCCESS = 5,
} sy_jpeg_dct_read_status;

typedef struct sy_jpeg_dct_read_data {
    uint32_t histograms[SY_JPEG_DCT_FREQUENCY_COUNT][SY_JPEG_DCT_COEFFICIENT_BINS];
    uint32_t nonzero[SY_JPEG_DCT_FREQUENCY_COUNT];
    uint32_t sampled_blocks;
    uint64_t total_blocks;
    uint32_t warning_count;
    uint32_t status;
    char message[256];
} sy_jpeg_dct_read_data;

#ifdef __cplusplus
extern "C" {
#endif
void sy_read_jpeg_dct_coefficients(const uint8_t* source, unsigned long source_size,
                                   sy_jpeg_dct_read_data* output);
#ifdef __cplusplus
}
#endif
