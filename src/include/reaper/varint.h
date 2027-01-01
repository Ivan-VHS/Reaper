#ifndef REAPER_VARINT_H
#define REAPER_VARINT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_VARINT_OK = 0,
    REAPER_VARINT_INVALID_ARGUMENT = -1,
    REAPER_VARINT_OUTPUT_TOO_SMALL = -2,
    REAPER_VARINT_TRUNCATED = -3,
    REAPER_VARINT_OVERFLOW = -4,
    REAPER_VARINT_NON_CANONICAL = -5
} ReaperVarintStatus;

size_t reaper_uleb128_u64_encoded_size(uint64_t value);

ReaperVarintStatus reaper_uleb128_u64_encode(
    uint64_t value, uint8_t *output, size_t output_capacity, size_t *written
);

ReaperVarintStatus reaper_uleb128_u64_decode(
    const uint8_t *input, size_t input_length, uint64_t *value, size_t *consumed
);

#ifdef __cplusplus
}
#endif
#endif
