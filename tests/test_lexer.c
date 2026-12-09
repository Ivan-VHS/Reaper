#include "reaper/lexer.h"
#include "reaper/glyphs.h"
#include <ctype.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int has(const ReaperTokenArray *t,const char *s,ReaperTokenKind k){for(size_t i=0;i<t->length;++i)if(t->items[i].kind==k&&!strcmp(t->items[i].text,s))return 1;return 0;}
static int has_canonical(const ReaperTokenArray *t,const char *s){for(size_t i=0;i<t->length;++i)if(!strcmp(reaper_token_canonical_text(&t->items[i]),s))return 1;return 0;}
static void test_most_surface(void){
 const char *s="module counter\nstruct State { value: signal<i32> = 0 }\nfn increment(@: ~State, step: i32) -> i32 { @.value = @.value +| step }\n";
 ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(s,&t,&e));
 assert(has(&t,"module",REAPER_TOK_KEYWORD));assert(has(&t,"struct",REAPER_TOK_KEYWORD));assert(has(&t,"signal",REAPER_TOK_KEYWORD));assert(has(&t,"fn",REAPER_TOK_KEYWORD));assert(has(&t,"+|",REAPER_TOK_OPERATOR));assert(has(&t,"@",REAPER_TOK_OPERATOR));assert(has(&t,":",REAPER_TOK_OPERATOR));assert(has(&t,"->",REAPER_TOK_OPERATOR));assert(has(&t,".",REAPER_TOK_PUNCTUATION));reaper_tokens_free(&t);
}
static void test_most_operator_family(void){
 const char *s="x := a :: f ?? b +% c +| d raw { p + 4 }";
 ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(s,&t,&e));
 assert(has(&t,":=",REAPER_TOK_OPERATOR));assert(has(&t,"::",REAPER_TOK_OPERATOR));assert(!has(&t,"|>",REAPER_TOK_OPERATOR));assert(has(&t,"??",REAPER_TOK_OPERATOR));assert(has(&t,"+%",REAPER_TOK_OPERATOR));assert(has(&t,"+|",REAPER_TOK_OPERATOR));assert(has(&t,"raw",REAPER_TOK_KEYWORD));reaper_tokens_free(&t);
}
static void test_program(void){const char *s="make value ::= [1, 2] :: map(double)\nemit \"ok\"\n";ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(s,&t,&e));assert(t.length>10);assert(t.items[0].kind==REAPER_TOK_KEYWORD);assert(!strcmp(t.items[0].text,"make"));int flow=0,strict=0,str=0;for(size_t i=0;i<t.length;++i){if(!strcmp(t.items[i].text,"::"))flow=1;if(!strcmp(t.items[i].text,"::="))strict=1;if(t.items[i].kind==REAPER_TOK_STRING&&!strcmp(t.items[i].text,"ok"))str=1;}assert(flow&&strict&&str);reaper_tokens_free(&t);}
static void test_escape(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex("emit \"a\\nb\"\n",&t,&e));assert(!strcmp(t.items[1].text,"a\nb"));reaper_tokens_free(&t);}
static void test_bad_escape(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(!reaper_lex("emit \"bad\\q\"\n",&t,&e));assert(strstr(e.message,"escape"));assert(t.length==0);}
static void test_unterminated(void){ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(!reaper_lex("emit \"unfinished",&t,&e));assert(e.line==1&&e.column==6);}
static void test_most_russian_vocabulary(void){
 const char *s="функция удвоить(значение) { вернуть значение * 2 }\nпусть число := истина\nпеременная сумма := 0\nизменить сумма := сумма + 1\nдля элемент в range(1, 4) { если не ложь и элемент > 0 или ложь { вывести сумма } иначе { вывести ничего } }\nцикл пока сумма < 5 { изменить сумма := сумма + 1 }\nимпорт модуль как имя\nэкспорт имя\n";
 ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(s,&t,&e));
 assert(has(&t,"функция",REAPER_TOK_KEYWORD));assert(has(&t,"вернуть",REAPER_TOK_KEYWORD));assert(has(&t,"пусть",REAPER_TOK_KEYWORD));
 assert(has(&t,"переменная",REAPER_TOK_KEYWORD));assert(has(&t,"изменить",REAPER_TOK_KEYWORD));assert(has(&t,"вывести",REAPER_TOK_KEYWORD));
 assert(has(&t,"если",REAPER_TOK_KEYWORD));assert(has(&t,"иначе",REAPER_TOK_KEYWORD));assert(has(&t,"для",REAPER_TOK_KEYWORD));assert(has(&t,"в",REAPER_TOK_KEYWORD));
 assert(has(&t,"цикл",REAPER_TOK_KEYWORD));assert(has(&t,"пока",REAPER_TOK_KEYWORD));assert(has(&t,"истина",REAPER_TOK_KEYWORD));assert(has(&t,"ложь",REAPER_TOK_KEYWORD));
 assert(has(&t,"ничего",REAPER_TOK_KEYWORD));assert(has(&t,"и",REAPER_TOK_KEYWORD));assert(has(&t,"или",REAPER_TOK_KEYWORD));assert(has(&t,"не",REAPER_TOK_KEYWORD));
 assert(has(&t,"импорт",REAPER_TOK_KEYWORD));assert(has(&t,"экспорт",REAPER_TOK_KEYWORD));assert(has(&t,"как",REAPER_TOK_KEYWORD));
 assert(has_canonical(&t,"craft"));assert(has_canonical(&t,"yield"));assert(has_canonical(&t,"make"));assert(has_canonical(&t,"vary"));assert(has_canonical(&t,"change"));
 assert(has_canonical(&t,"when"));assert(has_canonical(&t,"otherwise"));assert(has_canonical(&t,"each"));assert(has_canonical(&t,"in"));assert(has_canonical(&t,"emit"));
 assert(has_canonical(&t,"loop"));assert(has_canonical(&t,"while"));assert(has_canonical(&t,"true"));assert(has_canonical(&t,"false"));assert(has_canonical(&t,"nothing"));
 assert(has_canonical(&t,"and"));assert(has_canonical(&t,"or"));assert(has_canonical(&t,"not"));assert(has_canonical(&t,"import"));assert(has_canonical(&t,"export"));assert(has_canonical(&t,"as"));
 assert(has(&t,"удвоить",REAPER_TOK_IDENTIFIER));assert(has(&t,"значение",REAPER_TOK_IDENTIFIER));assert(has(&t,"модуль",REAPER_TOK_KEYWORD));
 reaper_tokens_free(&t);
}

typedef struct {const char *alias;const char *canonical;} AliasExpectation;
static void test_most_extended_aliases(void){
 static const AliasExpectation cases[]={
   {"модуль","module"},
   {"публичный","pub"},
   {"процедура","fn"},
   {"структура","struct"},
   {"перечисление","enum"},
   {"типаж","trait"},
   {"реализация","impl"},
   {"тип","type"},
   {"константа","const"},
   {"связать","let"},
   {"изменяемый","mut"},
   {"возврат","return"},
   {"условие","if"},
   {"альтернатива","else"},
   {"выбор","match"},
   {"область","region"},
   {"сырой","raw"},
   {"арена","arena"},
   {"сигнал","signal"},
   {"асинхронно","async"},
   {"ожидать","await"},
   {"тест","test"},
   {"вычислить_при_сборке","comptime"},
   {"требует","requires"},
   {"гарантирует","ensures"},
   {"небезопасно","unsafe"},
   {"внешний","extern"},
   {"где","where"},
   {"уничтожить","drop"},
   {"для_каждого","for"},
   {"прервать","break"},
   {"продолжить","continue"},
   {"отложить","defer"}
 };
 const char *source=
   "модуль "
    "публичный "
    "процедура "
    "структура "
    "перечисление "
    "типаж "
    "реализация "
    "тип "
    "константа "
    "связать "
    "изменяемый "
    "возврат "
    "условие "
    "альтернатива "
    "выбор "
    "область "
    "сырой "
    "арена "
    "сигнал "
    "асинхронно "
    "ожидать "
    "тест "
    "вычислить_при_сборке "
    "требует "
    "гарантирует "
    "небезопасно "
    "внешний "
    "где "
    "уничтожить "
    "для_каждого "
    "прервать "
    "продолжить "
    "отложить ";
 ReaperTokenArray t={0};ReaperLexError e={{0},0,0};assert(reaper_lex(source,&t,&e));
 for(size_t i=0;i<sizeof cases/sizeof cases[0];++i){
  assert(has(&t,cases[i].alias,REAPER_TOK_KEYWORD));
  assert(has_canonical(&t,cases[i].canonical));
 }
 reaper_tokens_free(&t);
 ReaperTokenArray unknown={0};
 assert(reaper_lex("структуры", &unknown, &e));
 assert(has(&unknown,"структуры",REAPER_TOK_IDENTIFIER));
 reaper_tokens_free(&unknown);
}
static void test_source_offsets_are_utf8_bytes(void){
 const char *source="вывести \"утка\" + 1";
 const char *literal=strstr(source,"\"утка\"");
 assert(literal!=NULL);
 const size_t expected_start=(size_t)(literal-source);
 const size_t expected_end=expected_start+strlen("\"утка\"");
 ReaperTokenArray tokens={0};ReaperLexError error={{0},0,0};
 assert(reaper_lex(source,&tokens,&error));
 int found=0;
 for(size_t i=0;i<tokens.length;++i)if(tokens.items[i].kind==REAPER_TOK_STRING){
  assert(tokens.items[i].start_offset==expected_start);
  assert(tokens.items[i].end_offset==expected_end);
  assert(tokens.items[i].end_offset-tokens.items[i].start_offset==strlen("\"утка\""));
  found=1;
 }
 assert(found);reaper_tokens_free(&tokens);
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

static void test_nested_brackets_precede_catalogue_operators(void)
{
    const char *source = "emit [[7]][0][0]\n";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    size_t open_brackets = 0u;
    size_t close_brackets = 0u;

    assert(reaper_lex(source, &tokens, &error));
    for (size_t index = 0u; index < tokens.length; ++index) {
        const ReaperToken *token = &tokens.items[index];
        assert(token->kind != REAPER_TOK_CATALOG_OPERATOR);
        if (token->kind == REAPER_TOK_PUNCTUATION &&
            strcmp(token->text, "[") == 0) {
            ++open_brackets;
        }
        if (token->kind == REAPER_TOK_PUNCTUATION &&
            strcmp(token->text, "]") == 0) {
            ++close_brackets;
        }
    }
    assert(open_brackets == 4u);
    assert(close_brackets == 4u);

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

static void test_token_byte_spans(void)
{
    const char *source = "модуль x\nemit \"ok\"";
    const size_t source_length = strlen(source);
    const size_t emit_offset = strlen("модуль x\n");
    const size_t string_offset = emit_offset + strlen("emit ");
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    int found_module = 0;
    int found_emit = 0;
    int found_string = 0;

    assert(reaper_lex(source, &tokens, &error));
    for (size_t index = 0; index < tokens.length; ++index) {
        const ReaperToken *token = &tokens.items[index];
        assert(token->start_offset <= token->end_offset);
        assert(token->end_offset <= source_length);
        if (token->kind != REAPER_TOK_EOF) {
            assert(token->start_offset < token->end_offset);
        }

        if (strcmp(token->text, "модуль") == 0) {
            assert(token->start_offset == 0u);
            assert(token->end_offset == strlen("модуль"));
            found_module = 1;
        } else if (strcmp(token->text, "emit") == 0) {
            assert(token->start_offset == emit_offset);
            assert(token->end_offset == emit_offset + strlen("emit"));
            found_emit = 1;
        } else if (token->kind == REAPER_TOK_STRING &&
                   strcmp(token->text, "ok") == 0) {
            assert(token->start_offset == string_offset);
            assert(token->end_offset == string_offset + strlen("\"ok\""));
            found_string = 1;
        } else if (token->kind == REAPER_TOK_EOF) {
            assert(token->start_offset == source_length);
            assert(token->end_offset == source_length);
        }
    }

    assert(found_module && found_emit && found_string);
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

static void test_most_russian_vocabulary(void)
{
    const char *source =
        "функция удвоить(значение) { вернуть значение * 2 }\n"
        "пусть число := истина\n"
        "переменная сумма := 0\n"
        "изменить сумма := сумма + 1\n"
        "для элемент в range(1, 4) { "
        "если не ложь и элемент > 0 или ложь { вывести сумма } "
        "иначе { вывести ничего } }\n"
        "цикл пока сумма < 5 { изменить сумма := сумма + 1 }\n"
        "импорт модуль как имя\n"
        "экспорт имя\n";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex(source, &tokens, &error));

    assert(has(&tokens, "функция", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "вернуть", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "пусть", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "переменная", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "изменить", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "вывести", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "если", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "иначе", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "для", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "в", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "цикл", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "пока", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "истина", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "ложь", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "ничего", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "и", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "или", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "не", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "импорт", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "экспорт", REAPER_TOK_KEYWORD));
    assert(has(&tokens, "как", REAPER_TOK_KEYWORD));

    assert(has_canonical(&tokens, "craft"));
    assert(has_canonical(&tokens, "yield"));
    assert(has_canonical(&tokens, "make"));
    assert(has_canonical(&tokens, "vary"));
    assert(has_canonical(&tokens, "change"));
    assert(has_canonical(&tokens, "when"));
    assert(has_canonical(&tokens, "otherwise"));
    assert(has_canonical(&tokens, "each"));
    assert(has_canonical(&tokens, "in"));
    assert(has_canonical(&tokens, "emit"));
    assert(has_canonical(&tokens, "loop"));
    assert(has_canonical(&tokens, "while"));
    assert(has_canonical(&tokens, "true"));
    assert(has_canonical(&tokens, "false"));
    assert(has_canonical(&tokens, "nothing"));
    assert(has_canonical(&tokens, "and"));
    assert(has_canonical(&tokens, "or"));
    assert(has_canonical(&tokens, "not"));
    assert(has_canonical(&tokens, "import"));
    assert(has_canonical(&tokens, "export"));
    assert(has_canonical(&tokens, "as"));

    assert(has(&tokens, "удвоить", REAPER_TOK_IDENTIFIER));
    assert(has(&tokens, "значение", REAPER_TOK_IDENTIFIER));
    assert(has(&tokens, "модуль", REAPER_TOK_KEYWORD));

    reaper_tokens_free(&tokens);
}

typedef struct {
    const char *alias;
    const char *canonical;
} AliasExpectation;

static void test_most_extended_aliases(void)
{
    static const AliasExpectation cases[] = {
        {"модуль", "module"},
        {"публичный", "pub"},
        {"процедура", "fn"},
        {"структура", "struct"},
        {"перечисление", "enum"},
        {"типаж", "trait"},
        {"реализация", "impl"},
        {"тип", "type"},
        {"константа", "const"},
        {"связать", "let"},
        {"изменяемый", "mut"},
        {"возврат", "return"},
        {"условие", "if"},
        {"альтернатива", "else"},
        {"выбор", "match"},
        {"область", "region"},
        {"сырой", "raw"},
        {"арена", "arena"},
        {"сигнал", "signal"},
        {"асинхронно", "async"},
        {"ожидать", "await"},
        {"тест", "test"},
        {"вычислить_при_сборке", "comptime"},
        {"требует", "requires"},
        {"гарантирует", "ensures"},
        {"небезопасно", "unsafe"},
        {"внешний", "extern"},
        {"где", "where"},
        {"уничтожить", "drop"},
        {"для_каждого", "for"},
        {"прервать", "break"},
        {"продолжить", "continue"},
        {"отложить", "defer"}
    };
    const char *source =
        "модуль "
        "публичный "
        "процедура "
        "структура "
        "перечисление "
        "типаж "
        "реализация "
        "тип "
        "константа "
        "связать "
        "изменяемый "
        "возврат "
        "условие "
        "альтернатива "
        "выбор "
        "область "
        "сырой "
        "арена "
        "сигнал "
        "асинхронно "
        "ожидать "
        "тест "
        "вычислить_при_сборке "
        "требует "
        "гарантирует "
        "небезопасно "
        "внешний "
        "где "
        "уничтожить "
        "для_каждого "
        "прервать "
        "продолжить "
        "отложить ";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    const size_t case_count = sizeof cases / sizeof cases[0];

    assert(reaper_lex(source, &tokens, &error));

    for (size_t index = 0; index < case_count; ++index) {
        assert(has(&tokens, cases[index].alias, REAPER_TOK_KEYWORD));
        assert(has_canonical(&tokens, cases[index].canonical));
    }

    reaper_tokens_free(&tokens);

    ReaperTokenArray unknown = {0};
    assert(reaper_lex("структуры", &unknown, &error));
    assert(has(&unknown, "структуры", REAPER_TOK_IDENTIFIER));

    reaper_tokens_free(&unknown);
}

static void test_utf8_token_byte_spans(void)
{
    const char *source = "é + 2";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex(source, &tokens, &error));
    assert(tokens.length == 4u);
    assert(tokens.items[0].byte_start == 0u);
    assert(tokens.items[0].byte_end == 2u);
    assert(tokens.items[1].byte_start == 3u);
    assert(tokens.items[1].byte_end == 4u);
    assert(tokens.items[2].byte_start == 5u);
    assert(tokens.items[2].byte_end == 6u);
    assert(tokens.items[3].kind == REAPER_TOK_EOF);
    assert(tokens.items[3].byte_start == 6u);
    assert(tokens.items[3].byte_end == 6u);

    reaper_tokens_free(&tokens);

    assert(reaper_lex("\"é\"", &tokens, &error));
    assert(tokens.items[0].kind == REAPER_TOK_STRING);
    assert(tokens.items[0].byte_start == 0u);
    assert(tokens.items[0].byte_end == 4u);
    assert(strcmp(tokens.items[0].text, "é") == 0);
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


static void test_rfs01_operator_lexing(void)
{
    const char *source = "node <> State flow a ~> b flow a >> b flow a << b contrast a || b contrast a ^^ b recover a <-root recover a ^core";
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_lex(source, &tokens, &error));
    assert(has(&tokens, "<>", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "~>", REAPER_TOK_OPERATOR));
    assert(has(&tokens, ">>", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "<<", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "||", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "^^", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "<-root", REAPER_TOK_OPERATOR));
    assert(has(&tokens, "^core", REAPER_TOK_OPERATOR));
    reaper_tokens_free(&tokens);
}


static void test_mood_modifier_families(void)
{
    static const char *const intensity[] = {
    "super",
    "ultra",
    "hyper",
    "mega",
    "supreme",
    "overdrive",
    "hypersonic",
    "colossal",
    "mammoth",
    "titan",
    "titanic",
    "monumental",
    "gargantuan",
    "cosmic",
    "astral",
    "celestial",
    "transcendent",
    "godlike",
    "mythic",
    "legendary",
    "epic",
    "heroic",
    "unstoppable",
    "invincible",
    "relentless",
    "ferocious",
    "furious",
    "blazing",
    "scorching",
    "volcanic",
    "seismic",
    "thunderous",
    "booming",
    "crushing",
    "heavyweight",
    "maximum",
    "maxed",
    "peak",
    "apex",
    "zenith",
    "prime",
    "sovereign",
    "alpha",
    "omega",
    "supercharged",
    "turbocharged",
    "amplified",
    "magnified",
    "high-voltage",
    "electric",
    "untamed"
    };
    static const char *const positive[] = {
    "happy",
    "joyful",
    "joyous",
    "cheerful",
    "merry",
    "jovial",
    "gleeful",
    "elated",
    "euphoric",
    "ecstatic",
    "blissful",
    "radiant",
    "sunny",
    "sunlit",
    "bright",
    "luminous",
    "beaming",
    "bubbly",
    "buoyant",
    "upbeat",
    "uplifting",
    "exuberant",
    "vibrant",
    "lively",
    "sprightly",
    "playful",
    "carefree",
    "lighthearted",
    "breezy",
    "warm",
    "golden",
    "festive",
    "celebratory",
    "jubilant",
    "triumphant",
    "hopeful",
    "optimistic",
    "grateful",
    "serene",
    "content",
    "tranquil",
    "peppy",
    "perky",
    "zesty",
    "sparkling",
    "shimmering",
    "feel-good",
    "heartwarming",
    "spirited",
    "vivacious",
    "sun-drenched"
    };
    static const char *const negative[] = {
    "sad",
    "melancholic",
    "melancholy",
    "sorrowful",
    "mournful",
    "woeful",
    "gloomy",
    "somber",
    "bleak",
    "dismal",
    "dreary",
    "forlorn",
    "desolate",
    "lonely",
    "lonesome",
    "isolated",
    "hollow",
    "empty",
    "numb",
    "heartbroken",
    "anguished",
    "grief-stricken",
    "tearful",
    "weeping",
    "wistful",
    "nostalgic",
    "regretful",
    "remorseful",
    "heavy-hearted",
    "downcast",
    "dejected",
    "despondent",
    "hopeless",
    "melancholia",
    "dirge-like",
    "elegiac",
    "lamenting",
    "plaintive",
    "bittersweet",
    "fading",
    "dim",
    "shadowed",
    "ashy",
    "cold",
    "frostbitten",
    "rain-soaked",
    "midnight",
    "brooding",
    "sullen",
    "morose",
    "tragic"
    };
    static const char *const compound[] = {"superhappy", "supersad"};

    for (size_t i = 0u; i < sizeof intensity / sizeof intensity[0]; ++i) {
        assert(reaper_mood_modifier_family(intensity[i]) == REAPER_MOOD_INTENSITY);
    }
    for (size_t i = 0u; i < sizeof positive / sizeof positive[0]; ++i) {
        assert(reaper_mood_modifier_family(positive[i]) == REAPER_MOOD_POSITIVE);
    }
    for (size_t i = 0u; i < sizeof negative / sizeof negative[0]; ++i) {
        assert(reaper_mood_modifier_family(negative[i]) == REAPER_MOOD_NEGATIVE);
    }
    for (size_t i = 0u; i < sizeof compound / sizeof compound[0]; ++i) {
        assert(reaper_mood_modifier_family(compound[i]) == REAPER_MOOD_COMPOUND);
    }
    assert(reaper_mood_modifier_family(NULL) == REAPER_MOOD_NONE);
    assert(reaper_mood_modifier_family("joyfull") == REAPER_MOOD_NONE);
    assert(reaper_mood_modifier_family("Happy") == REAPER_MOOD_NONE);

    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    assert(reaper_lex("ultra happy craft demo() { yield true }", &tokens, &error));
    assert(has(&tokens, "ultra", REAPER_TOK_IDENTIFIER));
    assert(has(&tokens, "happy", REAPER_TOK_IDENTIFIER));
    assert(has(&tokens, "craft", REAPER_TOK_KEYWORD));
    reaper_tokens_free(&tokens);
}

int main(void)
{
    test_mood_modifier_families();
    test_nested_brackets_precede_catalogue_operators();
    test_program();
    test_token_byte_spans();
    test_escape();
    test_bad_escape();
    test_unterminated();
    test_most_surface();
    test_most_operator_family();
    test_rfs01_operator_lexing();
    test_most_russian_vocabulary();
    test_most_extended_aliases();
    test_utf8_columns_count_codepoints();
    test_utf8_token_byte_spans();
    test_invalid_utf8_is_rejected();
    test_invalid_utf8_reports_line_and_column();
    test_source_size_limit_is_enforced();
    test_token_count_limit_is_enforced();

    puts("native lexer tests: 15 groups passed");
    return 0;
}

