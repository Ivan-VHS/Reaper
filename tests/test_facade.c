#include "reaper/facade.h"

#include <assert.h>
#include <string.h>

int main(void) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperCompilerIrModule invalid_module = {0};
    ReaperCompilerIrError ir_error = {0};
    ReaperCompilerPipelineError pipeline_error = {0};
    char output[4096];
    size_t output_length = 0u;

    assert(reaper_facade_lex("1 + 2", REAPER_LEX_PROFILE_MOST_RU,
                             &tokens, &lex_error));
    assert(tokens.length >= 3u);
    assert(reaper_facade_parse(&tokens, &ast, &parse_error));
    assert(ast.length > 0u);
    reaper_ast_free(&ast);
    reaper_tokens_free(&tokens);

    assert(!reaper_facade_verify_ir(&invalid_module, REAPER_COMPILER_IR_HIR,
                                    &ir_error));

    memset(output, 0x7f, sizeof output);
    assert(reaper_facade_compile_expression(
        "1 + 2", "facade-test.rpr", "host-c17",
        output, sizeof output, &output_length, &pipeline_error));
    assert(output_length > 0u);
    assert(output[output_length] == '\0');

    output[0] = 'x';
    output_length = 99u;
    assert(!reaper_facade_compile_expression(
        "1 +", "facade-invalid.rpr", "host-c17",
        output, sizeof output, &output_length, &pipeline_error));
    assert(output[0] == '\0');
    assert(output_length == 0u);
    return 0;
}
