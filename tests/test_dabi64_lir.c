#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/dabi64_lir.h"
#include "reaper/hir.h"
#include "reaper/lexer.h"
#include "reaper/lir.h"
#include "reaper/mir.h"
#include "reaper/ast.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct TestOutput {
    uint8_t bytes[2048];
    uint64_t length;
    uint64_t max_write;
    int fail;
} TestOutput;

static int32_t test_write(
    void *context,
    int64_t descriptor,
    const uint8_t *bytes,
    uint64_t length,
    uint64_t *written
) {
    TestOutput *output = (TestOutput *)context;
    uint64_t count;
    if (output == NULL || written == NULL || descriptor != 1 ||
        output->fail != 0 || (length != 0U && bytes == NULL))
        return -1;
    count = output->max_write != 0U && length > output->max_write
        ? output->max_write : length;
    if (output->length > sizeof output->bytes ||
        count > sizeof output->bytes - output->length)
        return -1;
    if (count != 0U) {
        memcpy(output->bytes + (size_t)output->length, bytes, (size_t)count);
    }
    output->length += count;
    *written = count;
    return 0;
}

static const char *complete_program =
    "craft double(value) {\n"
    "    yield value * 2\n"
    "}\n"
    "craft bigger_than_two(value) {\n"
    "    yield value > 2\n"
    "}\n"
    "craft add(left, right) {\n"
    "    yield left + right\n"
    "}\n"
    "craft nonzero(value) {\n"
    "    yield value\n"
    "}\n"
    "make values := range(1, 6)\n"
    "make mapped := values :: map(double)\n"
    "make kept := mapped :: keep(bigger_than_two)\n"
    "make total := kept :: fold(0, add)\n"
    "emit total\n"
    "emit kept == [4, 6, 8, 10]\n"
    "emit text(kept)\n"
    "emit first(kept)\n"
    "emit sum(kept)\n"
    "emit size(rest([]))\n"
    "emit size(push(kept, 12))\n"
    "emit size(concat(kept, [12]))\n"
    "emit size(extend(kept, [12]))\n"
    "make truthy := values :: keep(nonzero)\n"
    "emit size(truthy)\n"
    "emit text([true, nothing, \"x\"])\n"
    "make labels := [\"red\", \"blue\"]\n"
    "each label in labels {\n"
    "    emit label\n"
    "}\n"
    "make word := \"Aé🙂\"\n"
    "emit size(word)\n"
    "emit word[1]\n"
    "emit \"text=\" ++ text(size(word))\n"
    "when total == 28 {\n"
    "    emit \"OK\"\n"
    "} otherwise {\n"
    "    emit \"BAD\"\n"
    "}\n";

typedef struct CompiledProgram {
    ReaperTokenArray tokens;
    ReaperAst ast;
    ReaperHirModule hir;
    ReaperMirModule mir;
    ReaperLirModule lir;
    ReaperDabiLirProgram program;
} CompiledProgram;

static void compile_complete_program(
    const char *source,
    CompiledProgram *compiled
) {
    ReaperLexError lex_error = {{0}, 0U, 0U};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    ReaperHirError hir_error = {0U, {0}};
    ReaperMirError mir_error = {0U, {0}};
    ReaperLirError lir_error = {0U, {0}};
    ReaperDabiLirError dabi_error = {0U, 0U, REAPER_DABI_OK, {0}};

    memset(compiled, 0, sizeof *compiled);
    assert(reaper_lex(source, &compiled->tokens, &lex_error));
    assert(reaper_parse_program(&compiled->tokens, &compiled->ast, &parse_error));
    assert(reaper_hir_build(&compiled->ast, &compiled->hir, &hir_error));
    assert(reaper_mir_build(&compiled->hir, &compiled->mir, &mir_error));
    assert(reaper_mir_verify(&compiled->mir, &mir_error));
    assert(reaper_lir_build(&compiled->hir, &compiled->mir,
                            &compiled->lir, &lir_error));
    assert(reaper_lir_verify(&compiled->lir, &lir_error));
    assert(reaper_dabi_lower_lir(&compiled->lir,
        REAPER_DABI_LIR_DEFAULT_STEP_LIMIT,
        REAPER_DABI_LIR_DEFAULT_CALL_DEPTH,
        &compiled->program, &dabi_error) == REAPER_DABI_OK);
    assert(reaper_dabi_lir_program_verify(&compiled->program,
                                         &dabi_error) == REAPER_DABI_OK);
}

static void free_complete_program(CompiledProgram *compiled) {
    reaper_dabi_lir_program_free(&compiled->program);
    reaper_lir_free(&compiled->lir);
    reaper_mir_free(&compiled->mir);
    reaper_hir_free(&compiled->hir);
    reaper_ast_free(&compiled->ast);
    reaper_tokens_free(&compiled->tokens);
}

static ReaperDabiRuntime make_runtime(TestOutput *output) {
    ReaperDabiRuntime runtime;
    const ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        output,
        test_write,
        NULL,
        NULL,
        NULL
    };
    assert(reaper_dabi_runtime_init(&runtime, &host, NULL) == REAPER_DABI_OK);
    return runtime;
}

static void assert_runtime_empty(ReaperDabiRuntime *runtime) {
    assert(runtime->live_objects == 0U);
    assert(runtime->live_frames == 0U);
    assert(runtime->allocated_bytes == 0U);
}

static void test_functions_pipelines_strings_and_control_flow(void) {
    static const char expected[] =
        "28\ntrue\n[4, 6, 8, 10]\n4\n28\n0\n5\n5\n5\n5\n[true, nothing, x]\nred\nblue\n3\né\ntext=3\nOK\n";
    CompiledProgram compiled;
    TestOutput output = {{0}, 0U, 3U, 0};
    ReaperDabiRuntime runtime = make_runtime(&output);
    ReaperDabiValue result = reaper_dabi_unit();
    ReaperDabiLirError error = {0U, 0U, REAPER_DABI_OK, {0}};

    compile_complete_program(complete_program, &compiled);
    assert(reaper_dabi_lir_program_execute(&runtime, &compiled.program,
        &result, &error) == REAPER_DABI_OK);
    assert(result.tag == REAPER_DABI_TAG_UNIT);
    assert(output.length == sizeof expected - 1U);
    assert(memcmp(output.bytes, expected, sizeof expected - 1U) == 0);
    reaper_dabi_value_drop(&runtime, &result);
    assert_runtime_empty(&runtime);

    output.length = 0U;
    output.fail = 1;
    assert(reaper_dabi_lir_program_execute(&runtime, &compiled.program,
        &result, &error) == REAPER_DABI_IO_ERROR);
    assert_runtime_empty(&runtime);
    reaper_dabi_value_drop(&runtime, &result);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
    free_complete_program(&compiled);
}

static void test_checked_arithmetic_releases_callee_frames(void) {
    static const char source[] =
        "craft overflow(value) {\n"
        "    yield value + 1\n"
        "}\n"
        "emit overflow(9223372036854775807)\n";
    CompiledProgram compiled;
    TestOutput output = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime = make_runtime(&output);
    ReaperDabiValue result = reaper_dabi_unit();
    ReaperDabiLirError error = {0U, 0U, REAPER_DABI_OK, {0}};

    compile_complete_program(source, &compiled);
    assert(reaper_dabi_lir_program_execute(&runtime, &compiled.program,
        &result, &error) == REAPER_DABI_RANGE_ERROR);
    assert_runtime_empty(&runtime);
    reaper_dabi_value_drop(&runtime, &result);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
    free_complete_program(&compiled);
}

static void test_verifier_rejects_cross_function_branch(void) {
    CompiledProgram compiled;
    ReaperDabiLirInstruction *branch = NULL;
    uint64_t saved_target;
    ReaperDabiLirError error = {0U, 0U, REAPER_DABI_OK, {0}};

    compile_complete_program(complete_program, &compiled);
    for (uint64_t i = 0U; i < compiled.program.instruction_count; ++i) {
        if (compiled.program.instructions[i].opcode == REAPER_DABI_LIR_BRANCH) {
            branch = &compiled.program.instructions[i];
            break;
        }
    }
    assert(branch != NULL);
    saved_target = branch->target_true;
    branch->target_true = compiled.program.instruction_count;
    assert(reaper_dabi_lir_program_verify(&compiled.program, &error) ==
           REAPER_DABI_RANGE_ERROR);
    branch->target_true = saved_target;
    assert(reaper_dabi_lir_program_verify(&compiled.program, &error) ==
           REAPER_DABI_OK);
    free_complete_program(&compiled);
}

static void test_call_depth_is_bounded_and_cleaned(void) {
    CompiledProgram compiled;
    TestOutput output = {{0}, 0U, 0U, 0};
    ReaperDabiRuntime runtime = make_runtime(&output);
    ReaperDabiValue result = reaper_dabi_unit();
    ReaperDabiLirError error = {0U, 0U, REAPER_DABI_OK, {0}};

    compile_complete_program(complete_program, &compiled);
    compiled.program.call_depth_limit = 2U;
    assert(reaper_dabi_lir_program_verify(&compiled.program, &error) ==
           REAPER_DABI_OK);
    assert(reaper_dabi_lir_program_execute(&runtime, &compiled.program,
        &result, &error) == REAPER_DABI_RANGE_ERROR);
    assert_runtime_empty(&runtime);
    reaper_dabi_value_drop(&runtime, &result);
    assert(reaper_dabi_runtime_destroy(&runtime) == REAPER_DABI_OK);
    free_complete_program(&compiled);
}

int main(void) {
    test_functions_pipelines_strings_and_control_flow();
    test_checked_arithmetic_releases_callee_frames();
    test_verifier_rejects_cross_function_branch();
    test_call_depth_is_bounded_and_cleaned();
    puts("DABI64 LIR module tests: 4 groups passed");
    return 0;
}
