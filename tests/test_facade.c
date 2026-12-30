#include "reaper/facade.h"

#include <assert.h>
#include <string.h>

int main(void) {
    ReaperFacadeRequest request;
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperCompilerIrModule invalid_module = {0};
    ReaperCompilerIrError ir_error = {0};
    ReaperCompilerPipelineError pipeline_error = {0};
    char output[4096];
    size_t output_length = 0u;

    memset(&request, 0, sizeof request);
    request.operation = REAPER_FACADE_LEX;
    request.source = "1 + 2";
    request.lex_profile = REAPER_LEX_PROFILE_MOST_RU;
    request.token_output = &tokens;
    request.lex_error = &lex_error;
    assert(reaper_facade_execute(&request));
    assert(tokens.length >= 3u);

    memset(&request, 0, sizeof request);
    request.operation = REAPER_FACADE_PARSE;
    request.tokens = &tokens;
    request.ast_output = &ast;
    request.parse_error = &parse_error;
    assert(reaper_facade_execute(&request));
    assert(ast.length > 0u);
    reaper_ast_free(&ast);
    reaper_tokens_free(&tokens);

    memset(&request, 0, sizeof request);
    request.operation = REAPER_FACADE_VERIFY_IR;
    request.ir_module = &invalid_module;
    request.ir_stage = REAPER_COMPILER_IR_HIR;
    request.ir_error = &ir_error;
    assert(!reaper_facade_execute(&request));

    memset(&request, 0, sizeof request);
    request.operation = REAPER_FACADE_COMPILE_EXPRESSION;
    request.source = "1 + 2";
    request.source_name = "facade-test.rpr";
    request.target = "host-c17";
    request.text_output = output;
    request.text_output_capacity = sizeof output;
    request.text_output_length = &output_length;
    request.pipeline_error = &pipeline_error;
    assert(reaper_facade_execute(&request));
    assert(output_length > 0u);
    assert(output[output_length] == '\0');

    request.source = "1 +";
    assert(!reaper_facade_execute(&request));
    assert(output[0] == '\0');
    assert(output_length == 0u);

    request.operation = (ReaperFacadeOperation)99;
    assert(!reaper_facade_execute(&request));
    assert(!reaper_facade_execute(NULL));
    return 0;
}
