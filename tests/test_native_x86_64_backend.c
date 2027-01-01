#include "reaper/native_x86_64_backend.h"
#include "reaper/machine_ir_x86_64.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const unsigned char source_text[] = "20 + 22";
static const ReaperSourceFile sources[] = {
    {7u, "native/add.rpr", source_text, sizeof source_text - 1u, 1u}
};
static const ReaperSpan spans[] = {
    {3u, 7u, 0u, sizeof source_text - 1u, 1u, 1u, 1u, 8u}
};
static const ReaperTypedIrType types[] = {
    {0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
     0u, 0u, 1u, 0u, 0u, 3u, "unit"},
    {1u, REAPER_TIR_TYPE_I64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
     0u, 8u, 8u, 0u, 0u, 3u, "i64"},
    {2u, REAPER_TIR_TYPE_BOOL, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
     0u, 1u, 1u, 0u, 0u, 3u, "bool"},
    {3u, REAPER_TIR_TYPE_U32, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
     0u, 4u, 4u, 0u, 0u, 3u, "u32"}
};

static ReaperTypedIrValue i64_values[] = {
    {0u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
     REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 20, 3u},
    {1u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
     REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 22, 3u},
    {2u, 10u, 1u, REAPER_TIR_OP_ADD_I64, 0u, 1u, 0, 3u}
};
static ReaperTypedIrBlock i64_blocks[] = {
    {10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
     REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u}
};
static ReaperTypedIrFunction i64_functions[] = {
    {9u, "main", 1u, 0u, 0u, 0u, 1u, 10u, 3u}
};

static ReaperTypedIrModule make_i64_module(void) {
    ReaperTypedIrModule module = {
        REAPER_TIR_VERSION,
        "x86_64-unknown-linux-gnu",
        8u,
        8u,
        {sources, 1u, spans, 1u},
        types, sizeof types / sizeof types[0],
        NULL, 0u,
        NULL, 0u,
        i64_values, sizeof i64_values / sizeof i64_values[0],
        i64_blocks, sizeof i64_blocks / sizeof i64_blocks[0],
        i64_functions, sizeof i64_functions / sizeof i64_functions[0]
    };
    return module;
}

static void write_fixture(const char *filename, const ReaperElf64Buffer *buffer) {
    char path[1024];
    int written = snprintf(path, sizeof path, "%s/%s",
                           REAPER_NATIVE_X64_FIXTURE_DIR, filename);
    assert(written > 0 && (size_t)written < sizeof path);
    assert(buffer != NULL && buffer->data != NULL && buffer->size <= SIZE_MAX);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(buffer->data, 1u, (size_t)buffer->size, file) ==
           (size_t)buffer->size);
    assert(fclose(file) == 0);
}

static void assert_elf64_relocatable(const ReaperElf64Buffer *buffer) {
    assert(buffer != NULL);
    assert(buffer->data != NULL);
    assert(buffer->size > 64u);
    assert(buffer->data[0] == 0x7fu);
    assert(buffer->data[1] == (uint8_t)'E');
    assert(buffer->data[2] == (uint8_t)'L');
    assert(buffer->data[3] == (uint8_t)'F');
    assert(buffer->data[4] == 2u); /* ELFCLASS64 */
    assert(buffer->data[5] == 1u); /* ELFDATA2LSB */
    assert(buffer->data[16] == 1u && buffer->data[17] == 0u); /* ET_REL */
    assert(buffer->data[18] == 62u && buffer->data[19] == 0u); /* EM_X86_64 */
}

static void test_typed_ir_lowers_to_verified_machine_ir(void) {
    ReaperTypedIrModule module = make_i64_module();
    ReaperMachineIrX64Instruction instructions[3] = {{0}};
    ReaperMachineIrX64Module machine_ir = {0};
    ReaperMachineIrX64Error error = {0};

    assert(reaper_machine_ir_x64_lower_typed_ir(
        &module, instructions, 3u, &machine_ir, &error
    ) == REAPER_MACHINE_IR_X64_OK);
    assert(reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(strcmp(machine_ir.target_triple, "x86_64-unknown-linux-gnu") == 0);
    assert(strcmp(machine_ir.abi, REAPER_MACHINE_IR_X64_ABI_SYSV_AMD64) == 0);
    assert(machine_ir.instruction_count == 3u);
    assert(machine_ir.stack_slot_count == 3u);
    assert(machine_ir.return_slot == 2u);
    assert(machine_ir.return_value_id == 2u);
    assert(machine_ir.return_kind == REAPER_MACHINE_IR_X64_VALUE_I64);
    assert(instructions[0].opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64);
    assert(instructions[0].value_kind == REAPER_MACHINE_IR_X64_VALUE_I64);
    assert(instructions[0].immediate == 20);
    assert(instructions[1].opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64);
    assert(instructions[1].immediate == 22);
    assert(instructions[2].opcode == REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED);
    assert(instructions[2].lhs_slot == 0u && instructions[2].rhs_slot == 1u);
    assert(instructions[2].destination_slot == 2u);
    assert(instructions[2].source_span_id == 3u);

    instructions[2].lhs_slot = 99u;
    assert(!reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(error.status == REAPER_MACHINE_IR_X64_INVALID_OPERAND);
    instructions[2].lhs_slot = 0u;
    assert(reaper_machine_ir_x64_verify(&machine_ir, &error));

    instructions[2].value_kind = REAPER_MACHINE_IR_X64_VALUE_U32;
    assert(!reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(error.status == REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE);
    instructions[2].value_kind = REAPER_MACHINE_IR_X64_VALUE_I64;

    instructions[1].value_id = instructions[0].value_id;
    assert(!reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(error.status == REAPER_MACHINE_IR_X64_INVALID_ARGUMENT);
    instructions[1].value_id = 1u;

    machine_ir.return_slot = 1u;
    assert(!reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(error.status == REAPER_MACHINE_IR_X64_INVALID_OPERAND);
    machine_ir.return_slot = 2u;
    assert(reaper_machine_ir_x64_verify(&machine_ir, &error));

    instructions[0].source_span_id = 99u;
    assert(!reaper_machine_ir_x64_verify(&machine_ir, &error));
    assert(error.status == REAPER_MACHINE_IR_X64_INVALID_PROVENANCE);
    instructions[0].source_span_id = 3u;
    assert(reaper_machine_ir_x64_verify(&machine_ir, &error));

    module.target_triple = "aarch64-unknown-linux-gnu";
    assert(reaper_machine_ir_x64_lower_typed_ir(
        &module, instructions, 3u, &machine_ir, &error
    ) == REAPER_MACHINE_IR_X64_TARGET_MISMATCH);

    assert(reaper_machine_ir_x64_lower_typed_ir(
        &module, instructions, 3u, &machine_ir, NULL
    ) == REAPER_MACHINE_IR_X64_TARGET_MISMATCH);
}

static void test_direct_typed_ir_to_elf_object(void) {
    ReaperTypedIrModule module = make_i64_module();
    ReaperElf64Buffer first = {0};
    ReaperElf64Buffer second = {0};
    ReaperNativeX64Report report;
    ReaperNativeX64Error error;

    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &first, &report, &error
    ) == REAPER_NATIVE_X64_OK);
    assert(error.status == REAPER_NATIVE_X64_OK);
    assert(report.version == REAPER_NATIVE_X64_BACKEND_VERSION);
    assert(report.value_count == 3u);
    assert(report.stack_slot_count == 3u);
    assert(report.checked_failure_edges == 2u); /* null result + signed overflow */
    assert(report.machine_code_bytes > 0u);
    assert(report.object_bytes == first.size);
    assert(strcmp(report.target_triple, "x86_64-unknown-linux-gnu") == 0);
    assert(strcmp(report.abi, "sysv-amd64-native-entry-v1") == 0);
    assert(strcmp(report.object_format, "elf64-et-rel") == 0);
    assert_elf64_relocatable(&first);
    write_fixture("add-i64.o", &first);

    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &second, NULL, &error
    ) == REAPER_NATIVE_X64_OK);
    assert(second.size == first.size);
    assert(memcmp(second.data, first.data, first.size) == 0);

    reaper_elf64_buffer_destroy(&second);
    reaper_elf64_buffer_destroy(&first);
}

static void test_unsigned_typed_operations_emit_checked_code(void) {
    static const ReaperTypedIrValue values_u32[] = {
        {0u, 10u, 3u, REAPER_TIR_OP_CONST_U32,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 120, 3u},
        {1u, 10u, 3u, REAPER_TIR_OP_CONST_U32,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 24, 3u},
        {2u, 10u, 3u, REAPER_TIR_OP_MUL_U32, 0u, 1u, 0, 3u},
        {3u, 10u, 3u, REAPER_TIR_OP_CONST_U32,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 48, 3u},
        {4u, 10u, 3u, REAPER_TIR_OP_DIV_U32, 2u, 3u, 0, 3u}
    };
    static const ReaperTypedIrBlock blocks_u32[] = {
        {10u, 9u, 0u, 5u, REAPER_TIR_TERM_RETURN, 4u,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u}
    };
    static const ReaperTypedIrFunction functions_u32[] = {
        {9u, "main", 3u, 0u, 0u, 0u, 1u, 10u, 3u}
    };
    ReaperTypedIrModule module = make_i64_module();
    ReaperElf64Buffer object = {0};
    ReaperNativeX64Report report;
    ReaperNativeX64Error error;

    module.values = values_u32;
    module.value_count = sizeof values_u32 / sizeof values_u32[0];
    module.blocks = blocks_u32;
    module.block_count = 1u;
    module.functions = functions_u32;
    module.function_count = 1u;

    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &object, &report, &error
    ) == REAPER_NATIVE_X64_OK);
    assert(report.value_count == 5u);
    assert(report.checked_failure_edges >= 4u); /* null result + multiply overflow + divide by zero */
    assert_elf64_relocatable(&object);
    write_fixture("u32-mul-div.o", &object);
    reaper_elf64_buffer_destroy(&object);
}

static void test_unsupported_and_malformed_inputs_fail_closed(void) {
    ReaperTypedIrModule module = make_i64_module();
    ReaperElf64Buffer output = {0};
    ReaperNativeX64Error error;

    module.target_triple = "aarch64-unknown-linux-gnu";
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &output, NULL, &error
    ) == REAPER_NATIVE_X64_TARGET_MISMATCH);
    assert(output.data == NULL && output.size == 0u);

    module = make_i64_module();
    i64_values[2].lhs = 99u;
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &output, NULL, &error
    ) == REAPER_NATIVE_X64_VERIFICATION_FAILED);
    assert(output.data == NULL && output.size == 0u);
    i64_values[2].lhs = 0u;

    module = make_i64_module();
    {
        static const ReaperTypedIrParameter parameters[] = {
            {9u, "input", 1u, 3u}
        };
        module.parameters = parameters;
        module.parameter_count = 1u;
        i64_functions[0].parameter_count = 1u;
        assert(reaper_typed_ir_verify(&module, NULL));
        assert(reaper_backend_x86_64_sysv_elf64_emit(
            &module, &output, NULL, &error
        ) == REAPER_NATIVE_X64_UNSUPPORTED_SHAPE);
        assert(output.data == NULL && output.size == 0u);
        i64_functions[0].parameter_count = 0u;
    }
}

static void test_checked_failure_objects(void) {
    static const ReaperTypedIrValue overflow_values[] = {
        {0u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, INT64_MAX, 3u},
        {1u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 1, 3u},
        {2u, 10u, 1u, REAPER_TIR_OP_ADD_I64, 0u, 1u, 0, 3u}
    };
    static const ReaperTypedIrBlock overflow_blocks[] = {
        {10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u}
    };
    static const ReaperTypedIrFunction overflow_functions[] = {
        {9u, "main", 1u, 0u, 0u, 0u, 1u, 10u, 3u}
    };
    static const ReaperTypedIrValue divzero_values[] = {
        {0u, 10u, 3u, REAPER_TIR_OP_CONST_U32,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 7, 3u},
        {1u, 10u, 3u, REAPER_TIR_OP_CONST_U32,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 0, 3u},
        {2u, 10u, 3u, REAPER_TIR_OP_DIV_U32, 0u, 1u, 0, 3u}
    };
    static const ReaperTypedIrBlock divzero_blocks[] = {
        {10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
         REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u}
    };
    static const ReaperTypedIrFunction divzero_functions[] = {
        {9u, "main", 3u, 0u, 0u, 0u, 1u, 10u, 3u}
    };
    ReaperTypedIrModule module = make_i64_module();
    ReaperElf64Buffer object = {0};
    ReaperNativeX64Error error;

    module.values = overflow_values;
    module.value_count = sizeof overflow_values / sizeof overflow_values[0];
    module.blocks = overflow_blocks;
    module.block_count = 1u;
    module.functions = overflow_functions;
    module.function_count = 1u;
    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &object, NULL, &error
    ) == REAPER_NATIVE_X64_OK);
    write_fixture("i64-overflow.o", &object);
    reaper_elf64_buffer_destroy(&object);

    module = make_i64_module();
    module.values = divzero_values;
    module.value_count = sizeof divzero_values / sizeof divzero_values[0];
    module.blocks = divzero_blocks;
    module.block_count = 1u;
    module.functions = divzero_functions;
    module.function_count = 1u;
    assert(reaper_typed_ir_verify(&module, NULL));
    assert(reaper_backend_x86_64_sysv_elf64_emit(
        &module, &object, NULL, &error
    ) == REAPER_NATIVE_X64_OK);
    write_fixture("u32-div-zero.o", &object);
    reaper_elf64_buffer_destroy(&object);
}

static void test_five_domain_profiles_emit_native_objects(void) {
    static const char *const source_names[] = {
        "domains/product_ai_data_canary.rpr",
        "domains/cloud_backend_canary.rpr",
        "domains/fullstack_devtools_canary.rpr",
        "domains/systems_security_canary.rpr",
        "domains/enterprise_fintech_canary.rpr"
    };
    static const char *const object_names[] = {
        "product-ai-data.o",
        "cloud-backend.o",
        "fullstack-devtools.o",
        "systems-security.o",
        "enterprise-fintech.o"
    };
    static const int64_t operands[][2] = {
        {19, 23},
        {128, 128},
        {31, 42},
        {2048, 2048},
        {40000, 60000}
    };
    static const unsigned char source_text[] = "domain native codegen canary";

    for (size_t index = 0u; index < sizeof object_names / sizeof object_names[0]; ++index) {
        ReaperSourceFile source = {
            7u, source_names[index], source_text, sizeof source_text - 1u, 1u
        };
        ReaperSpan span = {
            3u, 7u, 0u, sizeof source_text - 1u,
            1u, 1u, 1u, (uint32_t)sizeof source_text
        };
        ReaperSourceMap source_map = {&source, 1u, &span, 1u};
        ReaperTypedIrValue values[] = {
            {0u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
             REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, operands[index][0], 3u},
            {1u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
             REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, operands[index][1], 3u},
            {2u, 10u, 1u, REAPER_TIR_OP_ADD_I64, 0u, 1u, 0, 3u}
        };
        ReaperTypedIrBlock blocks[] = {
            {10u, 9u, 0u, 3u, REAPER_TIR_TERM_RETURN, 2u,
             REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u}
        };
        ReaperTypedIrFunction functions[] = {
            {9u, "main", 1u, 0u, 0u, 0u, 1u, 10u, 3u}
        };
        ReaperTypedIrModule module = make_i64_module();
        ReaperElf64Buffer object = {0};
        ReaperNativeX64Report report;
        ReaperNativeX64Error error;

        module.source_map = source_map;
        module.values = values;
        module.value_count = sizeof values / sizeof values[0];
        module.blocks = blocks;
        module.block_count = sizeof blocks / sizeof blocks[0];
        module.functions = functions;
        module.function_count = sizeof functions / sizeof functions[0];

        assert(reaper_typed_ir_verify(&module, NULL));
        assert(reaper_backend_x86_64_sysv_elf64_emit(
            &module, &object, &report, &error
        ) == REAPER_NATIVE_X64_OK);
        assert(report.machine_code_bytes > 0u);
        assert(report.object_bytes == object.size);
        assert_elf64_relocatable(&object);
        write_fixture(object_names[index], &object);
        reaper_elf64_buffer_destroy(&object);
    }
}

int main(void) {
    test_typed_ir_lowers_to_verified_machine_ir();
    test_direct_typed_ir_to_elf_object();
    test_unsigned_typed_operations_emit_checked_code();
    test_unsupported_and_malformed_inputs_fail_closed();
    test_checked_failure_objects();
    test_five_domain_profiles_emit_native_objects();
    puts("native x86-64 Machine IR / Typed IR ELF backend tests: 6 groups passed");
    return 0;
}
