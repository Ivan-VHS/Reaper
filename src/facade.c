#include "reaper/facade.h"

/*
 * One stable native API for Studio, CLI, tests and host integration.
 * It centralizes argument validation and dispatch while leaving lexer,
 * parser, typed-IR verification and lowering semantics in their own modules.
 */
int reaper_facade_execute(const ReaperFacadeRequest *request) {
    if (request == NULL) {
        return 0;
    }

    switch (request->operation) {
    case REAPER_FACADE_LEX:
        if (request->source == NULL || request->token_output == NULL) {
            return 0;
        }
        return reaper_lex_with_profile(
            request->source, request->lex_profile,
            request->token_output, request->lex_error);

    case REAPER_FACADE_PARSE:
        if (request->tokens == NULL || request->ast_output == NULL) {
            return 0;
        }
        return reaper_parse_expression(
            request->tokens, request->ast_output, request->parse_error);

    case REAPER_FACADE_VERIFY_IR:
        if (request->ir_module == NULL) {
            return 0;
        }
        return reaper_compiler_ir_verify(
            request->ir_module, request->ir_stage, request->ir_error);

    case REAPER_FACADE_COMPILE_EXPRESSION:
        if (request->source == NULL || request->source_name == NULL ||
            request->target == NULL || request->text_output == NULL ||
            request->text_output_capacity == 0u ||
            request->text_output_length == NULL) {
            return 0;
        }
        return reaper_native_compile_expression_c17(
            request->source, request->source_name, request->target,
            request->text_output, request->text_output_capacity,
            request->text_output_length, request->pipeline_error);

    default:
        return 0;
    }
}
