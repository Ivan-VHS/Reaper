#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/dabi64_runtime.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct RuntimeHostState {
    uint8_t output[128];
    uint64_t output_length;
    uint64_t max_write;
    int fail_write;
    uint8_t input[128];
    uint64_t input_length;
    uint64_t input_offset;
    uint64_t open_calls;
    uint64_t read_calls;
    uint64_t close_calls;
    int fail_open;
    int fail_read;
    int fail_close;
    int overreport_read;
    int zero_progress_write;
    int overreport_write;
} RuntimeHostState;

static int32_t host_write(
    void *context,
    int64_t descriptor,
    const uint8_t *bytes,
    uint64_t length,
    uint64_t *written
) {
    RuntimeHostState *state = (RuntimeHostState *)context;
    uint64_t count;
    if (state == NULL || written == NULL ||
        (descriptor != 1 && descriptor < INT64_C(1000)) ||
        state->fail_write || (length != 0U && bytes == NULL))
        return -1;
    if (state->zero_progress_write) {
        *written = 0U;
        return 0;
    }
    if (state->overreport_write) {
        *written = length + 1U;
        return 0;
    }
    count = state->max_write != 0U && length > state->max_write
        ? state->max_write : length;
    if (count > sizeof state->output - state->output_length)
        return -1;
    if (count != 0U)
        memcpy(state->output + (size_t)state->output_length,
            bytes, (size_t)count);
    state->output_length += count;
    *written = count;
    return 0;
}

static int32_t host_open(
    void *context,
    const uint8_t *path,
    uint64_t path_length,
    uint32_t flags,
    int64_t *descriptor
) {
    RuntimeHostState *state = (RuntimeHostState *)context;
    (void)flags;
    if (state == NULL || descriptor == NULL || path == NULL ||
        path_length == 0U || state->fail_open)
        return -1;
    *descriptor = INT64_C(1000) + (int64_t)state->open_calls;
    state->open_calls++;
    return 0;
}

static int32_t host_read(
    void *context,
    int64_t descriptor,
    uint8_t *bytes,
    uint64_t capacity,
    uint64_t *read_count
) {
    RuntimeHostState *state = (RuntimeHostState *)context;
    uint64_t count;
    if (state == NULL || descriptor < INT64_C(1000) ||
        read_count == NULL || state->fail_read ||
        (capacity != 0U && bytes == NULL))
        return -1;
    if (state->overreport_read) {
        *read_count = capacity == UINT64_MAX ? UINT64_MAX : capacity + 1U;
        return 0;
    }
    count = state->input_length - state->input_offset;
    if (count > capacity) count = capacity;
    if (count != 0U)
        memcpy(bytes, state->input + (size_t)state->input_offset, (size_t)count);
    state->input_offset += count;
    *read_count = count;
    state->read_calls++;
    return 0;
}

static int32_t host_close(void *context, int64_t descriptor) {
    RuntimeHostState *state = (RuntimeHostState *)context;
    if (state == NULL || descriptor < INT64_C(1000) || state->fail_close)
        return -1;
    state->close_calls++;
    return 0;
}

static ReaperDabiRuntime make_runtime(RuntimeHostState *state) {
    ReaperDabiRuntime runtime;
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        state,
        host_write,
        host_open,
        host_read,
        host_close
    };
    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);
    return runtime;
}

static void test_string_concat_and_owned_views(void) {
    RuntimeHostState host = {{0}, 0U, 2U, 0};
    ReaperDabiRuntime runtime = make_runtime(&host);
    static const uint8_t left_bytes[] = {'r','e','d'};
    static const uint8_t right_bytes[] = {'b','l','u','e'};
    ReaperDabiValue left = reaper_dabi_unit();
    ReaperDabiValue right = reaper_dabi_unit();
    ReaperDabiValue joined = reaper_dabi_unit();
    const uint8_t *view = NULL;
    uint64_t length = 0U;

    assert(reaper_dabi_string_new(&runtime, left_bytes,
        sizeof left_bytes, &left) == REAPER_DABI_OK);
    assert(reaper_dabi_string_new(&runtime, right_bytes,
        sizeof right_bytes, &right) == REAPER_DABI_OK);
    assert(reaper_dabi_string_concat(&runtime, &left, &right,
        &joined) == REAPER_DABI_OK);
    assert(reaper_dabi_string_view(&joined, &view, &length) == REAPER_DABI_OK);
    assert(length == 7U);
    assert(memcmp(view, "redblue", 7U) == 0);
    assert(reaper_dabi_emit(&runtime, &joined) == REAPER_DABI_OK);
    assert(host.output_length == 8U);
    assert(memcmp(host.output, "redblue\n", 8U) == 0);

    reaper_dabi_value_drop(&runtime, &joined);
    reaper_dabi_value_drop(&runtime, &right);
    reaper_dabi_value_drop(&runtime, &left);
    assert(runtime.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_array_iteration_retains_source(void) {
    RuntimeHostState host = {{0}, 0U, 3U, 0};
    ReaperDabiRuntime runtime = make_runtime(&host);
    static const uint8_t item_bytes[] = "kept";
    ReaperDabiValue array = reaper_dabi_unit();
    ReaperDabiValue item = reaper_dabi_unit();
    ReaperDabiValue iterator = reaper_dabi_unit();
    ReaperDabiValue current = reaper_dabi_unit();
    int has_value = 0;
    const uint8_t *view = NULL;
    uint64_t length = 0U;

    assert(reaper_dabi_array_new(&runtime, &array) == REAPER_DABI_OK);
    assert(reaper_dabi_string_new(&runtime, item_bytes,
        sizeof item_bytes - 1U, &item) == REAPER_DABI_OK);
    assert(reaper_dabi_array_push(&runtime, &array, &item) == REAPER_DABI_OK);
    assert(reaper_dabi_iterator_begin(&runtime, &array,
        &iterator) == REAPER_DABI_OK);

    reaper_dabi_value_drop(&runtime, &array);
    assert(runtime.live_objects == 3U);
    assert(reaper_dabi_iterator_next(&runtime, &iterator,
        &current, &has_value) == REAPER_DABI_OK);
    assert(has_value == 1);
    assert(reaper_dabi_string_view(&current, &view, &length) == REAPER_DABI_OK);
    assert(length == 4U && memcmp(view, "kept", 4U) == 0);

    reaper_dabi_value_drop(&runtime, &current);
    assert(reaper_dabi_iterator_next(&runtime, &iterator,
        &current, &has_value) == REAPER_DABI_OK);
    assert(has_value == 0);
    reaper_dabi_value_drop(&runtime, &iterator);
    reaper_dabi_value_drop(&runtime, &item);
    assert(runtime.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_array_cycles_and_range_checks(void) {
    RuntimeHostState host = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime = make_runtime(&host);
    ReaperDabiValue outer = reaper_dabi_unit();
    ReaperDabiValue inner = reaper_dabi_unit();
    ReaperDabiValue value = reaper_dabi_unit();
    uint64_t length = 0U;

    assert(reaper_dabi_array_new(&runtime, &outer) == REAPER_DABI_OK);
    assert(reaper_dabi_array_new(&runtime, &inner) == REAPER_DABI_OK);
    assert(reaper_dabi_array_push(&runtime, &outer, &inner) == REAPER_DABI_OK);
    assert(reaper_dabi_array_push(&runtime, &inner, &outer) ==
        REAPER_DABI_INVALID_VALUE);
    assert(reaper_dabi_array_length(&outer, &length) == REAPER_DABI_OK);
    assert(length == 1U);
    assert(reaper_dabi_array_get(&runtime, &outer, 1U, &value) ==
        REAPER_DABI_RANGE_ERROR);

    reaper_dabi_value_drop(&runtime, &inner);
    reaper_dabi_value_drop(&runtime, &outer);
    assert(runtime.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_cleanup_frames_and_runtime_busy(void) {
    RuntimeHostState host = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime = make_runtime(&host);
    ReaperDabiValue string = reaper_dabi_unit();
    ReaperDabiValue copy = reaper_dabi_unit();
    ReaperDabiFrame frame;
    uint64_t slot = REAPER_DABI64_NO_SLOT;
    static const uint8_t bytes[] = "frame";

    assert(reaper_dabi_string_new(&runtime, bytes,
        sizeof bytes - 1U, &string) == REAPER_DABI_OK);
    assert(reaper_dabi_value_copy(&runtime, &string, &copy) == REAPER_DABI_OK);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_RUNTIME_BUSY);
    assert(reaper_dabi_frame_init(&frame, &runtime) == REAPER_DABI_OK);
    assert(reaper_dabi_frame_hold(&frame, &copy, &slot) == REAPER_DABI_OK);
    assert(slot == 0U);
    assert(reaper_dabi_frame_set(&frame, slot, &string) == REAPER_DABI_OK);
    reaper_dabi_frame_destroy(&frame);

    reaper_dabi_value_drop(&runtime, &copy);
    reaper_dabi_value_drop(&runtime, &string);
    assert(runtime.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_partial_write_and_zero_progress(void) {
    RuntimeHostState host = {{0}, 0U, 1U, 0};
    ReaperDabiRuntime runtime = make_runtime(&host);
    ReaperDabiValue value = reaper_dabi_i64(42);
    assert(reaper_dabi_emit(&runtime, &value) == REAPER_DABI_OK);
    assert(host.output_length == 3U);
    assert(memcmp(host.output, "42\n", 3U) == 0);

    host.fail_write = 1;
    assert(reaper_dabi_emit(&runtime, &value) == REAPER_DABI_IO_ERROR);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}


static void test_runtime_limits_and_runtime_identity(void) {
    RuntimeHostState host_a = {{0}, 0U, 0U, 0};
    RuntimeHostState host_b = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime_a;
    ReaperDabiRuntime runtime_b;
    ReaperDabiHostV1 host_table_a = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &host_a, host_write, NULL, NULL, NULL
    };
    ReaperDabiHostV1 host_table_b = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &host_b, host_write, NULL, NULL, NULL
    };
    ReaperDabiRuntimeConfig config = {1U, 0U, 1U, 2U};
    ReaperDabiValue limited_array = reaper_dabi_unit();
    ReaperDabiValue foreign_array = reaper_dabi_unit();
    ReaperDabiValue foreign_string = reaper_dabi_unit();

    assert(reaper_dabi_runtime_init(&runtime_a, &host_table_a, &config) ==
        REAPER_DABI_OK);
    assert(reaper_dabi_array_new(&runtime_a, &limited_array) == REAPER_DABI_OK);
    assert(reaper_dabi_string_new(&runtime_a, (const uint8_t *)"x", 1U,
        &foreign_string) == REAPER_DABI_OUT_OF_MEMORY);
    reaper_dabi_value_drop(&runtime_a, &limited_array);
    assert(reaper_dabi_runtime_destroy(&runtime_a) == REAPER_DABI_OK);

    assert(reaper_dabi_runtime_init(&runtime_a, &host_table_a, NULL) ==
        REAPER_DABI_OK);
    assert(reaper_dabi_runtime_init(&runtime_b, &host_table_b, NULL) ==
        REAPER_DABI_OK);
    assert(reaper_dabi_array_new(&runtime_b, &foreign_array) == REAPER_DABI_OK);
    assert(reaper_dabi_string_new(&runtime_a, (const uint8_t *)"foreign", 7U,
        &foreign_string) == REAPER_DABI_OK);
    assert(reaper_dabi_array_push(&runtime_b, &foreign_array, &foreign_string) ==
        REAPER_DABI_INVALID_VALUE);
    reaper_dabi_value_drop(&runtime_a, &foreign_string);
    reaper_dabi_value_drop(&runtime_b, &foreign_array);
    assert(reaper_dabi_runtime_destroy(&runtime_a) == REAPER_DABI_OK);
    assert(reaper_dabi_runtime_destroy(&runtime_b) == REAPER_DABI_OK);
}


static void test_value_copy_and_drop_runtime_identity(void) {
    RuntimeHostState host_a = {{0}, 0U, 0U, 0};
    RuntimeHostState host_b = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime_a = make_runtime(&host_a);
    ReaperDabiRuntime runtime_b = make_runtime(&host_b);
    static const uint8_t bytes[] = "owned";
    ReaperDabiValue source = reaper_dabi_unit();
    ReaperDabiValue destination = reaper_dabi_unit();

    assert(reaper_dabi_string_new(&runtime_a, bytes,
        sizeof bytes - 1U, &source) == REAPER_DABI_OK);
    assert(reaper_dabi_value_copy(&runtime_a, &source,
        &destination) == REAPER_DABI_OK);
    assert(reaper_dabi_value_copy(&runtime_a, &source,
        &source) == REAPER_DABI_OK);
    assert(reaper_dabi_value_copy(&runtime_a, &source,
        &destination) == REAPER_DABI_INVALID_ARGUMENT);

    reaper_dabi_value_drop(&runtime_b, &source);
    assert(source.tag == REAPER_DABI_TAG_STRING);
    reaper_dabi_value_drop(&runtime_a, &destination);
    reaper_dabi_value_drop(&runtime_a, &source);
    assert(runtime_a.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime_a) == REAPER_DABI_OK);
    assert(reaper_dabi_runtime_destroy(&runtime_b) == REAPER_DABI_OK);
}


static void test_file_calls_keep_host_descriptors_private(void) {
    RuntimeHostState host = {0};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handle = reaper_dabi_unit();
    ReaperDabiValue result = reaper_dabi_unit();
    ReaperDabiValue auxiliary = reaper_dabi_unit();
    ReaperDabiValue arguments[2];
    const uint8_t *view = NULL;
    uint64_t length = 0U;
    uint64_t descriptor_count = 0U;
    const ReaperDabiCallDescriptor *table;

    memcpy(host.input, "abcdef", 6U);
    host.input_length = 6U;
    runtime = make_runtime(&host);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"/tmp/input",
        10U, &path) == REAPER_DABI_OK);

    arguments[0] = path;
    arguments[1] = reaper_dabi_i64(0);
    assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_OPEN,
        arguments, 2U, &handle, &auxiliary) == REAPER_DABI_OK);
    assert(handle.tag == REAPER_DABI_TAG_FILE);
    assert(handle.payload.object != NULL);
    assert(runtime.open_file_count == 1U && host.open_calls == 1U);
    {
        ReaperDabiValue shared_handle = reaper_dabi_unit();
        assert(reaper_dabi_value_copy(&runtime, &handle,
            &shared_handle) == REAPER_DABI_OK);
        assert(shared_handle.tag == REAPER_DABI_TAG_FILE);
        reaper_dabi_value_drop(&runtime, &shared_handle);
    }

    arguments[0] = handle;
    arguments[1] = reaper_dabi_i64(3);
    assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_READ,
        arguments, 2U, &result, &auxiliary) == REAPER_DABI_OK);
    assert(reaper_dabi_string_view(&result, &view, &length) == REAPER_DABI_OK);
    assert(length == 3U && memcmp(view, "abc", 3U) == 0);
    reaper_dabi_value_drop(&runtime, &result);

    assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_READ,
        arguments, 2U, &result, &auxiliary) == REAPER_DABI_OK);
    assert(reaper_dabi_string_view(&result, &view, &length) == REAPER_DABI_OK);
    assert(length == 3U && memcmp(view, "def", 3U) == 0);
    reaper_dabi_value_drop(&runtime, &result);

    assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_READ,
        arguments, 2U, &result, &auxiliary) == REAPER_DABI_OK);
    assert(reaper_dabi_string_view(&result, &view, &length) == REAPER_DABI_OK);
    assert(length == 0U);
    reaper_dabi_value_drop(&runtime, &result);
    assert(host.read_calls == 3U);

    {
        ReaperDabiValue payload = reaper_dabi_unit();
        assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"xyz",
            3U, &payload) == REAPER_DABI_OK);
        host.max_write = 2U;
        arguments[0] = handle;
        arguments[1] = payload;
        assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_WRITE,
            arguments, 2U, &result, &auxiliary) == REAPER_DABI_OK);
        assert(result.tag == REAPER_DABI_TAG_I64 && result.payload.i64 == 3);
        assert(host.output_length == 3U);
        assert(memcmp(host.output, "xyz", 3U) == 0);
        result = reaper_dabi_unit();

        host.zero_progress_write = 1;
        assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_WRITE,
            arguments, 2U, &result, &auxiliary) == REAPER_DABI_IO_ERROR);
        assert(result.tag == REAPER_DABI_TAG_UNIT);
        host.zero_progress_write = 0;
        host.overreport_write = 1;
        assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_WRITE,
            arguments, 2U, &result, &auxiliary) == REAPER_DABI_IO_ERROR);
        assert(result.tag == REAPER_DABI_TAG_UNIT);
        host.overreport_write = 0;
        host.fail_write = 1;
        assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_WRITE,
            arguments, 2U, &result, &auxiliary) == REAPER_DABI_IO_ERROR);
        host.fail_write = 0;
        reaper_dabi_value_drop(&runtime, &payload);
    }

    table = reaper_dabi_call_table(&descriptor_count);
    assert(table != NULL && descriptor_count >= 13U);
    assert(strcmp(table[9].name, "file.open") == 0);
    assert(strcmp(table[10].name, "file.read") == 0);
    assert(strcmp(table[11].name, "file.close") == 0);
    assert(strcmp(table[12].name, "file.write") == 0);

    arguments[0] = handle;
    assert(reaper_dabi_dispatch(&runtime, REAPER_DABI_CALL_FILE_CLOSE,
        arguments, 1U, &result, &auxiliary) == REAPER_DABI_OK);
    assert(runtime.open_file_count == 0U && host.close_calls == 1U);
    assert(reaper_dabi_file_close(&runtime, &handle) == REAPER_DABI_INVALID_VALUE);

    reaper_dabi_value_drop(&runtime, &handle);
    reaper_dabi_value_drop(&runtime, &path);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_file_cleanup_retries_failed_host_close(void) {
    RuntimeHostState host = {0};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handle = reaper_dabi_unit();

    runtime = make_runtime(&host);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"/tmp/retry",
        10U, &path) == REAPER_DABI_OK);
    assert(reaper_dabi_file_open(&runtime, &path, 0U, &handle) == REAPER_DABI_OK);
    reaper_dabi_value_drop(&runtime, &path);

    host.fail_close = 1;
    assert(reaper_dabi_file_close(&runtime, &handle) == REAPER_DABI_IO_ERROR);
    assert(runtime.open_file_count == 1U);
    reaper_dabi_value_drop(&runtime, &handle);
    assert(runtime.live_objects == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_IO_ERROR);
    assert(runtime.initialized == 1U && runtime.open_file_count == 1U);

    host.fail_close = 0;
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
    assert(host.close_calls == 1U);
}

static void test_file_read_limits_and_host_contract_failures(void) {
    RuntimeHostState host = {0};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handle = reaper_dabi_unit();
    ReaperDabiValue output = reaper_dabi_unit();

    runtime = make_runtime(&host);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"/tmp/limits",
        11U, &path) == REAPER_DABI_OK);
    assert(reaper_dabi_file_open(&runtime, &path, 0U, &handle) == REAPER_DABI_OK);
    assert(reaper_dabi_file_read(&runtime, &handle, 0U, &output) ==
        REAPER_DABI_RANGE_ERROR);
    assert(reaper_dabi_file_read(&runtime, &handle,
        (uint64_t)REAPER_DABI_RUNTIME_MAX_FILE_READ_BYTES + 1U,
        &output) == REAPER_DABI_RANGE_ERROR);
    host.overreport_read = 1;
    assert(reaper_dabi_file_read(&runtime, &handle, 8U, &output) ==
        REAPER_DABI_IO_ERROR);
    assert(output.tag == REAPER_DABI_TAG_UNIT);
    host.overreport_read = 0;
    host.fail_read = 1;
    assert(reaper_dabi_file_read(&runtime, &handle, 8U, &output) ==
        REAPER_DABI_IO_ERROR);
    host.fail_read = 0;

    assert(reaper_dabi_file_close(&runtime, &handle) == REAPER_DABI_OK);
    reaper_dabi_value_drop(&runtime, &handle);
    reaper_dabi_value_drop(&runtime, &path);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_runtime_destroy_closes_unreleased_file_handles(void) {
    RuntimeHostState host = {0};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handle = reaper_dabi_unit();

    runtime = make_runtime(&host);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"/tmp/exit",
        9U, &path) == REAPER_DABI_OK);
    assert(reaper_dabi_file_open(&runtime, &path, 0U, &handle) == REAPER_DABI_OK);
    reaper_dabi_value_drop(&runtime, &path);
    reaper_dabi_value_drop(&runtime, &handle);

    assert(host.close_calls == 1U);
    assert(runtime.open_file_count == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
    assert(runtime.initialized == 0U);
}

static void test_file_slot_table_is_lazy_for_small_runtime_budgets(void) {
    RuntimeHostState host_state = {0};
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        &host_state,
        host_write,
        host_open,
        host_read,
        host_close
    };
    ReaperDabiRuntimeConfig config = {8U, 1024U, 8U, 8U};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handle = reaper_dabi_unit();

    assert(reaper_dabi_runtime_init(&runtime, &host, &config) == REAPER_DABI_OK);
    assert(runtime.file_slots == NULL);
    assert(runtime.allocated_bytes == 0U);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"x", 1U,
        &path) == REAPER_DABI_OK);
    assert(reaper_dabi_file_open(&runtime, &path, 0U, &handle) ==
        REAPER_DABI_OUT_OF_MEMORY);
    assert(runtime.file_slots == NULL);
    assert(host_state.open_calls == 0U);
    reaper_dabi_value_drop(&runtime, &path);
    assert(runtime.allocated_bytes == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_file_slot_table_is_bounded_and_tokens_do_not_alias(void) {
    RuntimeHostState host = {0};
    ReaperDabiRuntime runtime;
    ReaperDabiValue path = reaper_dabi_unit();
    ReaperDabiValue handles[REAPER_DABI_RUNTIME_MAX_OPEN_FILES];
    ReaperDabiValue overflow = reaper_dabi_unit();

    runtime = make_runtime(&host);
    assert(reaper_dabi_string_new(&runtime, (const uint8_t *)"/tmp/slot",
        9U, &path) == REAPER_DABI_OK);
    for (uint64_t i = 0U; i < REAPER_DABI_RUNTIME_MAX_OPEN_FILES; ++i) {
        handles[i] = reaper_dabi_unit();
        assert(reaper_dabi_file_open(&runtime, &path, 0U, &handles[i]) ==
            REAPER_DABI_OK);
        assert(handles[i].tag == REAPER_DABI_TAG_FILE);
        assert(handles[i].payload.object != NULL);
    }
    assert(reaper_dabi_file_open(&runtime, &path, 0U, &overflow) ==
        REAPER_DABI_RANGE_ERROR);
    assert(runtime.open_file_count == REAPER_DABI_RUNTIME_MAX_OPEN_FILES);

    for (uint64_t i = 0U; i < REAPER_DABI_RUNTIME_MAX_OPEN_FILES; ++i) {
        assert(reaper_dabi_file_close(&runtime, &handles[i]) == REAPER_DABI_OK);
        reaper_dabi_value_drop(&runtime, &handles[i]);
    }
    reaper_dabi_value_drop(&runtime, &path);
    assert(runtime.open_file_count == 0U);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

int main(void) {
    test_string_concat_and_owned_views();
    test_array_iteration_retains_source();
    test_array_cycles_and_range_checks();
    test_cleanup_frames_and_runtime_busy();
    test_partial_write_and_zero_progress();
    test_runtime_limits_and_runtime_identity();
    test_value_copy_and_drop_runtime_identity();
    test_file_calls_keep_host_descriptors_private();
    test_file_cleanup_retries_failed_host_close();
    test_file_read_limits_and_host_contract_failures();
    test_runtime_destroy_closes_unreleased_file_handles();
    test_file_slot_table_is_bounded_and_tokens_do_not_alias();
    test_file_slot_table_is_lazy_for_small_runtime_budgets();
    puts("DABI64 runtime tests: 13 groups passed");
    return 0;
}
