#include "reaper/lexer.h"
#include "reaper/ast.h"
#include "reaper/parser_contract_generated.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int parse(const char *s,ReaperAst *a,ReaperParseError *e){ReaperTokenArray t={0};ReaperLexError le={{0},0,0};assert(reaper_lex(s,&t,&le));int ok=reaper_parse_expression(&t,a,e);reaper_tokens_free(&t);return ok;}
static int parse_v2(const char *s,ReaperAst *a,ReaperParseError *e){ReaperTokenArray t={0};ReaperLexError le={{0},0,0};assert(reaper_lex_expressive_v2(s,&t,&le));int ok=reaper_parse_expression_expressive_v2(&t,a,e);reaper_tokens_free(&t);return ok;}
static int parse_in_arena(
    const char *source,
    ReaperArena *arena,
    ReaperAst *ast,
    ReaperParseError *error)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    int result;

    assert(reaper_lex(source, &tokens, &lex_error));
    result = reaper_parse_expression_in_arena(&tokens, arena, ast, error);
    reaper_tokens_free(&tokens);
    return result;
}

static void arena_backed_parse_test(void)
{
    static const char source[] =
        "1 + 2 * 3 + 4 * 5 + 6 * 7 + 8 * 9 + 10 * 11 + 12 * 13";
    union {
        max_align_t alignment;
        unsigned char bytes[4096];
    } storage;
    ReaperArena arena;
    ReaperAst ordinary;
    ReaperAst borrowed;
    ReaperParseError error;

    assert(reaper_arena_init(&arena, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(parse(source, &ordinary, &error));
    assert(parse_in_arena(source, &arena, &borrowed, &error));
    assert(ordinary.length == borrowed.length);
    assert(ordinary.root == borrowed.root);
    assert(ordinary.source_bytes == borrowed.source_bytes);

    for (size_t index = 0u; index < ordinary.length; ++index) {
        const ReaperAstNode *left = &ordinary.items[index];
        const ReaperAstNode *right = &borrowed.items[index];

        assert(left->kind == right->kind);
        assert(left->left == right->left);
        assert(left->right == right->right);
        assert(strcmp(left->text, right->text) == 0);
        assert(left->line == right->line);
        assert(left->column == right->column);
        assert(left->byte_start == right->byte_start);
        assert(left->byte_end == right->byte_end);
    }

    reaper_ast_free(&ordinary);
    /* borrowed is arena-owned: intentionally do not call reaper_ast_free. */
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
}

static void arena_parse_failure_rolls_back(void)
{
    union {
        max_align_t alignment;
        unsigned char bytes[4096];
    } storage;
    ReaperArena arena;
    ReaperArenaMark before;
    ReaperArenaStats after;
    ReaperAst ast;
    ReaperParseError error;
    void *reserved = NULL;

    assert(reaper_arena_init(&arena, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 8u, 8u, &reserved) ==
           REAPER_MEMORY_OK);
    assert(reserved != NULL);
    memset(reserved, 0xA5, 8u);
    assert(reaper_arena_mark(&arena, &before) == REAPER_MEMORY_OK);
    assert(!parse_in_arena("1 + )", &arena, &ast, &error));
    assert(ast.items == NULL && ast.length == 0u);
    assert(reaper_arena_get_stats(&arena, &after) == REAPER_MEMORY_OK);
    assert(after.used == before.used);
    assert(after.allocation_count == before.allocation_count);
    for (size_t index = 0u; index < 8u; ++index) {
        assert(((const unsigned char *)reserved)[index] == 0xA5u);
    }
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
}

static void arena_capacity_failure_rolls_back(void)
{
    union {
        max_align_t alignment;
        unsigned char bytes[4096];
    } storage;
    const size_t capacity = sizeof(ReaperAstNode) * 16u + 1u;
    ReaperArena arena;
    ReaperArenaStats stats;
    ReaperAst ast;
    ReaperParseError error;

    assert(capacity <= sizeof(storage.bytes));
    assert(reaper_arena_init(&arena, storage.bytes, capacity) ==
           REAPER_MEMORY_OK);
    assert(!parse_in_arena("1 + 2", &arena, &ast, &error));
    assert(ast.items == NULL && ast.length == 0u);
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == 0u);
    assert(stats.allocation_count == 0u);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
}

static void arena_parse_rejects_uninitialized_arena(void)
{
    ReaperArena arena = {0};
    ReaperAst ast;
    ReaperParseError error;

    assert(!parse_in_arena("1 + 2", &arena, &ast, &error));
    assert(ast.items == NULL && ast.length == 0u);
    assert(strstr(error.message, "invalid arena state") != NULL);
}

static void invalid_input_clears_ast_test(void)
{
    ReaperAst ast = {0};
    ReaperParseError error = {{0}, 0u, 0u};

    assert(!reaper_parse_expression(NULL, &ast, &error));
    assert(ast.items == NULL);
    assert(ast.length == 0u);
    assert(ast.capacity == 0u);
    assert(ast.root == REAPER_AST_NO_NODE);
    assert(ast.source_bytes == 0u);
    assert(error.message[0] != '\\0');
}

static void precedence_test(void){ReaperAst a;ReaperParseError e;assert(parse("1 + 2 * 3",&a,&e));assert(a.length==5);assert(!strcmp(a.items[a.root].text,"+"));assert(!strcmp(a.items[a.items[a.root].right].text,"*"));reaper_ast_free(&a);}
static void power_test(void){ReaperAst a;ReaperParseError e;assert(parse("2 ** 3 ** 4",&a,&e));assert(!strcmp(a.items[a.root].text,"**"));assert(!strcmp(a.items[a.items[a.root].right].text,"**"));reaper_ast_free(&a);}
static void bridge_test(void){ReaperAst a;ReaperParseError e;assert(parse("значение :: обработать ?? 7",&a,&e));assert(a.items[a.root].kind==REAPER_AST_BINARY);assert(!strcmp(a.items[a.root].text,"::"));reaper_ast_free(&a);}
static void legacy_flow_test(void){
 ReaperTokenArray tokens={0};ReaperLexError lex_error={{0},0u,0u};
 assert(!reaper_lex("1 |> f",&tokens,&lex_error));
 assert(tokens.length==0u);
 assert(strstr(lex_error.message,"use '::'")!=NULL);
}
static void literal_test(void){ReaperAst a;ReaperParseError e;assert(parse("true",&a,&e));assert(a.items[a.root].kind==REAPER_AST_BOOLEAN);assert(!strcmp(a.items[a.root].text,"true"));reaper_ast_free(&a);assert(parse("истина",&a,&e));assert(a.items[a.root].kind==REAPER_AST_BOOLEAN);assert(!strcmp(a.items[a.root].text,"true"));reaper_ast_free(&a);assert(parse("ничего",&a,&e));assert(a.items[a.root].kind==REAPER_AST_NULL);assert(!strcmp(a.items[a.root].text,"nothing"));reaper_ast_free(&a);assert(parse("\"мост\"",&a,&e));assert(a.items[a.root].kind==REAPER_AST_STRING);reaper_ast_free(&a);}
static void most_boolean_operator_test(void){
 ReaperAst english,russian;ReaperParseError e;
 assert(parse("true and not false",&english,&e));
 assert(parse("истина и не ложь",&russian,&e));
 const ReaperAstNode *en=&english.items[english.root],*ru=&russian.items[russian.root];
 assert(en->kind==REAPER_AST_BINARY&&ru->kind==REAPER_AST_BINARY);
 assert(!strcmp(en->text,"and")&&!strcmp(ru->text,"and"));
 assert(english.items[en->left].kind==REAPER_AST_BOOLEAN);
 assert(russian.items[ru->left].kind==REAPER_AST_BOOLEAN);
 assert(!strcmp(english.items[en->left].text,russian.items[ru->left].text));
 assert(english.items[en->right].kind==REAPER_AST_UNARY);
 assert(russian.items[ru->right].kind==REAPER_AST_UNARY);
 assert(!strcmp(english.items[en->right].text,"not"));
 assert(!strcmp(russian.items[ru->right].text,"not"));
 assert(!strcmp(english.items[english.items[en->right].left].text,
                russian.items[russian.items[ru->right].left].text));
 reaper_ast_free(&english);reaper_ast_free(&russian);
}
static void trailing_test(void){ReaperAst a;ReaperParseError e;assert(!parse("1 2",&a,&e));assert(strstr(e.message,"unexpected token"));}
static void paren_test(void){ReaperAst a;ReaperParseError e;assert(!parse("(1 + 2",&a,&e));assert(strstr(e.message,"expected ')'"));}
static void nesting_limit_test(void){
 char accepted[2u*255u+2u];
 char rejected[2u*256u+2u];
 size_t accepted_size=255u,rejected_size=256u;
 ReaperAst ast;ReaperParseError error;
 for(size_t i=0u;i<accepted_size;i++)accepted[i]='(';
 accepted[accepted_size]='1';
 for(size_t i=0u;i<accepted_size;i++)accepted[accepted_size+1u+i]=')';
 accepted[2u*accepted_size+1u]='\0';
 assert(parse(accepted,&ast,&error));
 reaper_ast_free(&ast);

 for(size_t i=0u;i<rejected_size;i++)rejected[i]='(';
 rejected[rejected_size]='1';
 for(size_t i=0u;i<rejected_size;i++)rejected[rejected_size+1u+i]=')';
 rejected[2u*rejected_size+1u]='\0';
 assert(!parse(rejected,&ast,&error));
 assert(strstr(error.message,"nesting limit")!=NULL);
 assert(ast.items==NULL&&ast.length==0u);
}
static void byte_span_test(void){
 ReaperAst a;ReaperParseError e;
 assert(parse("é + 2",&a,&e));
 assert(a.source_bytes==6u);
 assert(a.items[a.root].byte_start==0u);
 assert(a.items[a.root].byte_end==6u);
 assert(a.items[a.root].line==1u);
 assert(a.items[a.root].column==3u);
 assert(a.items[a.items[a.root].left].byte_start==0u);
 assert(a.items[a.items[a.root].left].byte_end==2u);
 assert(a.items[a.items[a.root].right].byte_start==5u);
 assert(a.items[a.items[a.root].right].byte_end==6u);
 reaper_ast_free(&a);
 assert(parse("(é + 2)",&a,&e));
 assert(a.source_bytes==8u);
 assert(a.items[a.root].byte_start==0u);
 assert(a.items[a.root].byte_end==8u);
 reaper_ast_free(&a);
}
static void json_test(void){
 ReaperAst a;ReaperParseError e;assert(parse("value + \"a\\\"b\"",&a,&e));
 FILE *f=tmpfile();assert(f);assert(reaper_ast_write_json(&a,f));assert(fflush(f)==0);assert(fseek(f,0,SEEK_SET)==0);
 char b[1024];size_t n=fread(b,1,sizeof b-1,f);b[n]='\0';
 assert(strstr(b,"\"kind\":\"binary\""));assert(strstr(b,"\"text\":\"a\\\"b\""));
 assert(strstr(b,"\"source_bytes\":"));assert(strstr(b,"\"byte_start\":"));assert(strstr(b,"\"byte_end\":"));
 fclose(f);reaper_ast_free(&a);
}
static void zdmo_operator_associativity_test(void)
{
 ReaperAst ast;ReaperParseError error;
 assert(parse("a =+ b =+ c",&ast,&error));
 assert(!strcmp(ast.items[ast.root].text,"=+"));
 assert(!strcmp(ast.items[ast.items[ast.root].right].text,"=+"));
 reaper_ast_free(&ast);
 assert(parse("a =$= b =$= c",&ast,&error));
 assert(!strcmp(ast.items[ast.root].text,"=$="));
 assert(!strcmp(ast.items[ast.items[ast.root].right].text,"=$="));
 reaper_ast_free(&ast);
}

static void expressive_v2_parser_test(void)
{
    ReaperAst ast;
    ReaperParseError error;

    assert(parse_v2("1 ..< 4", &ast, &error));
    assert(ast.items[ast.root].kind == REAPER_AST_BINARY);
    assert(strcmp(ast.items[ast.root].text, "..<") == 0);
    reaper_ast_free(&ast);

    assert(parse_v2("1 ..= 4", &ast, &error));
    assert(strcmp(ast.items[ast.root].text, "..=") == 0);
    reaper_ast_free(&ast);

    assert(parse_v2("1 .. 4", &ast, &error));
    assert(strcmp(ast.items[ast.root].text, "..") == 0);
    reaper_ast_free(&ast);

    assert(parse_v2("a ?? b ?? c", &ast, &error));
    assert(strcmp(ast.items[ast.root].text, "??") == 0);
    assert(strcmp(ast.items[ast.items[ast.root].right].text, "??") == 0);
    reaper_ast_free(&ast);

    assert(parse_v2("-2 ** 2", &ast, &error));
    assert(ast.items[ast.root].kind == REAPER_AST_UNARY);
    assert(ast.items[ast.items[ast.root].left].kind == REAPER_AST_BINARY);
    assert(strcmp(ast.items[ast.items[ast.root].left].text, "**") == 0);
    reaper_ast_free(&ast);

    assert(!parse("1 ..< 4", &ast, &error));
    assert(!parse_v2("1 ..< 2 ..= 3", &ast, &error));
}

static void zdmo_operator_precedence_test(void)
{
 ReaperAst a;ReaperParseError e;
 assert(parse("24 +- 24",&a,&e));
 assert(a.items[a.root].kind==REAPER_AST_BINARY);
 assert(!strcmp(a.items[a.root].text,"+-"));
 reaper_ast_free(&a);
 assert(parse("17 -- 5",&a,&e));
 assert(!strcmp(a.items[a.root].text,"--"));
 reaper_ast_free(&a);
 assert(parse("8 =+ 1",&a,&e));
 assert(!strcmp(a.items[a.root].text,"=+"));
 reaper_ast_free(&a);
 assert(parse("9 =$= 2",&a,&e));
 assert(!strcmp(a.items[a.root].text,"=$="));
 reaper_ast_free(&a);
}

static void generated_contract_order_test(void)
{
    const int pipeline = reaper_contract_precedence("::", 1);
    const int logical_or = reaper_contract_precedence("or", 1);
    const int logical_and = reaper_contract_precedence("and", 1);
    const int equality = reaper_contract_precedence("==", 1);
    const int membership = reaper_contract_precedence("in", 1);
    const int concat = reaper_contract_precedence("++", 1);
    const int sum = reaper_contract_precedence("+", 1);
    const int product = reaper_contract_precedence("*", 1);
    const int power = reaper_contract_precedence("**", 1);

    assert(pipeline > 0);
    assert(pipeline < logical_or);
    assert(logical_or < logical_and);
    assert(logical_and < equality);
    assert(equality <= membership);
    assert(membership < concat);
    assert(concat < sum);
    assert(sum < product);
    assert(product < power);
    assert(reaper_contract_right_associative("**", 1));
    assert(reaper_contract_right_associative("??", 1));
    assert(!reaper_contract_right_associative("+", 1));
}

int main(void){expressive_v2_parser_test();zdmo_operator_precedence_test();zdmo_operator_associativity_test();generated_contract_order_test();invalid_input_clears_ast_test();precedence_test();power_test();bridge_test();legacy_flow_test();literal_test();trailing_test();paren_test();nesting_limit_test();byte_span_test();json_test();puts("native parser tests: 13 groups passed");return 0;}
