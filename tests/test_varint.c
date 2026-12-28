#include "reaper/varint.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void round_trip_boundary_values(void) {
    static const uint64_t values[] = {
        UINT64_C(0), UINT64_C(1), UINT64_C(127), UINT64_C(128),
        UINT64_C(129), UINT64_C(16383), UINT64_C(16384),
        UINT64_C(2097151), UINT64_C(2097152), UINT64_MAX
    };
    size_t index;
    for (index = 0U; index < sizeof(values) / sizeof(values[0]); ++index) {
        uint8_t bytes[10] = { 0U };
        size_t written = 0U;
        size_t consumed = 0U;
        uint64_t decoded = UINT64_MAX;
        assert(reaper_uleb128_u64_encode(values[index], bytes, sizeof(bytes), &written) == REAPER_VARINT_OK);
        assert(written == reaper_uleb128_u64_encoded_size(values[index]));
        assert(reaper_uleb128_u64_decode(bytes, written, &decoded, &consumed) == REAPER_VARINT_OK);
        assert(decoded == values[index] && consumed == written);
    }
}

static void size_boundaries(void) {
    assert(reaper_uleb128_u64_encoded_size(UINT64_C(0)) == 1U);
    assert(reaper_uleb128_u64_encoded_size(UINT64_C(127)) == 1U);
    assert(reaper_uleb128_u64_encoded_size(UINT64_C(128)) == 2U);
    assert(reaper_uleb128_u64_encoded_size(UINT64_C(16383)) == 2U);
    assert(reaper_uleb128_u64_encoded_size(UINT64_C(16384)) == 3U);
    assert(reaper_uleb128_u64_encoded_size(UINT64_MAX) == 10U);
}

static void encode_capacity_and_arguments(void) {
    uint8_t bytes[2] = { UINT8_C(0xa5), UINT8_C(0x5a) };
    size_t written = 77U;
    assert(reaper_uleb128_u64_encode(UINT64_C(128), bytes, 1U, &written) == REAPER_VARINT_OUTPUT_TOO_SMALL);
    assert(written == 77U && bytes[0] == UINT8_C(0xa5) && bytes[1] == UINT8_C(0x5a));
    assert(reaper_uleb128_u64_encode(UINT64_C(1), NULL, 1U, &written) == REAPER_VARINT_INVALID_ARGUMENT);
    assert(reaper_uleb128_u64_encode(UINT64_C(1), bytes, sizeof(bytes), NULL) == REAPER_VARINT_INVALID_ARGUMENT);
}

static void decode_one_value_and_report_consumption(void) {
    static const uint8_t bytes[] = { UINT8_C(0xac), UINT8_C(0x02), UINT8_C(0x7f) };
    uint64_t value = 0U;
    size_t consumed = 0U;
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), &value, &consumed) == REAPER_VARINT_OK);
    assert(value == UINT64_C(300) && consumed == 2U);
}

static void truncated_input_preserves_outputs(void) {
    static const uint8_t bytes[] = { UINT8_C(0x80) };
    uint64_t value = UINT64_C(1234);
    size_t consumed = 55U;
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), &value, &consumed) == REAPER_VARINT_TRUNCATED);
    assert(value == UINT64_C(1234) && consumed == 55U);
    assert(reaper_uleb128_u64_decode(bytes, 0U, &value, &consumed) == REAPER_VARINT_TRUNCATED);
}

static void reject_noncanonical_encoding(void) {
    static const uint8_t overlong_zero[] = { UINT8_C(0x80), UINT8_C(0x00) };
    uint64_t value = UINT64_C(9);
    size_t consumed = 8U;
    assert(reaper_uleb128_u64_decode(overlong_zero, sizeof(overlong_zero), &value, &consumed) == REAPER_VARINT_NON_CANONICAL);
    assert(value == UINT64_C(9) && consumed == 8U);
}

static void reject_u64_overflow(void) {
    uint8_t bytes[10];
    uint64_t value = 0U;
    size_t consumed = 0U;
    size_t index;
    memset(bytes, UINT8_C(0xff), sizeof(bytes));
    bytes[9] = UINT8_C(0x02);
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), &value, &consumed) == REAPER_VARINT_OVERFLOW);
    for (index = 0U; index < sizeof(bytes); ++index) {
        bytes[index] = UINT8_C(0xff);
    }
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), &value, &consumed) == REAPER_VARINT_OVERFLOW);
}

static void reject_missing_decode_arguments(void) {
    static const uint8_t bytes[] = { UINT8_C(0x01) };
    uint64_t value = 0U;
    size_t consumed = 0U;
    assert(reaper_uleb128_u64_decode(NULL, sizeof(bytes), &value, &consumed) == REAPER_VARINT_INVALID_ARGUMENT);
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), NULL, &consumed) == REAPER_VARINT_INVALID_ARGUMENT);
    assert(reaper_uleb128_u64_decode(bytes, sizeof(bytes), &value, NULL) == REAPER_VARINT_INVALID_ARGUMENT);
}

int main(void) {
    round_trip_boundary_values();
    size_boundaries();
    encode_capacity_and_arguments();
    decode_one_value_and_report_consumption();
    truncated_input_preserves_outputs();
    reject_noncanonical_encoding();
    reject_u64_overflow();
    reject_missing_decode_arguments();
    puts("Reaper ULEB128 codec tests: 8 groups passed");
    return 0;
}
