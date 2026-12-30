#include "reaper/varint.h"

size_t reaper_uleb128_u64_encoded_size(uint64_t value) {
    size_t length = 1U;
    while (value >= UINT64_C(0x80)) {
        value >>= 7U;
        ++length;
    }
    return length;
}

ReaperVarintStatus reaper_uleb128_u64_encode(
    uint64_t value, uint8_t *output, size_t output_capacity, size_t *written
) {
    size_t required;
    size_t index = 0U;

    if (output == NULL || written == NULL) {
        return REAPER_VARINT_INVALID_ARGUMENT;
    }
    required = reaper_uleb128_u64_encoded_size(value);
    if (output_capacity < required) {
        return REAPER_VARINT_OUTPUT_TOO_SMALL;
    }
    while (value >= UINT64_C(0x80)) {
        output[index] = (uint8_t)((value & UINT64_C(0x7f)) | UINT64_C(0x80));
        value >>= 7U;
        ++index;
    }
    output[index] = (uint8_t)value;
    *written = index + 1U;
    return REAPER_VARINT_OK;
}

ReaperVarintStatus reaper_uleb128_u64_decode(
    const uint8_t *input, size_t input_length, uint64_t *value, size_t *consumed
) {
    uint64_t decoded = 0U;
    size_t index;

    if (input == NULL || value == NULL || consumed == NULL) {
        return REAPER_VARINT_INVALID_ARGUMENT;
    }
    for (index = 0U; index < 10U; ++index) {
        uint8_t byte;
        uint8_t payload;
        if (index >= input_length) {
            return REAPER_VARINT_TRUNCATED;
        }
        byte = input[index];
        payload = (uint8_t)(byte & UINT8_C(0x7f));
        /* Only bit 63 is available in the tenth byte of a uint64_t. */
        if (index == 9U && (payload > 1U || (byte & UINT8_C(0x80)) != 0U)) {
            return REAPER_VARINT_OVERFLOW;
        }
        decoded |= (uint64_t)payload << (7U * index);
        if ((byte & UINT8_C(0x80)) == 0U) {
            if (index > 0U && payload == 0U) {
                return REAPER_VARINT_NON_CANONICAL;
            }
            *value = decoded;
            *consumed = index + 1U;
            return REAPER_VARINT_OK;
        }
    }
    return REAPER_VARINT_OVERFLOW;
}
