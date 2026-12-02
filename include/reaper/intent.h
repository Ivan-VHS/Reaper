#ifndef REAPER_INTENT_H
#define REAPER_INTENT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_INTENT_ABI_VERSION UINT32_C(1)
#define REAPER_INTENT_MAX_DIMENSIONS 64u
#define REAPER_INTENT_MAX_RECORDS 65536u
#define REAPER_INTENT_MAX_COMBINATIONS 65536u
#define REAPER_INTENT_MAX_TEXT_BYTES 1048576u
#define REAPER_INTENT_MAX_NAMES 4096u

typedef enum {
    REAPER_INTENT_VALUE_NULL = 0,
    REAPER_INTENT_VALUE_BOOL,
    REAPER_INTENT_VALUE_I64,
    REAPER_INTENT_VALUE_TEXT
} ReaperIntentValueKind;

/* Text is a borrowed byte slice. The caller retains ownership for the call. */
typedef struct {
    ReaperIntentValueKind kind;
    union {
        int boolean;
        int64_t i64;
        struct {
            const char *data;
            size_t length;
        } text;
    } as;
} ReaperIntentValue;

typedef enum {
    REAPER_INTENT_GET_FOUND = 0,
    REAPER_INTENT_GET_MISSING,
    REAPER_INTENT_GET_EXPLICIT_NULL,
    REAPER_INTENT_GET_INVALID
} ReaperIntentGetStatus;

typedef struct {
    ReaperIntentGetStatus status;
    size_t source_index;
    ReaperIntentValue value;
} ReaperIntentGetResult;

typedef enum {
    REAPER_INTENT_STREAM_STEM = 1,
    REAPER_INTENT_STREAM_STEAM = 2,
    REAPER_INTENT_STREAM_STREAM = 3,
    REAPER_INTENT_STREAM_INITIATIVE = 4
} ReaperIntentStreamKind;

typedef struct {
    ReaperIntentStreamKind kind;
    const char *key;
    ReaperIntentValue value;
    uint32_t source_order;
} ReaperIntentRecord;

typedef struct {
    const ReaperIntentValue *items;
    size_t count;
} ReaperIntentDimension;

typedef struct {
    size_t tuple_count;
    size_t dimension_count;
} ReaperIntentDecartResult;

typedef struct {
    const char *const *items;
    size_t count;
} ReaperIntentNameSet;

typedef struct {
    const char **items;
    size_t capacity;
} ReaperIntentNameBuffer;

typedef struct {
    int complete;
    size_t missing_operation_count;
    size_t missing_include_count;
} ReaperIntentCompleteness;

typedef enum {
    REAPER_INTENT_EFFECT_IO = UINT32_C(1) << 0,
    REAPER_INTENT_EFFECT_STATE = UINT32_C(1) << 1,
    REAPER_INTENT_EFFECT_ALLOCATE = UINT32_C(1) << 2,
    REAPER_INTENT_EFFECT_PROCESS = UINT32_C(1) << 3,
    REAPER_INTENT_EFFECT_NETWORK = UINT32_C(1) << 4,
    REAPER_INTENT_EFFECT_DEVICE = UINT32_C(1) << 5,
    REAPER_INTENT_EFFECT_CLOCK = UINT32_C(1) << 6,
    REAPER_INTENT_EFFECT_PANIC = UINT32_C(1) << 7
} ReaperIntentEffect;

#define REAPER_INTENT_EFFECT_ALL (UINT32_C(0xff))

typedef enum {
    REAPER_INTENT_NULL_EXPLICIT = 1
} ReaperIntentNullPolicy;

typedef struct {
    uint32_t abi_version;
    size_t maximum_dimensions;
    size_t maximum_combinations;
    uint32_t permitted_effects;
    ReaperIntentNullPolicy null_policy;
    int deterministic_order;
    int transactional_output;
} ReaperIntentFramework;

typedef enum {
    REAPER_INTENT_ERROR_NONE = 0,
    REAPER_INTENT_ERROR_INVALID_ARGUMENT,
    REAPER_INTENT_ERROR_INVALID_VALUE,
    REAPER_INTENT_ERROR_INVALID_RECORD,
    REAPER_INTENT_ERROR_LIMIT,
    REAPER_INTENT_ERROR_BUFFER_TOO_SMALL,
    REAPER_INTENT_ERROR_INVALID_NAME,
    REAPER_INTENT_ERROR_UNKNOWN_EFFECT
} ReaperIntentErrorCode;

typedef struct {
    ReaperIntentErrorCode code;
    size_t item_index;
    char message[160];
} ReaperIntentError;

/*
 * Safe source retrieval. An out-of-range index yields GET_MISSING. A null
 * value yields GET_EXPLICIT_NULL and is never dereferenced or coerced.
 * The result is written only after the pointer and record bounds are checked.
 */
int reaper_intent_get_at(
    const ReaperIntentValue *items,
    size_t count,
    size_t index,
    ReaperIntentGetResult *result,
    ReaperIntentError *error
);

/* Stable, allocation-free channel projections; source order is preserved. */
int reaper_intent_select_kind(
    ReaperIntentStreamKind kind,
    const ReaperIntentRecord *records,
    size_t record_count,
    ReaperIntentRecord *output,
    size_t output_capacity,
    size_t *output_count,
    ReaperIntentError *error
);

int reaper_intent_get_stem(
    const ReaperIntentRecord *records, size_t record_count,
    ReaperIntentRecord *output, size_t output_capacity,
    size_t *output_count, ReaperIntentError *error
);
int reaper_intent_get_steam(
    const ReaperIntentRecord *records, size_t record_count,
    ReaperIntentRecord *output, size_t output_capacity,
    size_t *output_count, ReaperIntentError *error
);
int reaper_intent_get_stream(
    const ReaperIntentRecord *records, size_t record_count,
    ReaperIntentRecord *output, size_t output_capacity,
    size_t *output_count, ReaperIntentError *error
);
int reaper_intent_get_initiative(
    const ReaperIntentRecord *records, size_t record_count,
    ReaperIntentRecord *output, size_t output_capacity,
    size_t *output_count, ReaperIntentError *error
);

/*
 * Bounded Cartesian expansion. The rightmost dimension varies fastest.
 * Output is a flat row-major array of tuple_count * dimension_count values.
 * No partial output is written on limit or capacity failure. Zero dimensions
 * produce one empty tuple; any empty dimension produces zero tuples.
 */
int reaper_intent_decart_l(
    const ReaperIntentDimension *dimensions,
    size_t dimension_count,
    size_t maximum_combinations,
    ReaperIntentValue *output,
    size_t output_capacity,
    ReaperIntentDecartResult *result,
    ReaperIntentError *error
);

/*
 * Verify required operation/include closure. Missing-name output buffers are
 * caller-owned; returned pointers borrow strings from the required sets.
 * Required sets must contain unique, valid names.
 */
int reaper_intent_complete_all(
    ReaperIntentNameSet required_operations,
    ReaperIntentNameSet available_operations,
    ReaperIntentNameSet required_includes,
    ReaperIntentNameSet available_includes,
    ReaperIntentNameBuffer missing_operations,
    ReaperIntentNameBuffer missing_includes,
    ReaperIntentCompleteness *result,
    ReaperIntentError *error
);

/* The example method succeeds only when expected and observed values match. */
int reaper_intent_method_example(
    const ReaperIntentValue *expected,
    const ReaperIntentValue *observed,
    int *matches,
    ReaperIntentError *error
);

/* Sanctuary means a pure function boundary: the declared effect mask is zero. */
int reaper_intent_function_sanctuary(
    uint32_t declared_effects,
    int *is_sanctuary,
    ReaperIntentError *error
);

/* Create the immutable, explicit-null framework descriptor. */
int reaper_intent_framework_create(
    size_t maximum_combinations,
    ReaperIntentFramework *framework,
    ReaperIntentError *error
);

#ifdef __cplusplus
}
#endif

#endif
