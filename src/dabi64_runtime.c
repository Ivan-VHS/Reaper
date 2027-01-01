#include "reaper/dabi64_runtime.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_DABI_OBJECT_MAGIC UINT32_C(0x52444249)
#define REAPER_DABI_DEFAULT_MAX_OBJECTS UINT64_C(65536)
#define REAPER_DABI_DEFAULT_MAX_BYTES (UINT64_C(16) * 1024U * 1024U)
#define REAPER_DABI_DEFAULT_MAX_ARRAY_ITEMS UINT64_C(100000)
#define REAPER_DABI_DEFAULT_MAX_FRAME_SLOTS UINT64_C(65536)
#define REAPER_DABI_DEFAULT_MAX_OPEN_FILES UINT64_C(128)
#define REAPER_DABI_EMIT_FD INT64_C(1)

typedef enum ReaperDabiObjectKind {
    REAPER_DABI_OBJECT_STRING = 1,
    REAPER_DABI_OBJECT_ARRAY,
    REAPER_DABI_OBJECT_ITERATOR,
    REAPER_DABI_OBJECT_FILE_HANDLE
} ReaperDabiObjectKind;

struct ReaperDabiFileSlot {
    int64_t descriptor;
    uint64_t token;
    uint32_t active;
};

struct ReaperDabiObject {
    struct ReaperDabiRuntime *owner;
    uint32_t magic;
    uint32_t kind;
    uint64_t references;
    uint64_t length;
    uint64_t capacity;
    union {
        uint8_t *bytes;
        ReaperDabiValue *items;
        struct {
            ReaperDabiObject *array;
            uint64_t index;
            ReaperDabiValue current;
            uint32_t has_current;
        } iterator;
        uint64_t file_token;
    } data;
};

static int runtime_valid(const ReaperDabiRuntime *runtime) {
    return runtime != NULL && runtime->initialized == 1U;
}

static ReaperDabiStatus object_status(
    const ReaperDabiValue *value,
    ReaperDabiObjectKind expected,
    ReaperDabiObject **object_out
) {
    ReaperDabiObject *object;
    if (value == NULL || object_out == NULL) return REAPER_DABI_INVALID_ARGUMENT;
    if (value->tag != (uint32_t)(expected == REAPER_DABI_OBJECT_STRING
            ? REAPER_DABI_TAG_STRING
            : expected == REAPER_DABI_OBJECT_ARRAY
                ? REAPER_DABI_TAG_ARRAY
                : expected == REAPER_DABI_OBJECT_ITERATOR
                    ? REAPER_DABI_TAG_ITERATOR : REAPER_DABI_TAG_FILE))
        return REAPER_DABI_TYPE_ERROR;
    object = value->payload.object;
    if (object == NULL || object->magic != REAPER_DABI_OBJECT_MAGIC ||
        object->kind != (uint32_t)expected || object->references == 0U ||
        object->owner == NULL || !runtime_valid(object->owner))
        return REAPER_DABI_INVALID_VALUE;
    *object_out = object;
    return REAPER_DABI_OK;
}

static ReaperDabiObject *object_new(
    ReaperDabiRuntime *runtime,
    ReaperDabiObjectKind kind
) {
    ReaperDabiObject *object;
    if (!runtime_valid(runtime) ||
        runtime->live_objects >= runtime->max_live_objects ||
        sizeof *object > runtime->max_allocated_bytes -
            (runtime->allocated_bytes > runtime->max_allocated_bytes
                ? runtime->max_allocated_bytes : runtime->allocated_bytes))
        return NULL;
    object = calloc(1U, sizeof *object);
    if (object == NULL) return NULL;
    object->owner = runtime;
    object->magic = REAPER_DABI_OBJECT_MAGIC;
    object->kind = (uint32_t)kind;
    object->references = 1U;
    runtime->live_objects++;
    runtime->allocated_bytes += sizeof *object;
    return object;
}

ReaperDabiValue reaper_dabi_unit(void) {
    ReaperDabiValue value;
    memset(&value, 0, sizeof value);
    value.tag = REAPER_DABI_TAG_UNIT;
    return value;
}

ReaperDabiValue reaper_dabi_i64(int64_t input) {
    ReaperDabiValue value = reaper_dabi_unit();
    value.tag = REAPER_DABI_TAG_I64;
    value.payload.i64 = input;
    return value;
}

ReaperDabiValue reaper_dabi_bool(int input) {
    ReaperDabiValue value = reaper_dabi_unit();
    value.tag = REAPER_DABI_TAG_BOOL;
    value.payload.boolean = input != 0 ? 1U : 0U;
    return value;
}

ReaperDabiValue reaper_dabi_function(uint64_t function_id) {
    ReaperDabiValue value = reaper_dabi_unit();
    value.tag = REAPER_DABI_TAG_FUNCTION;
    value.payload.boolean = function_id;
    return value;
}

static int object_tag_matches(
    uint32_t tag,
    const ReaperDabiObject *object
) {
    if (object == NULL || object->magic != REAPER_DABI_OBJECT_MAGIC ||
        object->references == 0U || object->owner == NULL ||
        !runtime_valid(object->owner))
        return 0;
    return (tag == REAPER_DABI_TAG_STRING &&
            object->kind == REAPER_DABI_OBJECT_STRING) ||
        (tag == REAPER_DABI_TAG_ARRAY &&
            object->kind == REAPER_DABI_OBJECT_ARRAY) ||
        (tag == REAPER_DABI_TAG_ITERATOR &&
            object->kind == REAPER_DABI_OBJECT_ITERATOR) ||
        (tag == REAPER_DABI_TAG_FILE &&
            object->kind == REAPER_DABI_OBJECT_FILE_HANDLE);
}

static int value_is_valid_scalar(const ReaperDabiValue *value) {
    if (value == NULL) return 0;
    switch (value->tag) {
    case REAPER_DABI_TAG_UNIT:
    case REAPER_DABI_TAG_I64:
        return 1;
    case REAPER_DABI_TAG_BOOL:
        return value->payload.boolean <= 1U;
    case REAPER_DABI_TAG_FUNCTION:
        return 1;
    case REAPER_DABI_TAG_STRING:
    case REAPER_DABI_TAG_ARRAY:
    case REAPER_DABI_TAG_ITERATOR:
    case REAPER_DABI_TAG_FILE:
        return object_tag_matches(value->tag, value->payload.object);
    default:
        return 0;
    }
}

static void object_release(ReaperDabiRuntime *runtime, ReaperDabiObject *object);

ReaperDabiStatus reaper_dabi_value_copy(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *source,
    ReaperDabiValue *destination
) {
    ReaperDabiValue copy;
    if (!runtime_valid(runtime) || source == NULL || destination == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    if (source == destination) return REAPER_DABI_OK;
    if (destination->tag != REAPER_DABI_TAG_UNIT ||
        destination->payload.object != NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    if (!value_is_valid_scalar(source)) return REAPER_DABI_INVALID_VALUE;
    copy = *source;
    if (copy.tag == REAPER_DABI_TAG_STRING ||
        copy.tag == REAPER_DABI_TAG_ARRAY ||
        copy.tag == REAPER_DABI_TAG_ITERATOR ||
        copy.tag == REAPER_DABI_TAG_FILE) {
        ReaperDabiObject *object = copy.payload.object;
        if (object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
        if (object->references == UINT64_MAX) return REAPER_DABI_RANGE_ERROR;
        object->references++;
    }
    *destination = copy;
    return REAPER_DABI_OK;
}

void reaper_dabi_value_drop(
    ReaperDabiRuntime *runtime,
    ReaperDabiValue *value
) {
    ReaperDabiValue old;
    if (value == NULL) return;
    old = *value;
    if (old.tag == REAPER_DABI_TAG_STRING ||
        old.tag == REAPER_DABI_TAG_ARRAY ||
        old.tag == REAPER_DABI_TAG_ITERATOR ||
        old.tag == REAPER_DABI_TAG_FILE) {
        if (!runtime_valid(runtime) ||
            !object_tag_matches(old.tag, old.payload.object) ||
            old.payload.object->owner != runtime)
            return;
        *value = reaper_dabi_unit();
        object_release(runtime, old.payload.object);
        return;
    }
    *value = reaper_dabi_unit();
}

static void object_release(ReaperDabiRuntime *runtime, ReaperDabiObject *object) {
    if (!runtime_valid(runtime) || object == NULL ||
        object->magic != REAPER_DABI_OBJECT_MAGIC ||
        object->owner != runtime || object->references == 0U)
        return;
    object->references--;
    if (object->references != 0U) return;

    object->magic = 0U;
    if (object->kind == REAPER_DABI_OBJECT_STRING) {
        if (object->data.bytes != NULL) {
            uint64_t bytes = object->length + 1U;
            runtime->allocated_bytes =
                bytes <= runtime->allocated_bytes
                    ? runtime->allocated_bytes - bytes : 0U;
            free(object->data.bytes);
        }
    } else if (object->kind == REAPER_DABI_OBJECT_ARRAY) {
        for (uint64_t i = 0U; i < object->length; ++i)
            reaper_dabi_value_drop(runtime, &object->data.items[i]);
        if (object->data.items != NULL) {
            uint64_t bytes = object->capacity * sizeof *object->data.items;
            runtime->allocated_bytes =
                bytes <= runtime->allocated_bytes
                    ? runtime->allocated_bytes - bytes : 0U;
            free(object->data.items);
        }
    } else if (object->kind == REAPER_DABI_OBJECT_ITERATOR) {
        ReaperDabiValue source = reaper_dabi_unit();
        if (object->data.iterator.has_current != 0U)
            reaper_dabi_value_drop(runtime, &object->data.iterator.current);
        source.tag = REAPER_DABI_TAG_ARRAY;
        source.payload.object = object->data.iterator.array;
        reaper_dabi_value_drop(runtime, &source);
    } else if (object->kind == REAPER_DABI_OBJECT_FILE_HANDLE) {
        ReaperDabiFileSlot *slot = file_slot_find(runtime, object->data.file_token);
        if (slot != NULL) (void)file_slot_close(runtime, slot);
    }
    runtime->allocated_bytes =
        sizeof *object <= runtime->allocated_bytes
            ? runtime->allocated_bytes - sizeof *object : 0U;
    runtime->live_objects = runtime->live_objects != 0U
        ? runtime->live_objects - 1U : 0U;
    free(object);
}

ReaperDabiStatus reaper_dabi_runtime_init(
    ReaperDabiRuntime *runtime,
    const ReaperDabiHostV1 *host,
    const ReaperDabiRuntimeConfig *config
) {
    ReaperDabiHostV1 host_copy;
    ReaperDabiRuntimeConfig config_copy = {0U, 0U, 0U, 0U};
    if (runtime == NULL || host == NULL) return REAPER_DABI_INVALID_ARGUMENT;
    if (host->abi_version != REAPER_DABI64_VERSION ||
        host->struct_size < sizeof *host)
        return REAPER_DABI_ABI_MISMATCH;
    host_copy = *host;
    if (config != NULL) config_copy = *config;
    memset(runtime, 0, sizeof *runtime);

    runtime->host = host_copy;
    runtime->max_live_objects = config_copy.max_live_objects != 0U
        ? config_copy.max_live_objects : REAPER_DABI_DEFAULT_MAX_OBJECTS;
    runtime->max_allocated_bytes = config_copy.max_allocated_bytes != 0U
        ? config_copy.max_allocated_bytes : REAPER_DABI_DEFAULT_MAX_BYTES;
    runtime->max_array_items = config_copy.max_array_items != 0U
        ? config_copy.max_array_items : REAPER_DABI_DEFAULT_MAX_ARRAY_ITEMS;
    runtime->max_frame_slots = config_copy.max_frame_slots != 0U
        ? config_copy.max_frame_slots : REAPER_DABI_DEFAULT_MAX_FRAME_SLOTS;
    runtime->next_file_token = 1U;
    if (runtime->max_live_objects == 0U ||
        runtime->max_allocated_bytes < sizeof(ReaperDabiObject) ||
        runtime->max_array_items == 0U ||
        runtime->max_frame_slots == 0U)
        return REAPER_DABI_RANGE_ERROR;
    runtime->allocated_bytes = 0U;
    /* File descriptor state is allocated lazily by the first file.open. */
    runtime->initialized = 1U;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_runtime_destroy(ReaperDabiRuntime *runtime) {
    int close_failed = 0;
    if (!runtime_valid(runtime)) return REAPER_DABI_INVALID_ARGUMENT;
    if (runtime->live_objects != 0U || runtime->live_frames != 0U)
        return REAPER_DABI_RUNTIME_BUSY;

    if (runtime->file_slots != NULL) {
        for (uint64_t i = 0U; i < REAPER_DABI_DEFAULT_MAX_OPEN_FILES; ++i) {
            ReaperDabiFileSlot *slot = &runtime->file_slots[i];
            if (slot->active == 0U) continue;
            if (runtime->host.close == NULL ||
                runtime->host.close(runtime->host.context, slot->descriptor) != 0) {
                close_failed = 1;
                continue;
            }
            memset(slot, 0, sizeof *slot);
            if (runtime->open_file_count != 0U) runtime->open_file_count--;
        }
    }
    if (close_failed != 0) return REAPER_DABI_IO_ERROR;
    free(runtime->file_slots);
    memset(runtime, 0, sizeof *runtime);
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_string_new(
    ReaperDabiRuntime *runtime,
    const uint8_t *bytes,
    uint64_t length,
    ReaperDabiValue *output
) {
    ReaperDabiObject *object;
    uint8_t *copy;
    uint64_t allocation_size;
    if (!runtime_valid(runtime) || output == NULL ||
        (length != 0U && bytes == NULL))
        return REAPER_DABI_INVALID_ARGUMENT;
    *output = reaper_dabi_unit();
    if (length >= SIZE_MAX) return REAPER_DABI_RANGE_ERROR;
    allocation_size = length + 1U;
    {
        const uint64_t remaining = runtime->allocated_bytes >
            runtime->max_allocated_bytes ? 0U :
            runtime->max_allocated_bytes - runtime->allocated_bytes;
        if (sizeof(ReaperDabiObject) > remaining ||
            allocation_size > remaining - sizeof(ReaperDabiObject))
            return REAPER_DABI_OUT_OF_MEMORY;
    }
    object = object_new(runtime, REAPER_DABI_OBJECT_STRING);
    if (object == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    copy = malloc((size_t)allocation_size);
    if (copy == NULL) {
        object_release(runtime, object);
        return REAPER_DABI_OUT_OF_MEMORY;
    }
    if (length != 0U) memcpy(copy, bytes, (size_t)length);
    copy[(size_t)length] = 0U;
    object->length = length;
    object->data.bytes = copy;
    runtime->allocated_bytes += allocation_size;
    output->tag = REAPER_DABI_TAG_STRING;
    output->payload.object = object;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_string_view(
    const ReaperDabiValue *value,
    const uint8_t **bytes,
    uint64_t *length
) {
    ReaperDabiObject *object;
    ReaperDabiStatus status;
    if (bytes == NULL || length == NULL) return REAPER_DABI_INVALID_ARGUMENT;
    status = object_status(value, REAPER_DABI_OBJECT_STRING, &object);
    if (status != REAPER_DABI_OK) return status;
    *bytes = object->data.bytes;
    *length = object->length;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_file_open(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *path,
    uint32_t flags,
    ReaperDabiValue *handle
) {
    const uint8_t *path_bytes = NULL;
    uint64_t path_length = 0U;
    ReaperDabiFileSlot *free_slot = NULL;
    ReaperDabiObject *handle_object;
    int64_t descriptor = -1;
    uint64_t token;
    ReaperDabiStatus status;

    if (!runtime_valid(runtime) || path == NULL || handle == NULL ||
        (const void *)path == (const void *)handle)
        return REAPER_DABI_INVALID_ARGUMENT;
    if (handle->tag != REAPER_DABI_TAG_UNIT ||
        handle->payload.object != NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    if (runtime->host.open == NULL || runtime->host.close == NULL)
        return REAPER_DABI_UNSUPPORTED;

    status = reaper_dabi_string_view(path, &path_bytes, &path_length);
    if (status != REAPER_DABI_OK) return status;
    if (path->payload.object->owner != runtime ||
        path_length == 0U || path_length >= SIZE_MAX ||
        memchr(path_bytes, 0, (size_t)path_length) != NULL)
        return REAPER_DABI_INVALID_VALUE;

    if (runtime->file_slots == NULL) {
        uint64_t file_table_bytes;
        const uint64_t remaining = runtime->allocated_bytes >
            runtime->max_allocated_bytes ? 0U :
            runtime->max_allocated_bytes - runtime->allocated_bytes;
        if (REAPER_DABI_DEFAULT_MAX_OPEN_FILES >
            SIZE_MAX / sizeof *runtime->file_slots)
            return REAPER_DABI_RANGE_ERROR;
        file_table_bytes = REAPER_DABI_DEFAULT_MAX_OPEN_FILES *
            (uint64_t)sizeof *runtime->file_slots;
        if (file_table_bytes > remaining)
            return REAPER_DABI_OUT_OF_MEMORY;
        runtime->file_slots = (ReaperDabiFileSlot *)calloc(
            (size_t)REAPER_DABI_DEFAULT_MAX_OPEN_FILES,
            sizeof *runtime->file_slots);
        if (runtime->file_slots == NULL)
            return REAPER_DABI_OUT_OF_MEMORY;
        runtime->allocated_bytes += file_table_bytes;
    }

    for (uint64_t i = 0U; i < REAPER_DABI_DEFAULT_MAX_OPEN_FILES; ++i) {
        if (runtime->file_slots[i].active == 0U) {
            free_slot = &runtime->file_slots[i];
            break;
        }
    }
    if (free_slot == NULL) return REAPER_DABI_RANGE_ERROR;
    if (runtime->next_file_token == 0U ||
        runtime->next_file_token > (uint64_t)INT64_MAX)
        return REAPER_DABI_RANGE_ERROR;

    handle_object = object_new(runtime, REAPER_DABI_OBJECT_FILE_HANDLE);
    if (handle_object == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    if (runtime->host.open(runtime->host.context, path_bytes,
            path_length, flags, &descriptor) != 0 || descriptor < 0) {
        object_release(runtime, handle_object);
        return REAPER_DABI_IO_ERROR;
    }

    token = runtime->next_file_token++;
    free_slot->descriptor = descriptor;
    free_slot->token = token;
    free_slot->active = 1U;
    runtime->open_file_count++;
    handle_object->data.file_token = token;
    handle->tag = REAPER_DABI_TAG_FILE;
    handle->payload.object = handle_object;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_file_read(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle,
    uint64_t capacity,
    ReaperDabiValue *output
) {
    ReaperDabiObject *handle_object;
    ReaperDabiFileSlot *slot;
    uint8_t *buffer = NULL;
    uint64_t bytes_read = 0U;
    ReaperDabiStatus status;

    if (!runtime_valid(runtime) || handle == NULL || output == NULL ||
        (const void *)handle == (const void *)output)
        return REAPER_DABI_INVALID_ARGUMENT;
    if (output->tag != REAPER_DABI_TAG_UNIT ||
        output->payload.object != NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    status = object_status(handle, REAPER_DABI_OBJECT_FILE_HANDLE, &handle_object);
    if (status != REAPER_DABI_OK) return status;
    if (handle_object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    slot = file_slot_find(runtime, handle_object->data.file_token);
    if (slot == NULL) return REAPER_DABI_INVALID_VALUE;
    if (capacity == 0U ||
        capacity > REAPER_DABI_RUNTIME_MAX_FILE_READ_BYTES)
        return REAPER_DABI_RANGE_ERROR;
    if (runtime->host.read == NULL) return REAPER_DABI_UNSUPPORTED;

    buffer = (uint8_t *)malloc((size_t)capacity);
    if (buffer == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    if (runtime->host.read(runtime->host.context, slot->descriptor,
            buffer, capacity, &bytes_read) != 0 || bytes_read > capacity) {
        free(buffer);
        return REAPER_DABI_IO_ERROR;
    }
    status = reaper_dabi_string_new(runtime, buffer, bytes_read, output);
    free(buffer);
    return status;
}

ReaperDabiStatus reaper_dabi_file_write(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle,
    const ReaperDabiValue *bytes,
    uint64_t *written
) {
    ReaperDabiObject *handle_object;
    ReaperDabiObject *bytes_object;
    ReaperDabiFileSlot *slot;
    const uint8_t *view = NULL;
    uint64_t length = 0U;
    ReaperDabiStatus status;

    if (!runtime_valid(runtime) || handle == NULL || bytes == NULL ||
        written == NULL || handle == bytes)
        return REAPER_DABI_INVALID_ARGUMENT;
    *written = 0U;
    status = object_status(handle, REAPER_DABI_OBJECT_FILE_HANDLE,
        &handle_object);
    if (status != REAPER_DABI_OK) return status;
    if (handle_object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    slot = file_slot_find(runtime, handle_object->data.file_token);
    if (slot == NULL) return REAPER_DABI_INVALID_VALUE;

    status = object_status(bytes, REAPER_DABI_OBJECT_STRING, &bytes_object);
    if (status != REAPER_DABI_OK) return status;
    if (bytes_object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    status = reaper_dabi_string_view(bytes, &view, &length);
    if (status != REAPER_DABI_OK) return status;
    if (length > INT64_MAX) return REAPER_DABI_RANGE_ERROR;

    status = write_all_to_descriptor(runtime, slot->descriptor, view, length);
    if (status != REAPER_DABI_OK) return status;
    *written = length;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_file_close(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *handle
) {
    ReaperDabiObject *handle_object;
    ReaperDabiFileSlot *slot;
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || handle == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    status = object_status(handle, REAPER_DABI_OBJECT_FILE_HANDLE, &handle_object);
    if (status != REAPER_DABI_OK) return status;
    if (handle_object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    slot = file_slot_find(runtime, handle_object->data.file_token);
    if (slot == NULL) return REAPER_DABI_INVALID_VALUE;
    if (!file_slot_close(runtime, slot)) return REAPER_DABI_IO_ERROR;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_string_concat(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *left,
    const ReaperDabiValue *right,
    ReaperDabiValue *output
) {
    const uint8_t *left_bytes;
    const uint8_t *right_bytes;
    uint64_t left_length;
    uint64_t right_length;
    ReaperDabiObject *object;
    uint8_t *joined;
    uint64_t total_length;
    uint64_t allocation_size;
    if (!runtime_valid(runtime) || output == NULL ||
        output == left || output == right)
        return REAPER_DABI_INVALID_ARGUMENT;
    *output = reaper_dabi_unit();
    {
        ReaperDabiStatus status = reaper_dabi_string_view(
            left, &left_bytes, &left_length);
        if (status != REAPER_DABI_OK) return status;
        status = reaper_dabi_string_view(right, &right_bytes, &right_length);
        if (status != REAPER_DABI_OK) return status;
    }
    if (right_length > UINT64_MAX - left_length)
        return REAPER_DABI_RANGE_ERROR;
    total_length = left_length + right_length;
    if (total_length >= SIZE_MAX)
        return REAPER_DABI_RANGE_ERROR;
    allocation_size = total_length + 1U;
    {
        const uint64_t remaining = runtime->allocated_bytes >
            runtime->max_allocated_bytes ? 0U :
            runtime->max_allocated_bytes - runtime->allocated_bytes;
        if (sizeof(ReaperDabiObject) > remaining ||
            allocation_size > remaining - sizeof(ReaperDabiObject))
            return REAPER_DABI_OUT_OF_MEMORY;
    }
    object = object_new(runtime, REAPER_DABI_OBJECT_STRING);
    if (object == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    joined = malloc((size_t)allocation_size);
    if (joined == NULL) {
        object_release(runtime, object);
        return REAPER_DABI_OUT_OF_MEMORY;
    }
    if (left_length != 0U)
        memcpy(joined, left_bytes, (size_t)left_length);
    if (right_length != 0U)
        memcpy(joined + (size_t)left_length, right_bytes,
            (size_t)right_length);
    joined[(size_t)total_length] = 0U;
    object->data.bytes = joined;
    object->length = total_length;
    runtime->allocated_bytes += allocation_size;
    output->tag = REAPER_DABI_TAG_STRING;
    output->payload.object = object;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_array_new(
    ReaperDabiRuntime *runtime,
    ReaperDabiValue *output
) {
    ReaperDabiObject *object;
    if (!runtime_valid(runtime) || output == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    *output = reaper_dabi_unit();
    object = object_new(runtime, REAPER_DABI_OBJECT_ARRAY);
    if (object == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    output->tag = REAPER_DABI_TAG_ARRAY;
    output->payload.object = object;
    return REAPER_DABI_OK;
}

/* The object graph is kept acyclic so reference counting is sufficient. */
static int object_reaches(
    const ReaperDabiObject *object,
    const ReaperDabiObject *target,
    uint32_t depth
) {
    if (object == NULL) return 0;
    if (object == target) return 1;
    if (depth >= REAPER_DABI64_RUNTIME_MAX_DEPTH) return 1;
    if (object->kind == REAPER_DABI_OBJECT_ITERATOR)
        return object_reaches(object->data.iterator.array, target, depth + 1U);
    if (object->kind == REAPER_DABI_OBJECT_ARRAY) {
        for (uint64_t i = 0U; i < object->length; ++i) {
            const ReaperDabiValue *item = &object->data.items[i];
            if ((item->tag == REAPER_DABI_TAG_ARRAY ||
                 item->tag == REAPER_DABI_TAG_ITERATOR) &&
                object_reaches(item->payload.object, target, depth + 1U))
                return 1;
        }
    }
    return 0;
}

ReaperDabiStatus reaper_dabi_array_push(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    const ReaperDabiValue *value
) {
    ReaperDabiObject *object;
    ReaperDabiValue copy = reaper_dabi_unit();
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || array == NULL || value == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    status = object_status(array, REAPER_DABI_OBJECT_ARRAY, &object);
    if (status != REAPER_DABI_OK) return status;
    if (object->owner != runtime || !value_is_valid_scalar(value))
        return REAPER_DABI_INVALID_VALUE;
    if ((value->tag == REAPER_DABI_TAG_ARRAY ||
         value->tag == REAPER_DABI_TAG_ITERATOR) &&
        object_reaches(value->payload.object, object, 0U))
        return REAPER_DABI_INVALID_VALUE;
    if (object->length >= runtime->max_array_items)
        return REAPER_DABI_RANGE_ERROR;
    status = reaper_dabi_value_copy(runtime, value, &copy);
    if (status != REAPER_DABI_OK) return status;

    if (object->length == object->capacity) {
        uint64_t next_capacity = object->capacity == 0U
            ? 8U : object->capacity * 2U;
        uint64_t old_bytes = object->capacity * sizeof *object->data.items;
        uint64_t new_bytes;
        ReaperDabiValue *next_items;
        if (next_capacity < object->capacity ||
            next_capacity > runtime->max_array_items)
            next_capacity = runtime->max_array_items;
        if (next_capacity <= object->capacity ||
            next_capacity > SIZE_MAX / sizeof *object->data.items) {
            reaper_dabi_value_drop(runtime, &copy);
            return REAPER_DABI_RANGE_ERROR;
        }
        new_bytes = next_capacity * sizeof *object->data.items;
        if (new_bytes - old_bytes >
            runtime->max_allocated_bytes -
                (runtime->allocated_bytes > runtime->max_allocated_bytes
                    ? runtime->max_allocated_bytes : runtime->allocated_bytes)) {
            reaper_dabi_value_drop(runtime, &copy);
            return REAPER_DABI_OUT_OF_MEMORY;
        }
        next_items = realloc(object->data.items, (size_t)new_bytes);
        if (next_items == NULL) {
            reaper_dabi_value_drop(runtime, &copy);
            return REAPER_DABI_OUT_OF_MEMORY;
        }
        object->data.items = next_items;
        object->capacity = next_capacity;
        runtime->allocated_bytes += new_bytes - old_bytes;
    }
    object->data.items[object->length++] = copy;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_array_get(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    uint64_t index,
    ReaperDabiValue *output
) {
    ReaperDabiObject *object;
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || output == NULL || output == array)
        return REAPER_DABI_INVALID_ARGUMENT;
    *output = reaper_dabi_unit();
    status = object_status(array, REAPER_DABI_OBJECT_ARRAY, &object);
    if (status != REAPER_DABI_OK) return status;
    if (object->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    if (index >= object->length) return REAPER_DABI_RANGE_ERROR;
    return reaper_dabi_value_copy(runtime, &object->data.items[index], output);
}

ReaperDabiStatus reaper_dabi_array_length(
    const ReaperDabiValue *array,
    uint64_t *length
) {
    ReaperDabiObject *object;
    ReaperDabiStatus status;
    if (length == NULL) return REAPER_DABI_INVALID_ARGUMENT;
    status = object_status(array, REAPER_DABI_OBJECT_ARRAY, &object);
    if (status != REAPER_DABI_OK) return status;
    *length = object->length;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_iterator_begin(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *array,
    ReaperDabiValue *output
) {
    ReaperDabiObject *source;
    ReaperDabiObject *iterator;
    ReaperDabiStatus status;
    ReaperDabiValue retained = reaper_dabi_unit();
    if (!runtime_valid(runtime) || output == NULL || output == array)
        return REAPER_DABI_INVALID_ARGUMENT;
    *output = reaper_dabi_unit();
    status = object_status(array, REAPER_DABI_OBJECT_ARRAY, &source);
    if (status != REAPER_DABI_OK) return status;
    if (source->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    iterator = object_new(runtime, REAPER_DABI_OBJECT_ITERATOR);
    if (iterator == NULL) return REAPER_DABI_OUT_OF_MEMORY;
    status = reaper_dabi_value_copy(runtime, array, &retained);
    if (status != REAPER_DABI_OK) {
        object_release(runtime, iterator);
        return status;
    }
    iterator->data.iterator.array = retained.payload.object;
    iterator->data.iterator.index = 0U;
    output->tag = REAPER_DABI_TAG_ITERATOR;
    output->payload.object = iterator;
    (void)source;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_iterator_next(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *iterator_value,
    ReaperDabiValue *value,
    int *has_value
) {
    ReaperDabiObject *iterator;
    ReaperDabiObject *array;
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || value == NULL || has_value == NULL ||
        value == iterator_value)
        return REAPER_DABI_INVALID_ARGUMENT;
    *value = reaper_dabi_unit();
    *has_value = 0;
    status = object_status(iterator_value, REAPER_DABI_OBJECT_ITERATOR, &iterator);
    if (status != REAPER_DABI_OK) return status;
    if (iterator->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    array = iterator->data.iterator.array;
    if (array == NULL || array->magic != REAPER_DABI_OBJECT_MAGIC ||
        array->owner != runtime || array->kind != REAPER_DABI_OBJECT_ARRAY)
        return REAPER_DABI_INVALID_VALUE;
    if (iterator->data.iterator.has_current != 0U) {
        reaper_dabi_value_drop(runtime, &iterator->data.iterator.current);
        iterator->data.iterator.has_current = 0U;
    }
    if (iterator->data.iterator.index >= array->length)
        return REAPER_DABI_OK;
    status = reaper_dabi_value_copy(runtime,
        &array->data.items[iterator->data.iterator.index],
        &iterator->data.iterator.current);
    if (status != REAPER_DABI_OK) return status;
    iterator->data.iterator.has_current = 1U;
    status = reaper_dabi_value_copy(runtime,
        &iterator->data.iterator.current, value);
    if (status != REAPER_DABI_OK) {
        reaper_dabi_value_drop(runtime, &iterator->data.iterator.current);
        iterator->data.iterator.has_current = 0U;
        return status;
    }
    iterator->data.iterator.index++;
    *has_value = 1;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_iterator_current(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *iterator_value,
    ReaperDabiValue *value
) {
    ReaperDabiObject *iterator;
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || value == NULL || value == iterator_value)
        return REAPER_DABI_INVALID_ARGUMENT;
    *value = reaper_dabi_unit();
    status = object_status(iterator_value, REAPER_DABI_OBJECT_ITERATOR,
                           &iterator);
    if (status != REAPER_DABI_OK) return status;
    if (iterator->owner != runtime) return REAPER_DABI_INVALID_VALUE;
    if (iterator->data.iterator.has_current == 0U)
        return REAPER_DABI_RANGE_ERROR;
    return reaper_dabi_value_copy(runtime,
        &iterator->data.iterator.current, value);
}

static ReaperDabiStatus write_all(
    ReaperDabiRuntime *runtime,
    int64_t descriptor,
    const uint8_t *bytes,
    uint64_t length
) {
    uint64_t offset = 0U;
    if (runtime->host.write == NULL) return REAPER_DABI_IO_ERROR;
    while (offset < length) {
        uint64_t written = 0U;
        const uint64_t remaining = length - offset;
        if (runtime->host.write(runtime->host.context, descriptor,
                bytes + (size_t)offset, remaining, &written) != 0 ||
            written == 0U || written > remaining)
            return REAPER_DABI_IO_ERROR;
        offset += written;
    }
    return REAPER_DABI_OK;
}

static ReaperDabiStatus write_all(
    ReaperDabiRuntime *runtime,
    const uint8_t *bytes,
    uint64_t length
) {
    return write_all_to_descriptor(runtime, REAPER_DABI_EMIT_FD,
        bytes, length);
}

ReaperDabiStatus reaper_dabi_emit(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *value
) {
    const uint8_t *bytes = NULL;
    uint64_t length = 0U;
    char number[64];
    int formatted = 0;
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || !value_is_valid_scalar(value))
        return REAPER_DABI_INVALID_ARGUMENT;
    if ((value->tag == REAPER_DABI_TAG_STRING ||
         value->tag == REAPER_DABI_TAG_ARRAY ||
         value->tag == REAPER_DABI_TAG_ITERATOR ||
         value->tag == REAPER_DABI_TAG_FILE) &&
        value->payload.object->owner != runtime)
        return REAPER_DABI_INVALID_VALUE;

    switch (value->tag) {
    case REAPER_DABI_TAG_UNIT:
        break;
    case REAPER_DABI_TAG_I64:
        formatted = snprintf(number, sizeof number, "%" PRId64, value->payload.i64);
        if (formatted < 0 || (size_t)formatted >= sizeof number)
            return REAPER_DABI_IO_ERROR;
        bytes = (const uint8_t *)number;
        length = (uint64_t)formatted;
        break;
    case REAPER_DABI_TAG_BOOL:
        bytes = value->payload.boolean != 0U
            ? (const uint8_t *)"true" : (const uint8_t *)"false";
        length = value->payload.boolean != 0U ? 4U : 5U;
        break;
    case REAPER_DABI_TAG_STRING:
        status = reaper_dabi_string_view(value, &bytes, &length);
        if (status != REAPER_DABI_OK) return status;
        break;
    default:
        return REAPER_DABI_UNSUPPORTED;
    }

    status = write_all(runtime, bytes, length);
    if (status != REAPER_DABI_OK) return status;
    return write_all(runtime, (const uint8_t *)"\n", 1U);
}

static const ReaperDabiCallDescriptor call_descriptors[] = {
    {REAPER_DABI_CALL_ARRAY_NEW, "array.new", 0U, 0U},
    {REAPER_DABI_CALL_ARRAY_PUSH, "array.push", 2U, 2U},
    {REAPER_DABI_CALL_ARRAY_GET, "array.get", 2U, 2U},
    {REAPER_DABI_CALL_ARRAY_LENGTH, "array.length", 1U, 1U},
    {REAPER_DABI_CALL_ITER_BEGIN, "iterator.begin", 1U, 1U},
    {REAPER_DABI_CALL_ITER_NEXT, "iterator.next", 1U, 1U},
    {REAPER_DABI_CALL_STRING_CONCAT, "string.concat", 2U, 2U},
    {REAPER_DABI_CALL_STRING_LENGTH, "string.length", 1U, 1U},
    {REAPER_DABI_CALL_EMIT, "emit", 1U, 1U},
    {REAPER_DABI_CALL_FILE_OPEN, "file.open", 2U, 2U},
    {REAPER_DABI_CALL_FILE_READ, "file.read", 2U, 2U},
    {REAPER_DABI_CALL_FILE_CLOSE, "file.close", 1U, 1U},
    {REAPER_DABI_CALL_FILE_WRITE, "file.write", 2U, 2U}
};

const ReaperDabiCallDescriptor *reaper_dabi_call_table(uint64_t *count) {
    if (count != NULL)
        *count = (uint64_t)(sizeof call_descriptors / sizeof call_descriptors[0]);
    return call_descriptors;
}

ReaperDabiStatus reaper_dabi_dispatch(
    ReaperDabiRuntime *runtime,
    uint32_t call_id,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    ReaperDabiValue *result,
    ReaperDabiValue *auxiliary
) {
    const ReaperDabiCallDescriptor *descriptor = NULL;
    uint64_t count = 0U;
    const ReaperDabiCallDescriptor *table = reaper_dabi_call_table(&count);
    ReaperDabiStatus status;
    if (!runtime_valid(runtime) || result == NULL || auxiliary == NULL ||
        result == auxiliary || (argument_count != 0U && arguments == NULL))
        return REAPER_DABI_INVALID_ARGUMENT;
    for (uint64_t i = 0U; i < argument_count; ++i) {
        if (&arguments[i] == result || &arguments[i] == auxiliary)
            return REAPER_DABI_INVALID_ARGUMENT;
    }
    *result = reaper_dabi_unit();
    *auxiliary = reaper_dabi_unit();
    for (uint64_t i = 0U; i < count; ++i) {
        if (table[i].id == call_id) {
            descriptor = &table[i];
            break;
        }
    }
    if (descriptor == NULL) return REAPER_DABI_UNSUPPORTED;
    if (argument_count < descriptor->min_arity ||
        argument_count > descriptor->max_arity)
        return REAPER_DABI_ARITY_ERROR;

    switch (call_id) {
    case REAPER_DABI_CALL_ARRAY_NEW:
        return reaper_dabi_array_new(runtime, result);
    case REAPER_DABI_CALL_ARRAY_PUSH:
        return reaper_dabi_array_push(runtime,
            &arguments[0], &arguments[1]);
    case REAPER_DABI_CALL_ARRAY_GET: {
        int64_t index;
        if (arguments[1].tag != REAPER_DABI_TAG_I64)
            return REAPER_DABI_TYPE_ERROR;
        index = arguments[1].payload.i64;
        if (index < 0) return REAPER_DABI_RANGE_ERROR;
        return reaper_dabi_array_get(runtime, &arguments[0],
            (uint64_t)index, result);
    }
    case REAPER_DABI_CALL_ARRAY_LENGTH: {
        uint64_t length;
        status = reaper_dabi_array_length(&arguments[0], &length);
        if (status != REAPER_DABI_OK) return status;
        if (length > INT64_MAX) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64((int64_t)length);
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_CALL_ITER_BEGIN:
        return reaper_dabi_iterator_begin(runtime, &arguments[0], result);
    case REAPER_DABI_CALL_ITER_NEXT: {
        int has_value = 0;
        status = reaper_dabi_iterator_next(runtime,
            &arguments[0], auxiliary, &has_value);
        if (status != REAPER_DABI_OK) return status;
        *result = reaper_dabi_bool(has_value);
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_CALL_STRING_CONCAT:
        return reaper_dabi_string_concat(runtime,
            &arguments[0], &arguments[1], result);
    case REAPER_DABI_CALL_STRING_LENGTH: {
        const uint8_t *bytes;
        uint64_t length;
        status = reaper_dabi_string_view(&arguments[0], &bytes, &length);
        if (status != REAPER_DABI_OK) return status;
        (void)bytes;
        if (length > INT64_MAX) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64((int64_t)length);
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_CALL_EMIT:
        return reaper_dabi_emit(runtime, &arguments[0]);
    case REAPER_DABI_CALL_FILE_OPEN: {
        if (arguments[1].tag != REAPER_DABI_TAG_I64 ||
            arguments[1].payload.i64 < 0 ||
            (uint64_t)arguments[1].payload.i64 > UINT32_MAX)
            return REAPER_DABI_TYPE_ERROR;
        return reaper_dabi_file_open(runtime, &arguments[0],
            (uint32_t)arguments[1].payload.i64, result);
    }
    case REAPER_DABI_CALL_FILE_READ: {
        if (arguments[1].tag != REAPER_DABI_TAG_I64 ||
            arguments[1].payload.i64 < 0)
            return REAPER_DABI_TYPE_ERROR;
        return reaper_dabi_file_read(runtime, &arguments[0],
            (uint64_t)arguments[1].payload.i64, result);
    }
    case REAPER_DABI_CALL_FILE_CLOSE:
        return reaper_dabi_file_close(runtime, &arguments[0]);
    case REAPER_DABI_CALL_FILE_WRITE: {
        uint64_t written = 0U;
        status = reaper_dabi_file_write(runtime, &arguments[0],
            &arguments[1], &written);
        if (status != REAPER_DABI_OK) return status;
        *result = reaper_dabi_i64((int64_t)written);
        return REAPER_DABI_OK;
    }
    default:
        return REAPER_DABI_UNSUPPORTED;
    }
}

const char *reaper_dabi_status_name(ReaperDabiStatus status) {
    switch (status) {
    case REAPER_DABI_OK: return "ok";
    case REAPER_DABI_INVALID_ARGUMENT: return "invalid argument";
    case REAPER_DABI_ABI_MISMATCH: return "ABI mismatch";
    case REAPER_DABI_INVALID_VALUE: return "invalid value";
    case REAPER_DABI_ARITY_ERROR: return "arity error";
    case REAPER_DABI_TYPE_ERROR: return "type error";
    case REAPER_DABI_RANGE_ERROR: return "range error";
    case REAPER_DABI_OUT_OF_MEMORY: return "out of memory";
    case REAPER_DABI_IO_ERROR: return "I/O error";
    case REAPER_DABI_UNSUPPORTED: return "unsupported operation";
    case REAPER_DABI_RUNTIME_BUSY: return "runtime still owns live objects";
    default: return "unknown DABI64 runtime status";
    }
}

ReaperDabiStatus reaper_dabi_frame_init(
    ReaperDabiFrame *frame,
    ReaperDabiRuntime *runtime
) {
    if (frame == NULL || !runtime_valid(runtime))
        return REAPER_DABI_INVALID_ARGUMENT;
    if (runtime->live_frames == UINT64_MAX)
        return REAPER_DABI_RANGE_ERROR;
    memset(frame, 0, sizeof *frame);
    frame->runtime = runtime;
    runtime->live_frames++;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_frame_hold(
    ReaperDabiFrame *frame,
    const ReaperDabiValue *value,
    uint64_t *slot
) {
    ReaperDabiValue copy = reaper_dabi_unit();
    ReaperDabiRuntime *runtime;
    if (frame == NULL || slot == NULL || frame->runtime == NULL ||
        !runtime_valid(frame->runtime) || !value_is_valid_scalar(value))
        return REAPER_DABI_INVALID_ARGUMENT;
    runtime = frame->runtime;
    if (frame->count >= runtime->max_frame_slots) return REAPER_DABI_RANGE_ERROR;
    if (frame->count == frame->capacity) {
        uint64_t next_capacity = frame->capacity == 0U
            ? 8U : frame->capacity * 2U;
        uint64_t old_bytes = frame->capacity * sizeof *frame->values;
        uint64_t new_bytes;
        ReaperDabiValue *next_values;
        if (next_capacity < frame->capacity ||
            next_capacity > runtime->max_frame_slots)
            next_capacity = runtime->max_frame_slots;
        if (next_capacity <= frame->capacity ||
            next_capacity > SIZE_MAX / sizeof *frame->values)
            return REAPER_DABI_RANGE_ERROR;
        new_bytes = next_capacity * sizeof *frame->values;
        if (new_bytes - old_bytes >
            runtime->max_allocated_bytes -
                (runtime->allocated_bytes > runtime->max_allocated_bytes
                    ? runtime->max_allocated_bytes : runtime->allocated_bytes))
            return REAPER_DABI_OUT_OF_MEMORY;
        next_values = realloc(frame->values, (size_t)new_bytes);
        if (next_values == NULL) return REAPER_DABI_OUT_OF_MEMORY;
        frame->values = next_values;
        frame->capacity = next_capacity;
        runtime->allocated_bytes += new_bytes - old_bytes;
    }
    {
        ReaperDabiStatus status = reaper_dabi_value_copy(runtime, value, &copy);
        if (status != REAPER_DABI_OK) return status;
    }
    *slot = frame->count;
    frame->values[frame->count++] = copy;
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_frame_set(
    ReaperDabiFrame *frame,
    uint64_t slot,
    const ReaperDabiValue *value
) {
    ReaperDabiValue copy = reaper_dabi_unit();
    ReaperDabiStatus status;
    if (frame == NULL || frame->runtime == NULL ||
        slot >= frame->count || !value_is_valid_scalar(value))
        return REAPER_DABI_INVALID_ARGUMENT;
    status = reaper_dabi_value_copy(frame->runtime, value, &copy);
    if (status != REAPER_DABI_OK) return status;
    reaper_dabi_value_drop(frame->runtime, &frame->values[slot]);
    frame->values[slot] = copy;
    return REAPER_DABI_OK;
}

void reaper_dabi_frame_destroy(ReaperDabiFrame *frame) {
    ReaperDabiRuntime *runtime;
    if (frame == NULL) return;
    runtime = frame->runtime;
    if (runtime_valid(runtime)) {
        for (uint64_t i = 0U; i < frame->count; ++i)
            reaper_dabi_value_drop(runtime, &frame->values[i]);
        {
            uint64_t bytes = frame->capacity * sizeof *frame->values;
            runtime->allocated_bytes = bytes <= runtime->allocated_bytes
                ? runtime->allocated_bytes - bytes : 0U;
        }
        if (runtime->live_frames != 0U) runtime->live_frames--;
    }
    free(frame->values);
    memset(frame, 0, sizeof *frame);
}
