#include "reaper/ast.h"
#include "reaper/lexer.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_FUZZ_MAX_INPUT_BYTES (1024u * 1024u)

static void exercise_ast_writer(const ReaperAst *ast)
{
    FILE *sink = tmpfile();

    if (sink == NULL)
        return;

    (void)reaper_ast_write_json(ast, sink);
    (void)fclose(sink);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    char *source;
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};

    if ((data == NULL && size != 0u) || size > REAPER_FUZZ_MAX_INPUT_BYTES)
        return 0;

    /*
     * The public lexer API currently accepts a NUL-terminated string rather
     * than an explicit byte length. Do not let an embedded NUL hide the tail
     * of a fuzz input from the frontend.
     */
    if (size != 0u && memchr(data, '\0', size) != NULL)
        return 0;

    source = (char *)malloc(size + 1u);
    if (source == NULL)
        return 0;

    if (size != 0u)
        memcpy(source, data, size);
    source[size] = '\0';

    if (reaper_lex(source, &tokens, &lex_error)) {
        ReaperAst expression = {0};
        ReaperAst program = {0};
        ReaperParseError parse_error = {{0}, 0u, 0u};

        if (reaper_parse_expression(&tokens, &expression, &parse_error))
            exercise_ast_writer(&expression);
        reaper_ast_free(&expression);

        parse_error.message[0] = '\0';
        parse_error.line = 0u;
        parse_error.column = 0u;

        if (reaper_parse_program(&tokens, &program, &parse_error))
            exercise_ast_writer(&program);
        reaper_ast_free(&program);
    }

    reaper_tokens_free(&tokens);
    free(source);
    return 0;
}
