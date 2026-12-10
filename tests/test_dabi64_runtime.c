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
    if (state == NULL || written == NULL || descriptor != 1 ||
        state->fail_write || (length != 0U && bytes == NULL))
        return -1;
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

static ReaperDabiRuntime make_runtime(RuntimeHostState *state) {
    ReaperDabiRuntime runtime;
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        state,
        host_write,
        NULL,
        NULL,
        NULL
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

int main(void) {
    test_string_concat_and_owned_views();
    test_array_iteration_retains_source();
    test_array_cycles_and_range_checks();
    test_cleanup_frames_and_runtime_busy();
    test_partial_write_and_zero_progress();
    test_runtime_limits_and_runtime_identity();
    test_value_copy_and_drop_runtime_identity();
    puts("DABI64 runtime tests: 7 groups passed");
    return 0;
}
