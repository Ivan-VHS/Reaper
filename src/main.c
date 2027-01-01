#include "reaper/ast.h"
#include "reaper/hir.h"
#include "reaper/mir.h"
#include "reaper/lir.h"
#include "reaper/codegen_dak_lir.h"
#include "reaper/dabi64_program.h"
#include "reaper/dabi64_lir.h"
#include "reaper/evolution.h"
#include "reaper/frameworks.h"
#include "reaper/token_catalog.h"
#include "reaper/capability_suite.h"
#include "reaper/lower.h"
#include "reaper/optimizer.h"
#include "reaper/ir.h"
#include "reaper/source_extension.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_VERSION "0.2.0-dev"

static char *read_file(const char *path) {
    FILE *f=fopen(path,"rb"); if(!f)return NULL;
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}
    long n=ftell(f); if(n<0||fseek(f,0,SEEK_SET)!=0){fclose(f);return NULL;}
    char *b=malloc((size_t)n+1U); if(!b){fclose(f);return NULL;}
    size_t got=fread(b,1U,(size_t)n,f);
    if(got!=(size_t)n||ferror(f)){free(b);fclose(f);return NULL;}
    b[got]='\0'; fclose(f); return b;
}
static int eval_i64_file(const char *path, const ReaperTokenArray *tokens) {
    ReaperAst ast;
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperIrError ir_error = {0u, {0}};
    if (!reaper_parse_expression(tokens, &ast, &parse_error)) {
        fprintf(stderr, "%s:%zu:%zu: parser error: %s\n",
                path, parse_error.line, parse_error.column, parse_error.message);
        return 1;
    }
    if (ast.length == SIZE_MAX ||
        ast.length + 1u > SIZE_MAX / sizeof(ReaperIrNode)) {
        reaper_ast_free(&ast);
        fprintf(stderr, "reaper-c: expression exceeds native IR capacity\n");
        return 1;
    }
    const size_t capacity = ast.length + 1u;
    ReaperIrNode *ir = calloc(capacity, sizeof *ir);
    ReaperIrNode *optimized = calloc(capacity, sizeof *optimized);
    int64_t *values = calloc(capacity, sizeof *values);
    if (ir == NULL || optimized == NULL || values == NULL) {
        free(ir); free(optimized); free(values);
        reaper_ast_free(&ast);
        fprintf(stderr, "reaper-c: unable to allocate expression workspace\n");
        return 1;
    }
    size_t ir_length = 0u, optimized_length = 0u;
    int result_code = 1;
    if (!reaper_lower_ast_to_ir(&ast, ir, capacity, &ir_length, &ir_error)) {
        fprintf(stderr, "%s: IR lowering error at node %zu: %s\n",
                path, ir_error.node_index, ir_error.message);
        goto cleanup;
    }
    ReaperIrModule module = { ir, ir_length };
    ReaperOptimizationReport report;
    if (!reaper_ir_optimize_fixed_point(&module, optimized, capacity,
            &optimized_length, REAPER_OPTIMIZER_MAX_ITERATIONS,
            &report, &ir_error)) {
        fprintf(stderr, "%s: optimization error at node %zu: %s\n",
                path, ir_error.node_index, ir_error.message);
        goto cleanup;
    }
    ReaperIrModule optimized_module = { optimized, optimized_length };
    int64_t value = 0;
    if (!reaper_ir_execute_i64(&optimized_module, values, capacity,
            &value, &ir_error)) {
        fprintf(stderr, "%s: execution error at node %zu: %s\n",
                path, ir_error.node_index, ir_error.message);
        goto cleanup;
    }
    printf("%" PRId64 "\n", value);
    result_code = 0;
cleanup:
    free(ir); free(optimized); free(values);
    reaper_ast_free(&ast);
    return result_code;
}

static int32_t native_stdout_write(
    void *context,
    int64_t descriptor,
    const uint8_t *bytes,
    uint64_t length,
    uint64_t *written
) {
    size_t count;
    (void)context;
    if (descriptor != 1 || written == NULL ||
        (length != 0U && bytes == NULL) || length > SIZE_MAX)
        return -1;
    count = fwrite(bytes, 1U, (size_t)length, stdout);
    *written = (uint64_t)count;
    return ferror(stdout) ? -1 : 0;
}

static int run_dabi64_file(const char *path, const ReaperTokenArray *tokens) {
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    ReaperIrError ir_error = {0U, {0}};
    ReaperDabiInstruction *instructions = NULL;
    ReaperIrNode *ir = NULL;
    ReaperIrNode *optimized = NULL;
    size_t capacity;
    size_t ir_length = 0U;
    size_t optimized_length = 0U;
    ReaperDabiProgram program = {0};
    ReaperDabiProgramError program_error = {0U, REAPER_DABI_OK, {0}};
    ReaperDabiRuntime runtime = {0};
    ReaperDabiValue result = reaper_dabi_unit();
    const ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        NULL,
        native_stdout_write,
        NULL,
        NULL,
        NULL
    };
    int runtime_initialized = 0;
    int result_code = 1;

    if (!reaper_parse_expression(tokens, &ast, &parse_error)) {
        fprintf(stderr, "%s:%zu:%zu: parser error: %s\n",
            path, parse_error.line, parse_error.column, parse_error.message);
        return 1;
    }
    if (ast.length == SIZE_MAX ||
        ast.length + 1U > SIZE_MAX / sizeof(ReaperIrNode) ||
        ast.length + 1U > SIZE_MAX / sizeof(ReaperDabiInstruction)) {
        fprintf(stderr, "reaper-c: expression exceeds DABI64 workspace limits\n");
        goto cleanup;
    }

    capacity = ast.length + 1U;
    ir = calloc(capacity, sizeof *ir);
    optimized = calloc(capacity, sizeof *optimized);
    instructions = calloc(capacity, sizeof *instructions);
    if (ir == NULL || optimized == NULL ||
        instructions == NULL) {
        fprintf(stderr, "reaper-c: unable to allocate DABI64 workspaces\n");
        goto cleanup;
    }

    if (!reaper_lower_ast_to_ir(&ast, ir, capacity, &ir_length, &ir_error)) {
        fprintf(stderr, "%s: IR lowering error at node %zu: %s\n",
            path, ir_error.node_index, ir_error.message);
        goto cleanup;
    }
    {
        const ReaperIrModule module = {ir, ir_length};
        ReaperOptimizationReport report;
        if (!reaper_ir_optimize_fixed_point(&module, optimized, capacity,
                &optimized_length, REAPER_OPTIMIZER_MAX_ITERATIONS,
                &report, &ir_error)) {
            fprintf(stderr, "%s: optimization error at node %zu: %s\n",
                path, ir_error.node_index, ir_error.message);
            goto cleanup;
        }
    }
    {
        const ReaperIrModule module = {optimized, optimized_length};
        ReaperDabiStatus status = reaper_dabi_lower_ir(&module,
            instructions, (uint64_t)capacity, UINT64_C(1000000),
            &program, &program_error);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 lowering error at instruction %" PRIu64
                ": %s\n", path, program_error.instruction_index,
                program_error.message);
            goto cleanup;
        }
    }
    {
        ReaperDabiStatus status = reaper_dabi_runtime_init(&runtime, &host, NULL);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 runtime initialization failed: %s\n",
                path, reaper_dabi_status_name(status));
            goto cleanup;
        }
        runtime_initialized = 1;
        status = reaper_dabi_program_execute(&runtime, &program,
            &result, &program_error);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 runtime error at instruction %" PRIu64
                ": %s\n", path, program_error.instruction_index,
                program_error.message);
            goto cleanup;
        }
    }
    if (result.tag != REAPER_DABI_TAG_I64) {
        fprintf(stderr, "%s: DABI64 expression did not return i64\n", path);
        goto cleanup;
    }
    printf("%" PRId64 "\n", result.payload.i64);
    result_code = 0;

cleanup:
    free(instructions);
    free(optimized);
    free(ir);
    reaper_ast_free(&ast);
    if (runtime_initialized) {
        reaper_dabi_value_drop(&runtime, &result);
        {
            ReaperDabiStatus status = reaper_dabi_runtime_destroy(&runtime);
            if (status != REAPER_DABI_OK) {
                fprintf(stderr, "%s: DABI64 runtime cleanup failed: %s\n",
                    path, reaper_dabi_status_name(status));
                result_code = 1;
            }
        }
    }
    return result_code;
}


static int check_native_program(
    const ReaperTokenArray *tokens,
    const char *source_path
) {
    ReaperAst ast = {0};
    ReaperHirModule hir = {0};
    ReaperMirModule mir = {0};
    ReaperLirModule lir = {0};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    ReaperHirError hir_error = {0U, {0}};
    ReaperMirError mir_error = {0U, {0}};
    ReaperLirError lir_error = {0U, {0}};
    int result = 1;

    if (tokens == NULL || source_path == NULL || source_path[0] == '\0') {
        fputs("reaper-c: source tokens and a source path are required\n", stderr);
        return 2;
    }

    if (!reaper_parse_program(tokens, &ast, &parse_error)) {
        fprintf(stderr, "%s:%zu:%zu: native parser error: %s\n",
            source_path, parse_error.line, parse_error.column,
            parse_error.message);
        goto cleanup;
    }
    if (!reaper_hir_build(&ast, &hir, &hir_error)) {
        fprintf(stderr, "%s: native HIR error at node %zu: %s\n",
            source_path, hir_error.node_index, hir_error.message);
        goto cleanup;
    }
    if (!reaper_mir_build(&hir, &mir, &mir_error)) {
        fprintf(stderr, "%s: native MIR error at node %zu: %s\n",
            source_path, mir_error.node_index, mir_error.message);
        goto cleanup;
    }
    if (!reaper_mir_verify(&mir, &mir_error)) {
        fprintf(stderr, "%s: native MIR verification error at node %zu: %s\n",
            source_path, mir_error.node_index, mir_error.message);
        goto cleanup;
    }
    if (!reaper_lir_build(&hir, &mir, &lir, &lir_error)) {
        fprintf(stderr, "%s: native LIR error at node %zu: %s\n",
            source_path, lir_error.node_index, lir_error.message);
        goto cleanup;
    }
    if (!reaper_lir_verify(&lir, &lir_error)) {
        fprintf(stderr, "%s: native LIR verification error at node %zu: %s\n",
            source_path, lir_error.node_index, lir_error.message);
        goto cleanup;
    }

    printf(
        "REAPER_NATIVE_PROGRAM_CHECK:PASS ast=%zu hir=%zu mir_functions=%zu "
        "mir_blocks=%zu lir_functions=%zu lir_instructions=%zu\n",
        ast.length, hir.node_count, mir.function_count, mir.block_count,
        lir.function_count, lir.instruction_count
    );
    result = 0;

cleanup:
    reaper_lir_free(&lir);
    reaper_mir_free(&mir);
    reaper_hir_free(&hir);
    reaper_ast_free(&ast);
    return result;
}

static int run_dabi64_lir_file(
    const char *path,
    const ReaperTokenArray *tokens
) {
    ReaperAst ast = {0};
    ReaperHirModule hir = {0};
    ReaperMirModule mir = {0};
    ReaperLirModule lir = {0};
    ReaperDabiLirProgram program = {0};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    ReaperHirError hir_error = {0U, {0}};
    ReaperMirError mir_error = {0U, {0}};
    ReaperLirError lir_error = {0U, {0}};
    ReaperDabiLirError dabi_error = {0U, 0U, REAPER_DABI_OK, {0}};
    ReaperDabiRuntime runtime = {0};
    ReaperDabiValue result = reaper_dabi_unit();
    const ReaperDabiHostV1 host = {
        REAPER_DABI64_VERSION,
        (uint32_t)sizeof(ReaperDabiHostV1),
        NULL,
        native_stdout_write,
        NULL,
        NULL,
        NULL
    };
    int runtime_initialized = 0;
    int result_code = 1;

    if (!reaper_parse_program(tokens, &ast, &parse_error)) {
        fprintf(stderr, "%s:%zu:%zu: program parser error: %s\n",
            path, parse_error.line, parse_error.column, parse_error.message);
        goto cleanup;
    }
    if (!reaper_hir_build(&ast, &hir, &hir_error)) {
        fprintf(stderr, "%s: HIR error at node %zu: %s\n",
            path, hir_error.node_index, hir_error.message);
        goto cleanup;
    }
    if (!reaper_mir_build(&hir, &mir, &mir_error) ||
        !reaper_mir_verify(&mir, &mir_error)) {
        fprintf(stderr, "%s: MIR verification error at node %zu: %s\n",
            path, mir_error.node_index, mir_error.message);
        goto cleanup;
    }
    if (!reaper_lir_build(&hir, &mir, &lir, &lir_error) ||
        !reaper_lir_verify(&lir, &lir_error)) {
        fprintf(stderr, "%s: LIR verification error at node %zu: %s\n",
            path, lir_error.node_index, lir_error.message);
        goto cleanup;
    }

    {
        ReaperDabiStatus status = reaper_dabi_lower_lir(
            &lir, REAPER_DABI_LIR_DEFAULT_STEP_LIMIT,
            REAPER_DABI_LIR_DEFAULT_CALL_DEPTH, &program, &dabi_error);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 LIR lowering error at instruction %" PRIu64
                " in function %" PRIu32 ": %s\n",
                path, dabi_error.instruction_index, dabi_error.function_id,
                dabi_error.message);
            goto cleanup;
        }
    }
    {
        ReaperDabiStatus status = reaper_dabi_runtime_init(&runtime, &host, NULL);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 runtime initialization failed: %s\n",
                path, reaper_dabi_status_name(status));
            goto cleanup;
        }
        runtime_initialized = 1;
        status = reaper_dabi_lir_program_execute(
            &runtime, &program, &result, &dabi_error);
        if (status != REAPER_DABI_OK) {
            fprintf(stderr, "%s: DABI64 execution error at instruction %" PRIu64
                " in function %" PRIu32 ": %s\n",
                path, dabi_error.instruction_index, dabi_error.function_id,
                dabi_error.message);
            goto cleanup;
        }
    }
    result_code = 0;

cleanup:
    if (runtime_initialized) {
        reaper_dabi_value_drop(&runtime, &result);
        {
            ReaperDabiStatus status = reaper_dabi_runtime_destroy(&runtime);
            if (status != REAPER_DABI_OK) {
                fprintf(stderr, "%s: DABI64 runtime cleanup failed: %s\n",
                    path, reaper_dabi_status_name(status));
                result_code = 1;
            }
        }
    }
    reaper_dabi_lir_program_free(&program);
    reaper_lir_free(&lir);
    reaper_mir_free(&mir);
    reaper_hir_free(&hir);
    reaper_ast_free(&ast);
    return result_code;
}

static int emit_freestanding_stage0_adapter(
    FILE *output,
    ReaperCodegenError *error
) {
    static const char assembly[] =
        ".section .text.reaper_adapter,\"ax\",@progbits\n"
        ".globl reaper_kernel_stage0\n"
        ".type reaper_kernel_stage0, @function\n"
        "reaper_kernel_stage0:\n"
        "    pushq %rbp\n"
        "    movq %rsp, %rbp\n"
        "    subq $64, %rsp\n"
        "    movq $0, -64(%rbp)\n"
        "    movq $0, -56(%rbp)\n"
        "    movq $0, -48(%rbp)\n"
        "    movq $0, -40(%rbp)\n"
        "    movq $0, -32(%rbp)\n"
        "    movq $0, -24(%rbp)\n"
        "    movq $0, -16(%rbp)\n"
        "    movl $0x49424144, -64(%rbp)\n"
        "    movw $1, -60(%rbp)\n"
        "    movl $48, -56(%rbp)\n"
        "    leaq -64(%rbp), %r10\n"
        "    leaq -16(%rbp), %r11\n"
        "    call dak_program\n"
        "    testl %eax, %eax\n"
        "    jne .Lreaper_kernel_stage0_failed\n"
        "    cmpl $1, -8(%rbp)\n"
        "    jne .Lreaper_kernel_stage0_failed\n"
        "    xorl %eax, %eax\n"
        "    leave\n"
        "    ret\n"
        ".Lreaper_kernel_stage0_failed:\n"
        "    movl $1, %eax\n"
        "    leave\n"
        "    ret\n"
        ".size reaper_kernel_stage0, .-reaper_kernel_stage0\n";

    if (fwrite(assembly, 1U, sizeof assembly - 1U, output) !=
        sizeof assembly - 1U) {
        if (error != NULL) {
            error->node_index = 0U;
            (void)snprintf(error->message, sizeof error->message,
                           "%s", "failed to write freestanding DABI64 adapter");
        }
        return 0;
    }
    return 1;
}

static int emit_native_assembly(
    const ReaperTokenArray *tokens,
    const char *source_path,
    FILE *output,
    const char *target
) {
    ReaperAst ast = {0};
    ReaperHirModule hir = {0};
    ReaperMirModule mir = {0};
    ReaperLirModule lir = {0};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    ReaperHirError hir_error = {0U, {0}};
    ReaperMirError mir_error = {0U, {0}};
    ReaperLirError lir_error = {0U, {0}};
    ReaperCodegenError codegen_error = {0U, {0}};
    int result = 1;

    if (tokens == NULL || output == NULL || target == NULL) {
        fprintf(stderr, "reaper-c: source tokens, output and target are required\n");
        return 2;
    }
    int freestanding_target =
        strcmp(target, "reaper-freestanding-x86_64-v1") == 0;
    if (!freestanding_target && strcmp(target, "dak-dabi64-v1") != 0) {
        fprintf(stderr, "reaper-c: unsupported native target '%s'\n", target);
        return 2;
    }
    if (!reaper_parse_program(tokens, &ast, &parse_error)) {
        fprintf(stderr, "%s:%zu:%zu: program parser error: %s\n",
            source_path, parse_error.line, parse_error.column, parse_error.message);
        goto cleanup;
    }
    if (!reaper_hir_build(&ast, &hir, &hir_error)) {
        fprintf(stderr, "%s: HIR error at node %zu: %s\n",
            source_path, hir_error.node_index, hir_error.message);
        goto cleanup;
    }
    if (!reaper_mir_build(&hir, &mir, &mir_error)) {
        fprintf(stderr, "%s: MIR error at node %zu: %s\n",
            source_path, mir_error.node_index, mir_error.message);
        goto cleanup;
    }
    if (!reaper_lir_build(&hir, &mir, &lir, &lir_error)) {
        fprintf(stderr, "%s: LIR error at node %zu: %s\n",
            source_path, lir_error.node_index, lir_error.message);
        goto cleanup;
    }
    if (freestanding_target &&
        !emit_freestanding_stage0_adapter(output, &codegen_error)) {
        fprintf(stderr, "%s: freestanding adapter error: %s\\n",
            source_path, codegen_error.message);
        goto cleanup;
    }
    if (freestanding_target &&
        !emit_freestanding_stage0_adapter(output, &codegen_error)) {
        fprintf(stderr, "%s: freestanding adapter error: %s\n",
            source_path, codegen_error.message);
        goto cleanup;
    }
    if (!reaper_codegen_dak_dabi64_lir(&lir, output, &codegen_error)) {
        fprintf(stderr, "%s: DABI64 codegen error at node %zu: %s\n",
            source_path, codegen_error.node_index, codegen_error.message);
        goto cleanup;
    }
    result = 0;

cleanup:
    reaper_lir_free(&lir);
    reaper_mir_free(&mir);
    reaper_hir_free(&hir);
    reaper_ast_free(&ast);
    return result;
}

static void usage(FILE *f) {
    fprintf(f,"Reaper %s — native C17 development runtime\n"
      "Usage: reaper-c [--version] [--evolution-status] [--tokens|--ast-json|--eval-i64|--run-dabi64|--run-dabi64-program|--check-program] <source.rpr>\n"
      "       reaper-c --emit-asm --target dak-dabi64-v1 <source.rpr> [-o output.s]\n"
      "       reaper-c [--capabilities|--capability MODULE]\n"
      "       reaper-c --compose-extension <pair-a> <pair-b>\n"
      "       reaper-c --extension-code <tagged-source.rpr>\n"
      "       reaper-c [--frameworks|--framework NAME]\n"
      "  --version           Show native runtime version\n"
      "  --evolution-status  Show native evolution gates and safety boundary\n"
      "  --frameworks        List the 66 native repository frameworks\n"
      "  --framework NAME   Inspect one framework profile and evidence gates\n"
      "  --tokens            Print lexical tokens\n"
      "  --ast-json          Parse one expression and print deterministic AST JSON\n"
      "  --eval-i64          Evaluate one supported integer/bitwise expression\n"\n      "  --run-dabi64-program Compile and run verified HIR/MIR/LIR without Python\n"
      "  --check-program     Verify complete source through native HIR/MIR/LIR\n"
      "  --emit-asm          Emit scalar DAK DABI64 assembly\n"
      "  --compose-extension Compose two ordered two-letter role codes\n"
      "  --extension-code    Extract the role-code chain from a .rpr filename\n"
      "  --capabilities      List the native capability registry\n"
      "  --capability NAME   Inspect one native capability module\n"
      "  --frameworks        List built-in framework extension profiles\n"
      "  --framework NAME    Inspect a built-in framework extension profile\n",REAPER_VERSION);
}
static void print_framework(const ReaperFrameworkManifest *manifest) {
    printf("%s\t%s\t%u.%u.%u\t%s\n",manifest->id,manifest->name,
           manifest->version.major,manifest->version.minor,manifest->version.patch,
           (manifest->flags & REAPER_FRAMEWORK_DECLARATIVE_ONLY) != 0U
               ? "declarative-only" : "host-extension");
    printf("  %s\n",manifest->description);
    printf("  ABI: %u.%u; required capabilities: 0x%016llx\n",
           manifest->abi_major,manifest->abi_minor,
           (unsigned long long)manifest->required_capabilities);
    for(size_t i=0U;i<manifest->dependency_count;++i) {
        const ReaperFrameworkDependency *dependency=&manifest->dependencies[i];
        printf("  requires: %s >= %u.%u.%u",dependency->id,
               dependency->minimum_version.major,
               dependency->minimum_version.minor,
               dependency->minimum_version.patch);
        if(dependency->maximum_version_exclusive.major != 0U ||
           dependency->maximum_version_exclusive.minor != 0U ||
           dependency->maximum_version_exclusive.patch != 0U)
            printf(" < %u.%u.%u",dependency->maximum_version_exclusive.major,
                   dependency->maximum_version_exclusive.minor,
                   dependency->maximum_version_exclusive.patch);
        putchar('\n');
    }
    for(size_t i=0U;i<manifest->provides_count;++i)
        printf("  provides: %s\n",manifest->provides[i]);
    for(size_t i=0U;i<manifest->extension_point_count;++i)
        printf("  extension-point: %s\n",manifest->extension_points[i]);
}
int main(int argc,char **argv) {
    int dump=0, ast_json=0, eval_i64=0, run_dabi64=0;
    int run_dabi64_program=0, check_program=0, catalog_dump=0;
    int capability_dump=0, extension_code=0, framework_dump=0;
    int emit_assembly=0, target_selected=0;
    const char *compose_first=NULL;
    const char *compose_second=NULL;
    const char *catalog_lookup=NULL;
    const char *capability_lookup=NULL;
    const char *framework_lookup=NULL;
    const char *target=NULL;
    const char *output_path=NULL;
    const char *path=NULL;
    for(int i=1;i<argc;++i) {
        if(strcmp(argv[i],"--version")==0){puts("Reaper " REAPER_VERSION " (C17 native core)");return 0;}
        if(strcmp(argv[i],"--evolution-status")==0){reaper_evolution_print_status();return 0;}
        if(strcmp(argv[i],"--frameworks")==0){framework_dump=1;continue;}
        if(strcmp(argv[i],"--framework")==0){if(i+1>=argc){usage(stderr);return 2;}framework_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--tokens")==0){dump=1;continue;}
        if(strcmp(argv[i],"--ast-json")==0){ast_json=1;continue;}
        if(strcmp(argv[i],"--eval-i64")==0){eval_i64=1;continue;}
        if(strcmp(argv[i],"--run-dabi64")==0){run_dabi64=1;continue;}
        if(strcmp(argv[i],"--run-dabi64-program")==0){run_dabi64_program=1;continue;}
        if(strcmp(argv[i],"--check-program")==0){check_program=1;continue;}
        if(strcmp(argv[i],"--emit-asm")==0){emit_assembly=1;continue;}
        if(strcmp(argv[i],"--target")==0){
            if(i+1>=argc){usage(stderr);return 2;}
            target=argv[++i];target_selected=1;continue;
        }
        if(strcmp(argv[i],"-o")==0){
            if(i+1>=argc){usage(stderr);return 2;}
            output_path=argv[++i];continue;
        }
        if(strcmp(argv[i],"--extension-code")==0){extension_code=1;continue;}
        if(strcmp(argv[i],"--compose-extension")==0){if(i+2>=argc){usage(stderr);return 2;}compose_first=argv[++i];compose_second=argv[++i];continue;}
        if(strcmp(argv[i],"--catalog")==0){catalog_dump=1;continue;}
        if(strcmp(argv[i],"--capabilities")==0){capability_dump=1;continue;}
        if(strcmp(argv[i],"--capability")==0){if(i+1>=argc){usage(stderr);return 2;}capability_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--catalog-token")==0){if(i+1>=argc){usage(stderr);return 2;}catalog_lookup=argv[++i];continue;}
        if(argv[i][0]=='-'){usage(stderr);return 2;}
        if(path){usage(stderr);return 2;} path=argv[i];
    }
    if(compose_first!=NULL||compose_second!=NULL){
        char composed[5];
        ReaperSourceExtensionStatus status;
        if(compose_first==NULL||compose_second==NULL||path||extension_code||dump||ast_json||
           eval_i64||run_dabi64||run_dabi64_program||check_program||emit_assembly||
           catalog_dump||catalog_lookup||capability_dump||capability_lookup||
           framework_dump||framework_lookup){usage(stderr);return 2;}
        status=reaper_source_extension_compose(compose_first,compose_second,composed,sizeof composed);
        if(status!=REAPER_SOURCE_EXTENSION_OK){
            fprintf(stderr,"reaper-c: cannot compose extension codes: %s\n",
                    reaper_source_extension_status_name(status));
            return 1;
        }
        puts(composed);
        return 0;
    }
    if(extension_code){
        char code[REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH+1U];
        size_t code_length=0U;
        ReaperSourceExtensionStatus status;
        if(path==NULL||dump||ast_json||eval_i64||run_dabi64||run_dabi64_program||
           check_program||emit_assembly||catalog_dump||catalog_lookup||
           capability_dump||capability_lookup||framework_dump||framework_lookup){
            usage(stderr);return 2;
        }
        status=reaper_source_extension_extract(path,code,sizeof code,&code_length);
        if(status!=REAPER_SOURCE_EXTENSION_OK){
            fprintf(stderr,"reaper-c: %s: %s\n",path,
                    reaper_source_extension_status_name(status));
            return 1;
        }
        (void)code_length;
        puts(code);
        return 0;
    }
    if(framework_dump||framework_lookup){
        if(path||dump||ast_json||eval_i64||check_program||run_dabi64||emit_assembly||output_path||catalog_dump||catalog_lookup||capability_dump||
           capability_lookup||(framework_dump&&framework_lookup)){usage(stderr);return 2;}
        if(!reaper_framework_catalog_validate()){
            fprintf(stderr,"reaper-c: framework catalogue integrity failure\n");return 1;
        }
        if(framework_lookup){
            const ReaperFrameworkSpec *framework =
                reaper_framework_find(framework_lookup);
            if(framework==NULL){
                fprintf(stderr,"reaper-c: unknown framework %s\n",framework_lookup);
                return 1;
            }
            printf("%s\t%s\t%s\n",framework->id,framework->name,framework->domain);
            printf("focus: %s\n",framework->specialization);
            printf("deliverable: %s\n",framework->deliverable);
            printf("required evidence:");
            for(uint32_t bit=1U;bit<=REAPER_FRAMEWORK_EVIDENCE_ROLLBACK;bit<<=1U){
                if((framework->required_evidence & bit)!=0U)
                    printf(" %s",reaper_framework_evidence_name(bit));
            }
            putchar('\n');
            puts("mode: evidence assessment only; source mutation and merge are disabled");
            return 0;
        }
        for(size_t i=0U;i<reaper_framework_catalog_count();++i){
            const ReaperFrameworkSpec *framework = reaper_framework_catalog_at(i);
            printf("%02zu\t%s\t%s\t%s\n",i+1U,framework->name,
                   framework->id,framework->domain);
        }
        return 0;
    }
    if(capability_dump||capability_lookup){
        if(path||dump||ast_json||eval_i64||check_program||run_dabi64||emit_assembly||output_path||catalog_dump||catalog_lookup||
           (capability_dump&&capability_lookup)){usage(stderr);return 2;}
        if(capability_lookup){
            const ReaperCapabilityModule *module =
                reaper_capability_module_find(capability_lookup);
            if (module == NULL) {
                fprintf(stderr, "reaper-c: unknown capability module %s\n", capability_lookup);
                return 1;
            }

            printf("%s\t%s\t%s\t%zu operations\n",
                module->id, module->name, module->domain, module->function_count);
            for (size_t i = 0U; i < module->function_count; ++i) {
                const ReaperCapabilityFunction *function = &module->functions[i];
                if (function->min_arity == function->max_arity) {
                    printf("  %s\t%zu args\t%s\n",
                        function->name, function->min_arity, function->description);
                } else {
                    printf("  %s\t%zu..%zu args\t%s\n",
                        function->name, function->min_arity,
                        function->max_arity, function->description);
                }
            }
            return 0;
        }

        for (size_t i = 0U; i < reaper_capability_module_count(); ++i) {
            const ReaperCapabilityModule *module = reaper_capability_module_at(i);
            printf("%s\t%s\t%s\t%zu operations\n",
                module->id, module->name, module->domain, module->function_count);
        }
        return 0;
    }
    if(catalog_dump||catalog_lookup){
        if(path||dump||ast_json||eval_i64||check_program||run_dabi64||emit_assembly||output_path||(catalog_dump&&catalog_lookup)){usage(stderr);return 2;}
        if(!reaper_token_catalog_validate()){fprintf(stderr,"reaper-c: token catalogue integrity failure\\n");return 1;}
        if(catalog_lookup){
            const ReaperCatalogEntry *entry=reaper_token_catalog_lookup(catalog_lookup);
            if(!entry){fprintf(stderr,"reaper-c: unknown catalogue token %s\n",catalog_lookup);return 1;}
            printf("%03zu\t%s\t%s\t%s\n",entry->ordinal,entry->lexeme,entry->group,entry->name);
            return 0;
        }
        for(size_t i=0;i<reaper_token_catalog_count();++i){
            const ReaperCatalogEntry *entry=reaper_token_catalog_at(i);
            printf("%03zu\t%s\t%s\t%s\n",entry->ordinal,entry->lexeme,entry->group,entry->name);
        }
        return 0;
    }
    if(!path||(dump&&ast_json)||
       (check_program&&(dump||ast_json||eval_i64||run_dabi64||run_dabi64_program||emit_assembly))||
       (eval_i64&&(dump||ast_json||run_dabi64||run_dabi64_program||emit_assembly))||
       (run_dabi64&&(dump||ast_json||eval_i64||run_dabi64_program||emit_assembly))||
       (run_dabi64_program&&(dump||ast_json||eval_i64||run_dabi64||emit_assembly))||
       (emit_assembly&&(dump||ast_json||eval_i64||run_dabi64||run_dabi64_program||
           check_program||catalog_dump||catalog_lookup||capability_dump||
           capability_lookup||framework_dump||framework_lookup))||
       (emit_assembly&&(!target_selected||target==NULL||
           (strcmp(target,"dak-dabi64-v1")!=0&&
            strcmp(target,"reaper-freestanding-x86_64-v1")!=0)))||
       (!emit_assembly&&(output_path!=NULL||target_selected))){usage(stderr);return 2;}
    char *source=read_file(path);
    if(!source){fprintf(stderr,"reaper-c: cannot read %s\n",path);return 2;}
    ReaperTokenArray tokens={0}; ReaperLexError error={{0},0,0};
    if(!reaper_lex(source,&tokens,&error)){
        fprintf(stderr,"%s:%zu:%zu: lexer error: %s\n",path,error.line,error.column,error.message);
        free(source);return 1;
    }
    int result=0;
    if(check_program) {
        result=check_native_program(&tokens,path);
    } else if(eval_i64) {
        result=eval_i64_file(path,&tokens);
    } else if(run_dabi64) {
        result=run_dabi64_file(path,&tokens);
    } else if(run_dabi64_program) {
        result=run_dabi64_lir_file(path,&tokens);
    } else if(dump) {
        for(size_t i=0;i<tokens.length;++i)
            printf("%zu:%zu %-12s %s\n",tokens.items[i].line,tokens.items[i].column,
                   reaper_token_kind_name(tokens.items[i].kind),tokens.items[i].text);
    } else if(ast_json) {
        ReaperAst ast; ReaperParseError pe={{0},0,0};
        if(!reaper_parse_expression(&tokens,&ast,&pe)){
            fprintf(stderr,"%s:%zu:%zu: parser error: %s\n",path,pe.line,pe.column,pe.message);result=1;
        } else {
            if (!reaper_ast_write_json(&ast, stdout)) {
                fprintf(stderr, "reaper-c: cannot serialize AST\n");
                result = 1;
            }
            reaper_ast_free(&ast);
        }
    } else if (emit_assembly) {
        FILE *output = stdout;
        if (output_path != NULL) {
            output = fopen(output_path, "wb");
            if (output == NULL) {
                fprintf(stderr, "reaper-c: cannot write %s\n", output_path);
                reaper_tokens_free(&tokens);
                free(source);
                return 2;
            }
        }

        result = emit_native_assembly(&tokens, path, output, target);
        if (output_path != NULL && fclose(output) != 0 && result == 0) {
            fprintf(stderr, "reaper-c: failed to finish %s\n", output_path);
            result = 1;
        }
    } else {
        printf("Reaper native lexer: %s — %zu tokens; parser/runtime migration is in progress.\n",
            path, tokens.length - 1U);
    }

    reaper_tokens_free(&tokens);
    free(source);
    return result;
}
