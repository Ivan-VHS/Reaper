#include "reaper/lexer.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int has(
    const ReaperTokenArray *tokens,
    const char *text,
    ReaperTokenKind kind
)
{
    for (size_t index = 0; index < tokens->length; ++index) {
        if (tokens->items[index].kind == kind &&
            strcmp(tokens->items[index].text, text) == 0) {
            return 1;
        }
    }

    return 0;
}

static int has_canonical(const ReaperTokenArray *tokens, const char *text)
{
    for (size_t index = 0; index < tokens->length; ++index) {
        if (strcmp(reaper_token_canonical_text(&tokens->items[index]), text) == 0) {
            return 1;
        }
    }

    return 0;
}

static void test_most_surface(void)
{
    const char *source =
        "module counter\n"
        "struct State { value: signal<i32> = 0 }\n"
        "fn increment(@: ~State, step: i32) -> i32 { "
        "@.value = @.value +| step }\n";

    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex(source, &tokens, &error));
    assert(has(&tokens, "module", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "struct", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "signal", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "fn", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "+|", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "@", REAPER_TOK_OPERATOR));
    assert(has(&tokens, ":", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "->", REAPER_TOK_OPERATOR));
    assert(has(&tokens, ".", REAPER_TOK_PUNCTUATION));

    reaper_tokens_free(&tokens);
}

static void test_most_operator_family(void)
{
    const char *source = "x := a :: f ?? b +% c +| d raw { p + 4 }";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex(source, &tokens, &error));
    assert(has(&tokens, ":=", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "::", REAPER_TOK_OPERATOR));
    assert(!has(&tokens, "|>", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "??", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "+%", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "+|", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "raw", REAPER_TOK_KEYWORD));

    reaper_tokens_free(&tokens);
}

static void test_program(void)
{
    const char *source =
        "make value := [1, 2] :: map(double)\n"
        "emit \"ok\"\n";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    int found_flow = 0;
    int found_string = 0;

    assert(reaper_lex(source, &tokens, &error));
    assert(tokens.length > 10u);
    assert(tokens.items[0].kind == REAPER_TOK_KEYWORD);
    assert(strcmp(tokens.items[0].text, "make") == 0);

    for (size_t index = 0; index < tokens.length; ++index) {
        if (strcmp(tokens.items[index].text, "::") == 0) {
            found_flow = 1;
        }

        if (tokens.items[index].kind == REAPER_TOK_STRING &&
            strcmp(tokens.items[index].text, "ok") == 0) {
            found_string = 1;
        }
    }

    assert(found_flow && found_string);
    reaper_tokens_free(&tokens);
}

static void test_escape(void)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex("emit \"a\\nb\"\n", &tokens, &error));
    assert(strcmp(tokens.items[1].text, "a\nb") == 0);

    reaper_tokens_free(&tokens);
}

static void test_bad_escape(void)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(!reaper_lex("emit \"bad\\q\"\n", &tokens, &error));
    assert(strstr(error.message, "escape") != NULL);
    assert(tokens.length == 0u);
}

static void test_unterminated(void)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(!reaper_lex("emit \"unfinished", &tokens, &error));
    assert(error.line == 1u);
    assert(error.column == 6u);
}

static void test_ascii_source_vocabulary(void)
{
    const char *source = "craft double(value) { yield value * 2 }\nmake total := double(21)\nemit total\n";
    ReaperTokenArray tokens={0}; ReaperLexError error={{0},0u,0u};
    assert(reaper_lex(source,&tokens,&error));
    assert(has_canonical(&tokens,"craft") && has_canonical(&tokens,"yield"));
    assert(has_canonical(&tokens,"make") && has_canonical(&tokens,"emit"));
    assert(has(&tokens,"double",REAPER_TOK_IDENTIFIER));
    reaper_tokens_free(&tokens);
}
static void test_rejects_non_ascii_source_tokens(void)
{
    static const char *const invalid[]={"emit \xCE\xBB","emit \xD0\xB6","\xD1\x84\xD1\x83\xD0\xBD\xD0\xBA\xD1\x86\xD0\xB8\xD1\x8F name"};
    ReaperLexError error={{0},0u,0u};
    for(size_t i=0;i<sizeof invalid/sizeof invalid[0];++i){
        ReaperTokenArray tokens={0}; assert(!reaper_lex(invalid[i],&tokens,&error));
        assert(tokens.length==0u); reaper_tokens_free(&tokens);
    }
}
static void test_utf8_strings_and_comments_are_allowed(void)
{
    const char *source="# \xD0\xBA\xD0\xBE\xD0\xBC\xD0\xBC\xD0\xB5\xD0\xBD\xD1\x82\xD0\xB0\xD1\x80\xD0\xB8\xD0\xB9\n"
                       "emit \"\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD1\x96\xD1\x82\"\n";
    ReaperTokenArray tokens={0}; ReaperLexError error={{0},0u,0u};
    assert(reaper_lex(source,&tokens,&error));
    assert(has(&tokens,"\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD1\x96\xD1\x82",REAPER_TOK_STRING));
    reaper_tokens_free(&tokens);
}

static void test_source_size_limit_is_enforced(void)
{
    char *source = malloc((size_t)REAPER_MAX_SOURCE_BYTES + 2u);
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(source != NULL);
    memset(source, 'a', (size_t)REAPER_MAX_SOURCE_BYTES + 1u);
    source[(size_t)REAPER_MAX_SOURCE_BYTES + 1u] = '\0';

    assert(!reaper_lex(source, &tokens, &error));
    assert(tokens.length == 0u);
    assert(strstr(error.message, "16 MiB") != NULL);

    free(source);
}

static void test_token_count_limit_is_enforced(void)
{
    const size_t count = (size_t)REAPER_MAX_TOKENS;
    char *source = malloc(count * 2u + 1u);
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(source != NULL);

    for (size_t index = 0u; index < count; ++index) {
        source[index * 2u] = 'x';
        source[index * 2u + 1u] = ' ';
    }

    source[count * 2u] = '\0';

    assert(!reaper_lex(source, &tokens, &error));
    assert(tokens.length == 0u);
    assert(strstr(error.message, "262144-token limit") != NULL);

    free(source);
}

static void test_invalid_utf8_is_rejected(void)
{
    const char invalid[] = "emit \xC0\xAF";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(!reaper_lex(invalid, &tokens, &error));
    assert(tokens.length == 0u);
    assert(error.line == 1u);
    assert(error.column == 6u);
    assert(strstr(error.message, "UTF-8") != NULL);
}

static void test_invalid_utf8_reports_line_and_column(void)
{
    const char invalid[] = "emit 1\n\xF5";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(!reaper_lex(invalid, &tokens, &error));
    assert(tokens.length == 0u);
    assert(error.line == 2u);
    assert(error.column == 1u);
}

static void test_utf8_columns_count_codepoints(void)
{
    const char *source = "вывести утка + 1";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    int found_operator = 0;

    assert(reaper_lex(source, &tokens, &error));

    for (size_t index = 0; index < tokens.length; ++index) {
        if (strcmp(tokens.items[index].text, "+") == 0) {
            assert(tokens.items[index].column == 14u);
            found_operator = 1;
        }
    }

    assert(found_operator);
    reaper_tokens_free(&tokens);
}

int main(void)
{
    test_program();
    test_escape();
    test_bad_escape();
    test_unterminated();
    test_most_surface();
    test_most_operator_family();
    test_ascii_source_vocabulary();
    test_rejects_non_ascii_source_tokens();
    test_utf8_strings_and_comments_are_allowed();
    test_utf8_columns_count_codepoints();
    test_invalid_utf8_is_rejected();
    test_invalid_utf8_reports_line_and_column();
    test_source_size_limit_is_enforced();
    test_token_count_limit_is_enforced();

    puts("native lexer tests: 13 groups passed");
    return 0;
}
static void test_program(void){const char *s="make value := [1, 2] |> map(double)\nemit \"ok\"\n";ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(s,&t,&e));assert(t.length>10);assert(t.items[0].kind==REAPER_TOK_KEYWORD);assert(!strcmp(t.items[0].text,"make"));int flow=0,str=0;for(size_t i=0;i<t.length;++i){if(!strcmp(t.items[i].text,"|>"))flow=1;if(t.items[i].kind==REAPER_TOK_STRING&&!strcmp(t.items[i].text,"ok"))str=1;}assert(flow&&str);reaper_tokens_free(&t);}
static void test_escape(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex("emit \"a\\nb\"\n",&t,&e));assert(!strcmp(t.items[1].text,"a\nb"));reaper_tokens_free(&t);}
static void test_bad_escape(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(!reaper_lex("emit \"bad\\q\"\n",&t,&e));assert(strstr(e.message,"escape"));assert(t.length==0);}
static void test_unterminated(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(!reaper_lex("emit \"unfinished",&t,&e));assert(e.line==1&&e.column==6);}
int main(void){test_program();test_escape();test_bad_escape();test_unterminated();test_most_surface();test_most_operator_family();puts("native lexer tests: 6 groups passed");return 0;}
