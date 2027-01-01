#ifndef REAPER_DABI64_RUNTIME_H
#define REAPER_DABI64_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DABI64_VERSION 1u
#define REAPER_DABI64_NO_SLOT UINT64_MAX
#define REAPER_DABI64_RUNTIME_MAX_DEPTH 128u
#define REAPER_DABI_RUNTIME_MAX_OPEN_FILES 128u
#define REAPER_DABI_RUNTIME_MAX_FILE_READ_BYTES (64u * 1024u)

typedef enum ReaperDabiStatus {
    REAPER_DABI_OK = 0,
    REAPER_DABI_INVALID_ARGUMENT,
    REAPER_DABI_ABI_MISMATCH,
    REAPER_DABI_INVALID_VALUE,
    REAPER_DABI_ARITY_ERROR,
    REAPER_DABI_TYPE_ERROR,
    REAPER_DABI_RANGE_ERROR,
    REAPER_DABI_OUT_OF_MEMORY,
    REAPER_DABI_IO_ERROR,
    REAPER_DABI_UNSUPPORTED,
    REAPER_DABI_RUNTIME_BUSY
} ReaperDabiStatus;

typedef enum ReaperDabiTag {
    REAPER_DABI_TAG_UNIT = 0,
    REAPER_DABI_TAG_I64,
    REAPER_DABI_TAG_BOOL,
    REAPER_DABI_TAG_STRING,
    REAPER_DABI_TAG_ARRAY,
    REAPER_DABI_TAG_ITERATOR,
    REAPER_DABI_TAG_FUNCTION
} ReaperDabiTag;

typedef struct ReaperDabiObject ReaperDabiObject;
typedef struct ReaperDabiFileSlot ReaperDabiFileSlot;

typedef struct ReaperDabiValue {
    uint32_t tag;
    union {
        int64_t i64;
        uint64_t boolean;
        ReaperDabiObject *object;
    } payload;
} ReaperDabiValue;

typedef int32_t (*ReaperDabiWriteFn)(
    void *context, int64_t descriptor, const uint8_t *bytes,
    uint64_t length, uint64_t *written
);
typedef int32_t (*ReaperDabiOpenFn)(
    void *context, const uint8_t *path, uint64_t path_length,
    uint32_t flags, int64_t *descriptor
);
typedef int32_t (*ReaperDabiReadFn)(
    void *context, int64_t descriptor, uint8_t *bytes,
    uint64_t capacity, uint64_t *read_count
);
typedef int32_t (*ReaperDabiCloseFn)(void *context, int64_t descriptor);

typedef struct ReaperDabiHostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    ReaperDabiWriteFn write;
    ReaperDabiOpenFn open;
    ReaperDabiReadFn read;
    ReaperDabiCloseFn close;
} ReaperDabiHostV1;

typedef struct ReaperDabiRuntimeConfig {
    uint64_t max_live_objects;
    uint64_t max_allocated_bytes;
    uint64_t max_array_items;
    uint64_t max_frame_slots;
} ReaperDabiRuntimeConfig;

/* Address-stable while initialized: do not copy or move a live runtime. */
typedef struct ReaperDabiRuntime {
    ReaperDabiHostV1 host;
    uint64_t max_live_objects;
    uint64_t max_allocated_bytes;
    uint64_t max_array_items;
    uint64_t max_frame_slots;
    uint64_t live_objects;
    uint64_t live_frames;
    uint64_t allocated_bytes;
    ReaperDabiFileSlot *file_slots;
    uint64_t open_file_count;
    uint64_t next_file_token;
    uint32_t initialized;
} ReaperDabiRuntime;

typedef struct ReaperDabiFrame {
    ReaperDabiRuntime *runtime;
    ReaperDabiValue *values;
    uint64_t count;
    uint64_t capacity;
} ReaperDabiFrame;

typedef enum ReaperDabiCallId {
    REAPER_DABI_CALL_ARRAY_NEW = 1,
    REAPER_DABI_CALL_ARRAY_PUSH,
    REAPER_DABI_CALL_ARRAY_GET,
    REAPER_DABI_CALL_ARRAY_LENGTH,
    REAPER_DABI_CALL_ITER_BEGIN,
    REAPER_DABI_CALL_ITER_NEXT,
    REAPER_DABI_CALL_STRING_CONCAT,
    REAPER_DABI_CALL_STRING_LENGTH,
    REAPER_DABI_CALL_EMIT,
    REAPER_DABI_CALL_FILE_OPEN,
    REAPER_DABI_CALL_FILE_READ,
    REAPER_DABI_CALL_FILE_CLOSE,
    REAPER_DABI_CALL_FILE_WRITE
} ReaperDabiCallId;

typedef struct ReaperDabiCallDescriptor {
    uint32_t id;
    const char *name;
    uint64_t min_arity;
    uint64_t max_arity;
} ReaperDabiCallDescriptor;

ReaperDabiStatus reaper_dabi_runtime_init(
    ReaperDabiRuntime *runtime,
    const ReaperDabiHostV1 *host,
    const ReaperDabiRuntimeConfig *config
);
ReaperDabiStatus reaper_dabi_runtime_destroy(ReaperDabiRuntime *runtime);

ReaperDabiValue reaper_dabi_unit(void);
ReaperDabiValue reaper_dabi_i64(int64_t value);
ReaperDabiValue reaper_dabi_bool(int value);
/* Function references are inline tagged values; the high bit is reserved by
 * the DABI64 LIR module for built-in function identifiers. */
ReaperDabiValue reaper_dabi_function(uint64_t function_id);

/* destination must be an initialized unit; self-copy is a no-op. */
ReaperDabiStatus reaper_dabi_value_copy(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *source,
    ReaperDabiValue *destination
);
void reaper_dabi_value_drop(
    ReaperDabiRuntime *runtime,
    ReaperDabiValue *value
);

ReaperDabiStatus reaper_dabi_string_new(
    ReaperDabiRuntime *runtime,
    const uint8_t *bytes,
    uint64_t length,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_string_concat(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *left,
    const ReaperDabiValue *right,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_string_view(
    const ReaperDabiValue *value,
    const uint8_t **bytes,
    uint64_t *length
);

ReaperDabiStatus reaper_dabi_array_new(
    ReaperDabiRuntime *runtime,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_array_push(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    const ReaperDabiValue *value
);
ReaperDabiStatus reaper_dabi_array_get(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    uint64_t index,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_array_length(
    const ReaperDabiValue *array,
    uint64_t *length
);

ReaperDabiStatus reaper_dabi_iterator_begin(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_iterator_next(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *iterator,
    ReaperDabiValue *value,
    int *has_value
);
ReaperDabiStatus reaper_dabi_iterator_current(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *iterator,
    ReaperDabiValue *value
);

ReaperDabiStatus reaper_dabi_emit(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *value
);

/*
 * File handles are opaque runtime-owned values, never raw host descriptors.
 * Copies share one handle; the final drop attempts close. read returns an
 * owned string (empty at EOF), and explicit close affects all handle copies.
 */
ReaperDabiStatus reaper_dabi_file_open(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *path,
    uint32_t flags,
    ReaperDabiValue *handle
);
ReaperDabiStatus reaper_dabi_file_read(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle,
    uint64_t capacity,
    ReaperDabiValue *output
);
ReaperDabiStatus reaper_dabi_file_write(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle,
    const ReaperDabiValue *bytes,
    uint64_t *written
);
ReaperDabiStatus reaper_dabi_file_close(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle
);


ReaperDabiStatus reaper_dabi_dispatch(
    ReaperDabiRuntime *runtime,
    uint32_t call_id,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    ReaperDabiValue *result,
    ReaperDabiValue *auxiliary
);
const ReaperDabiCallDescriptor *reaper_dabi_call_table(uint64_t *count);
const char *reaper_dabi_status_name(ReaperDabiStatus status);

ReaperDabiStatus reaper_dabi_frame_init(
    ReaperDabiFrame *frame,
    ReaperDabiRuntime *runtime
);
ReaperDabiStatus reaper_dabi_frame_hold(
    ReaperDabiFrame *frame,
    const ReaperDabiValue *value,
    uint64_t *slot
);
ReaperDabiStatus reaper_dabi_frame_set(
    ReaperDabiFrame *frame,
    uint64_t slot,
    const ReaperDabiValue *value
);
void reaper_dabi_frame_destroy(ReaperDabiFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
