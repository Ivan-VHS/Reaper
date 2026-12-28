#include "reaper/facade.h"

/* The facade is intentionally thin: all semantics remain in the canonical
 * lexer, parser, typed-IR verifier and expression pipeline. */
int reaper_facade_lex(const char *source, ReaperLexProfile profile,
                      ReaperTokenArray *out, ReaperLexError *error) {
    return reaper_lex_with_profile(source, profile, out, error);
}

int reaper_facade_parse(const ReaperTokenArray *tokens, ReaperAst *out,
                        ReaperParseError *error) {
    return reaper_parse_expression(tokens, out, error);
}

int reaper_facade_verify_ir(const ReaperCompilerIrModule *module,
                            ReaperCompilerIrStage expected_stage,
                            ReaperCompilerIrError *error) {
    return reaper_compiler_ir_verify(module, expected_stage, error);
}

int reaper_facade_compile_expression(
    const char *source, const char *source_name, const char *target,
    char *output, size_t output_capacity, size_t *output_length,
    ReaperCompilerPipelineError *error) {
    return reaper_native_compile_expression_c17(
        source, source_name, target, output, output_capacity, output_length, error);
}
