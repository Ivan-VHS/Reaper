#include "reaper/compiler_pipeline.h"

#include "reaper/lexer.h"
#include "reaper/parser.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int pipeline_fail(
    ReaperCompilerPipelineError *error,
    ReaperCompilerPipelineStage stage,
    size_t node_index,
    const char *source,
    size_t line,
    size_t column,
    const char *message,
    char *output,
    size_t output_capacity,
    size_t *output_length
) {
    if (output != NULL && output_capacity > 0u) {
        output[0] = '\0';
    }
    if (output_length != NULL) {
        *output_length = 0u;
    }
    if (error != NULL) {
        memset(error, 0, sizeof *error);
        error->stage = stage;
        error->node_index = node_index;
        error->line = line;
        error->column = column;
        if (source != NULL) {
            (void)snprintf(error->source, sizeof error->source, "%s", source);
        }
        if (message != NULL) {
            (void)snprintf(error->message, sizeof error->message, "%s", message);
        }
    }
    return 0;
}

static int pipeline_fail_ir(
    ReaperCompilerPipelineError *error,
    ReaperCompilerPipelineStage stage,
    const ReaperCompilerIrError *ir_error,
    const char *source_name,
    char *output,
    size_t output_capacity,
    size_t *output_length
) {
    const char *source = source_name;
    size_t line = 0u;
    size_t column = 0u;
    size_t node_index = 0u;
    const char *message = "native compiler IR stage failed";

    if (ir_error != NULL) {
        node_index = ir_error->node_index;
        if (ir_error->span.source[0] != '\0') {
            source = ir_error->span.source;
        }
        line = (size_t)ir_error->span.line;
        column = (size_t)ir_error->span.column;
        if (ir_error->message[0] != '\0') {
            message = ir_error->message;
        }
    }

    return pipeline_fail(error, stage, node_index, source, line, column,
        message, output, output_capacity, output_length);
}

const char *reaper_compiler_pipeline_stage_name(
    ReaperCompilerPipelineStage stage
) {
    switch (stage) {
    case REAPER_COMPILER_PIPELINE_STAGE_NONE: return "none";
    case REAPER_COMPILER_PIPELINE_STAGE_ARGUMENTS: return "arguments";
    case REAPER_COMPILER_PIPELINE_STAGE_LEXER: return "lexer";
    case REAPER_COMPILER_PIPELINE_STAGE_PARSER: return "parser";
    case REAPER_COMPILER_PIPELINE_STAGE_ALLOCATION: return "allocation";
    case REAPER_COMPILER_PIPELINE_STAGE_HIR: return "hir";
    case REAPER_COMPILER_PIPELINE_STAGE_MIR: return "mir";
    case REAPER_COMPILER_PIPELINE_STAGE_LIR: return "lir";
    case REAPER_COMPILER_PIPELINE_STAGE_C17: return "c17";
    default: return "unknown";
    }
}

int reaper_native_compile_expression_c17(
    const char *source,
    const char *source_name,
    const char *target,
    char *output,
    size_t output_capacity,
    size_t *output_length,
    ReaperCompilerPipelineError *error
) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperCompilerIrNode *hir_nodes = NULL;
    ReaperCompilerIrNode *mir_nodes = NULL;
    ReaperCompilerIrNode *lir_nodes = NULL;
    ReaperCompilerIrModule hir = {0};
    ReaperCompilerIrModule mir = {0};
    ReaperCompilerIrModule lir = {0};
    ReaperCompilerIrError ir_error = {0};
    int success = 0;

    if (output != NULL && output_capacity > 0u) {
        output[0] = '\0';
    }
    if (output_length != NULL) {
        *output_length = 0u;
    }
    if (error != NULL) {
        memset(error, 0, sizeof *error);
    }

    if (source == NULL || source_name == NULL || source_name[0] == '\0' ||
        target == NULL || target[0] == '\0' || output == NULL ||
        output_capacity == 0u || output_length == NULL) {
        return pipeline_fail(error, REAPER_COMPILER_PIPELINE_STAGE_ARGUMENTS,
            0u, source_name, 0u, 0u,
            "source, source name, target and writable output storage are required",
            output, output_capacity, output_length);
    }

    if (!reaper_lex(source, &tokens, &lex_error)) {
        (void)pipeline_fail(error, REAPER_COMPILER_PIPELINE_STAGE_LEXER,
            0u, source_name, lex_error.line, lex_error.column,
            lex_error.message[0] != '\0' ? lex_error.message : "lexing failed",
            output, output_capacity, output_length);
        goto cleanup;
    }

    if (!reaper_parse_expression(&tokens, &ast, &parse_error)) {
        (void)pipeline_fail(error, REAPER_COMPILER_PIPELINE_STAGE_PARSER,
            0u, source_name, parse_error.line, parse_error.column,
            parse_error.message[0] != '\0' ? parse_error.message : "parsing failed",
            output, output_capacity, output_length);
        goto cleanup;
    }

    reaper_tokens_free(&tokens);

    if (ast.length == 0u || ast.length > REAPER_COMPILER_IR_MAX_NODES ||
        ast.length > SIZE_MAX / sizeof *hir_nodes) {
        (void)pipeline_fail(error, REAPER_COMPILER_PIPELINE_STAGE_ALLOCATION,
            0u, source_name, 0u, 0u,
            "expression AST exceeds the bounded native compiler node limit",
            output, output_capacity, output_length);
        goto cleanup;
    }

    hir_nodes = (ReaperCompilerIrNode *)calloc(ast.length, sizeof *hir_nodes);
    mir_nodes = (ReaperCompilerIrNode *)calloc(ast.length, sizeof *mir_nodes);
    lir_nodes = (ReaperCompilerIrNode *)calloc(ast.length, sizeof *lir_nodes);
    if (hir_nodes == NULL || mir_nodes == NULL || lir_nodes == NULL) {
        (void)pipeline_fail(error, REAPER_COMPILER_PIPELINE_STAGE_ALLOCATION,
            0u, source_name, 0u, 0u,
            "unable to allocate bounded HIR/MIR/LIR storage",
            output, output_capacity, output_length);
        goto cleanup;
    }

    if (!reaper_compiler_ir_lower_ast_to_hir(
            &ast, source_name, hir_nodes, ast.length, &hir, &ir_error) ||
        !reaper_compiler_ir_verify(
            &hir, REAPER_COMPILER_IR_HIR, &ir_error)) {
        (void)pipeline_fail_ir(error, REAPER_COMPILER_PIPELINE_STAGE_HIR,
            &ir_error, source_name, output, output_capacity, output_length);
        goto cleanup;
    }

    if (!reaper_compiler_ir_lower_hir_to_mir(
            &hir, mir_nodes, ast.length, &mir, &ir_error) ||
        !reaper_compiler_ir_verify(
            &mir, REAPER_COMPILER_IR_MIR, &ir_error)) {
        (void)pipeline_fail_ir(error, REAPER_COMPILER_PIPELINE_STAGE_MIR,
            &ir_error, source_name, output, output_capacity, output_length);
        goto cleanup;
    }

    if (!reaper_compiler_ir_lower_mir_to_lir(
            &mir, target, lir_nodes, ast.length, &lir, &ir_error) ||
        !reaper_compiler_ir_verify(
            &lir, REAPER_COMPILER_IR_LIR, &ir_error)) {
        (void)pipeline_fail_ir(error, REAPER_COMPILER_PIPELINE_STAGE_LIR,
            &ir_error, source_name, output, output_capacity, output_length);
        goto cleanup;
    }

    if (!reaper_compiler_ir_emit_c17(
            &lir, output, output_capacity, output_length, &ir_error)) {
        (void)pipeline_fail_ir(error, REAPER_COMPILER_PIPELINE_STAGE_C17,
            &ir_error, source_name, output, output_capacity, output_length);
        goto cleanup;
    }

    if (error != NULL) {
        error->stage = REAPER_COMPILER_PIPELINE_STAGE_NONE;
    }
    success = 1;

cleanup:
    free(lir_nodes);
    free(mir_nodes);
    free(hir_nodes);
    reaper_ast_free(&ast);
    reaper_tokens_free(&tokens);
    if (!success && output != NULL && output_capacity > 0u) {
        output[0] = '\0';
    }
    if (!success && output_length != NULL) {
        *output_length = 0u;
    }
    return success;
}
