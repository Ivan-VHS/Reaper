#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/dabi64_program.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t output[256];
    uint64_t output_length;
    int fail_writes;
    uint8_t input[64];
    uint64_t input_length;
    uint64_t input_offset;
    uint8_t file_output[64];
    uint64_t file_output_length;
    uint64_t read_calls;
    uint64_t write_calls;
    uint64_t open_calls;
    uint64_t close_calls;
} ProgramHost;

static int32_t program_write(void *context, int64_t fd, const uint8_t *bytes,
                             uint64_t length, uint64_t *written) {
    ProgramHost *host = (ProgramHost *)context;
    uint8_t *destination;
    uint64_t *destination_length;
    uint64_t capacity;
    if (host->fail_writes || written == NULL ||
        (length != 0u && bytes == NULL))
        return -1;
    if (fd == 1) {
        destination = host->output;
        destination_length = &host->output_length;
        capacity = sizeof host->output;
    } else if (fd == INT64_C(1001)) {
        destination = host->file_output;
        destination_length = &host->file_output_length;
        capacity = sizeof host->file_output;
    } else {
        return -1;
    }
    uint64_t count = length > 2u ? 2u : length;
    if (count > capacity - *destination_length) return -1;
    if (count != 0u)
        memcpy(destination + (size_t)*destination_length, bytes, (size_t)count);
    *destination_length += count;
    *written = count;
    if (fd != 1) host->write_calls++;
    return 0;
}

static int32_t program_open(void *context, const uint8_t *path,
                            uint64_t path_length, uint32_t flags,
                            int64_t *descriptor) {
    ProgramHost *host = (ProgramHost *)context;
    (void)flags;
    if (host == NULL || descriptor == NULL || path == NULL ||
        path_length != 13u || memcmp(path, "/virtual/file", 13u) != 0)
        return -1;
    *descriptor = INT64_C(1001);
    host->open_calls++;
    return 0;
}

static int32_t program_read(void *context, int64_t descriptor,
                            uint8_t *bytes, uint64_t capacity,
                            uint64_t *read_count) {
    ProgramHost *host = (ProgramHost *)context;
    if (host == NULL || descriptor != INT64_C(1001) ||
        read_count == NULL || (capacity != 0u && bytes == NULL))
        return -1;
    uint64_t remaining = host->input_length - host->input_offset;
    uint64_t count = remaining < capacity ? remaining : capacity;
    if (count != 0u)
        memcpy(bytes, host->input + (size_t)host->input_offset, (size_t)count);
    host->input_offset += count;
    *read_count = count;
    host->read_calls++;
    return 0;
}

static int32_t program_close(void *context, int64_t descriptor) {
    ProgramHost *host = (ProgramHost *)context;
    if (host == NULL || descriptor != INT64_C(1001)) return -1;
    host->close_calls++;
    return 0;
}

static void test_runtime_program_each(void) {
    static const uint8_t red[] = "red";
    static const uint8_t blue[] = "blue";
    ProgramHost state = {0};
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &state, program_write, NULL, NULL, NULL
    };
    ReaperDabiRuntime runtime;
    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);

    const ReaperDabiInstruction code[] = {
        {REAPER_DABI_OP_CONST_STRING, 0u, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, red, 3u},
        {REAPER_DABI_OP_CONST_STRING, 0u, 1u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, blue, 4u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_ARRAY_NEW, 2u,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_ARRAY_PUSH, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 0u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_ARRAY_PUSH, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 1u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_ITER_BEGIN, 3u,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_ITER_NEXT, 4u, 5u, 3u,
         REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_JUMP_IF_FALSE, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 4u, REAPER_DABI_PROGRAM_NO_SLOT, 10u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_EMIT, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 5u, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_JUMP, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 6u, 0, NULL, 0u},
        {REAPER_DABI_OP_RETURN, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 1u, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u}
    };
    ReaperDabiProgram program = {code, 11u, 6u, 100u};
    ReaperDabiProgramError error;
    ReaperDabiValue result;
    assert(reaper_dabi_program_verify(&program, &error) == REAPER_DABI_OK);
    assert(reaper_dabi_program_execute(&runtime, &program, &result, &error) == REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_STRING);
    assert(state.output_length == 9u);
    assert(memcmp(state.output, "red\nblue\n", 9u) == 0);
    reaper_dabi_value_drop(&runtime, &result);
    assert(runtime.live_objects == 0u);

    state.fail_writes = 1;
    assert(reaper_dabi_program_execute(&runtime, &program, &result, &error) == REAPER_DABI_IO_ERROR);
    assert(runtime.live_objects == 0u);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_canonical_ir_lowering(void) {
    const ReaperIrNode nodes[] = {
        {REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64,
         REAPER_IR_NO_VALUE, REAPER_IR_NO_VALUE, 19, 1u, 1u},
        {REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64,
         REAPER_IR_NO_VALUE, REAPER_IR_NO_VALUE, 23, 1u, 5u},
        {REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0u, 1u, 0, 1u, 3u},
        {REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2u,
         REAPER_IR_NO_VALUE, 0, 1u, 1u}
    };
    const ReaperIrModule module = {nodes, 4u};
    ReaperDabiInstruction instructions[4];
    ReaperDabiProgram program;
    ReaperDabiProgramError error;
    ReaperDabiValue result;
    ProgramHost host_state = {0};
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &host_state, program_write, NULL, NULL, NULL
    };
    ReaperDabiRuntime runtime;

    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);
    assert(reaper_dabi_lower_ir(&module, instructions, 4u, 40u,
                                &program, &error) == REAPER_DABI_OK);
    assert(reaper_dabi_program_execute(&runtime, &program, &result, &error) ==
           REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_I64 && result.payload.i64 == 42);
    reaper_dabi_value_drop(&runtime, &result);
    assert(runtime.live_objects == 0u);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_verified_program_executes_file_io_runtime_calls(void) {
    static const uint8_t path[] = "/virtual/file";
    static const uint8_t payload[] = "xyz";
    ProgramHost state = {0};
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &state, program_write, program_open, program_read, program_close
    };
    ReaperDabiRuntime runtime;
    memcpy(state.input, "abcdefgh", 8u);
    state.input_length = 8u;
    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);

    const ReaperDabiInstruction code[] = {
        {REAPER_DABI_OP_CONST_STRING, 0u, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, path, 13u},
        {REAPER_DABI_OP_CONST_I64, 0u, 1u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_OPEN, 2u,
         REAPER_DABI_PROGRAM_NO_SLOT, 0u, 1u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CONST_I64, 0u, 3u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 4, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_READ, 4u,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 3u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CONST_I64, 0u, 5u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 16, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_READ, 6u,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 5u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_READ, 7u,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 5u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CONST_STRING, 0u, 8u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, payload, 3u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_WRITE, 9u,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, 8u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_CALL, REAPER_DABI_CALL_FILE_CLOSE,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT,
         2u, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_RETURN, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 7u, REAPER_DABI_PROGRAM_NO_SLOT,
         0u, 0, NULL, 0u}
    };
    ReaperDabiProgram program = {code, 12u, 10u, 100u};
    ReaperDabiProgramError error;
    ReaperDabiValue result = reaper_dabi_unit();
    const uint8_t *view = NULL;
    uint64_t length = 0u;

    assert(reaper_dabi_program_verify(&program, &error) == REAPER_DABI_OK);
    assert(reaper_dabi_program_execute(&runtime, &program, &result, &error) ==
        REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_STRING);
    assert(reaper_dabi_string_view(&result, &view, &length) == REAPER_DABI_OK);
    assert(length == 0u);
    assert(state.open_calls == 1u);
    assert(state.read_calls == 3u);
    assert(state.input_offset == 8u);
    assert(state.write_calls == 2u);
    assert(state.file_output_length == 3u);
    assert(memcmp(state.file_output, "xyz", 3u) == 0);
    assert(state.close_calls == 1u);
    reaper_dabi_value_drop(&runtime, &result);
    assert(runtime.live_objects == 0u);
    assert(runtime.open_file_count == 0u);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

static void test_verifier_rejects_bad_control_flow(void) {
    const ReaperDabiInstruction code[] = {
        {REAPER_DABI_OP_JUMP, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 99u, 0, NULL, 0u}
    };
    ReaperDabiProgram program = {code, 1u, 1u, 20u};
    assert(reaper_dabi_program_verify(&program, NULL) == REAPER_DABI_RANGE_ERROR);
}

static void test_caller_owned_workspace_is_allocation_free(void) {
    const ReaperDabiInstruction code[] = {
        {REAPER_DABI_OP_CONST_I64, 0u, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 19, NULL, 0u},
        {REAPER_DABI_OP_CONST_I64, 0u, 1u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, REAPER_DABI_PROGRAM_NO_SLOT, 0u, 23, NULL, 0u},
        {REAPER_DABI_OP_ADD_I64, 0u, 2u, REAPER_DABI_PROGRAM_NO_SLOT,
         0u, 1u, 0u, 0, NULL, 0u},
        {REAPER_DABI_OP_RETURN, 0u, REAPER_DABI_PROGRAM_NO_SLOT,
         REAPER_DABI_PROGRAM_NO_SLOT, 2u, REAPER_DABI_PROGRAM_NO_SLOT,
         0u, 0, NULL, 0u}
    };
    const ReaperDabiProgram program = {code, 4u, 3u, 32u};
    ProgramHost host_state = {0};
    ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION, (uint32_t)sizeof(ReaperDabiHostV1),
        &host_state, program_write, NULL, NULL, NULL
    };
    ReaperDabiRuntime runtime;
    ReaperDabiProgramError error;
    ReaperDabiValue result = reaper_dabi_unit();
    ReaperDabiValue workspace[3];

    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);

    workspace[0] = reaper_dabi_i64(77);
    assert(reaper_dabi_program_execute_with_workspace(
        &runtime, &program, &workspace[0], &error, workspace, 3u
    ) == REAPER_DABI_INVALID_ARGUMENT);
    assert(workspace[0].tag == REAPER_DABI_TAG_I64 &&
           workspace[0].payload.i64 == 77);

    assert(reaper_dabi_program_execute_with_workspace(
        &runtime, &program, &result, &error, workspace, 2u
    ) == REAPER_DABI_RANGE_ERROR);
    assert(reaper_dabi_program_execute_with_workspace(
        &runtime, &program, &result, &error,
        (ReaperDabiValue *)(void *)((unsigned char *)workspace + 1u), 3u
    ) == REAPER_DABI_INVALID_ARGUMENT);
    assert(result.tag == REAPER_DABI_TAG_UNIT);
    assert(runtime.live_frames == 0u);

    assert(reaper_dabi_program_execute_with_workspace(
        &runtime, &program, &result, &error, workspace, 3u
    ) == REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_I64 && result.payload.i64 == 42);
    assert(runtime.allocated_bytes == 0u);
    assert(runtime.live_objects == 0u);
    assert(runtime.live_frames == 0u);
    for (size_t i = 0u; i < 3u; ++i) {
        assert(workspace[i].tag == REAPER_DABI_TAG_UNIT);
        assert(workspace[i].payload.object == NULL);
    }

    reaper_dabi_value_drop(&runtime, &result);
    assert(reaper_dabi_program_execute_with_workspace(
        &runtime, &program, &result, &error, workspace, 3u
    ) == REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_I64 && result.payload.i64 == 42);
    assert(runtime.allocated_bytes == 0u);
    reaper_dabi_value_drop(&runtime, &result);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
}

int main(void) {
    test_runtime_program_each();
    test_verifier_rejects_bad_control_flow();
    test_canonical_ir_lowering();
    test_caller_owned_workspace_is_allocation_free();
    puts("DABI64 runtime-call program tests passed");
    return 0;
}
