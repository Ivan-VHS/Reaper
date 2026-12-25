#include "reaper/lexer.h"
#include "reaper/typed_expression.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static int parse_expression(const char *source, ReaperAst *ast) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    int result;
    if (!reaper_lex(source, &tokens, &lex_error)) return 0;
    result = reaper_parse_expression(&tokens, ast, &parse_error);
    reaper_tokens_free(&tokens);
    return result;
}

static void test_checked_integer_expression_types_and_spans(void) {
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;
    const char *source = "12 + 30";

    assert(parse_expression(source, &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.root == ast.root);
    assert(typed.items[typed.root].type == REAPER_SEM_TYPE_I64);
    assert(typed.items[typed.root].kind == REAPER_TYPED_I64_ADD_CHECKED);
    assert(typed.items[typed.root].effects == REAPER_TYPED_EFFECT_PANIC);
    assert(typed.items[typed.root].byte_start == 0u);
    assert(typed.items[typed.root].byte_end == strlen(source));
    assert(strcmp(reaper_semantic_type_name(typed.items[typed.root].type), "i64") == 0);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);
}

static void test_utf8_byte_spans_survive_typed_expression(void) {
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;
    const char *source = "7 + 8";

    assert(parse_expression(source, &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].byte_start == 0u);
    assert(typed.items[typed.root].byte_end == 5u);
    assert(typed.items[typed.items[typed.root].left].byte_start == 0u);
    assert(typed.items[typed.items[typed.root].left].byte_end == 1u);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);

    source = "\"é\"";
    assert(parse_expression(source, &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.source_bytes == 4u);
    assert(typed.items[typed.root].byte_start == 0u);
    assert(typed.items[typed.root].byte_end == 4u);
    assert(strcmp(typed.items[typed.root].text_value, "é") == 0);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);
}

static void test_scalar_literal_types(void) {
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;

    assert(parse_expression("true", &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].type == REAPER_SEM_TYPE_BOOL);
    assert(typed.items[typed.root].kind == REAPER_TYPED_BOOL_CONSTANT);
    assert(typed.items[typed.root].bool_value == 1u);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);

    assert(parse_expression("3.25", &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].type == REAPER_SEM_TYPE_F64);
    assert(typed.items[typed.root].kind == REAPER_TYPED_F64_CONSTANT);
    assert(typed.items[typed.root].f64_value > 3.2 &&
           typed.items[typed.root].f64_value < 3.3);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);

    assert(parse_expression("\"hello\"", &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].type == REAPER_SEM_TYPE_TEXT);
    assert(strcmp(typed.items[typed.root].text_value, "hello") == 0);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);
}

static void test_unary_typed_operations(void) {
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;

    assert(parse_expression("-5", &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].kind == REAPER_TYPED_I64_NEGATE);
    assert(typed.items[typed.root].type == REAPER_SEM_TYPE_I64);
    assert((typed.items[typed.root].effects & REAPER_TYPED_EFFECT_PANIC) != 0u);
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);
}

static void test_implicit_conversions_and_unknown_symbols_are_rejected(void) {
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;

    assert(parse_expression("1 + true", &ast));
    assert(!reaper_typecheck_expression(&ast, &typed, &error));
    assert(error.status == REAPER_TYPECHECK_TYPE_MISMATCH);
    reaper_ast_free(&ast);

    assert(parse_expression("\"a\" + \"b\"", &ast));
    assert(!reaper_typecheck_expression(&ast, &typed, &error));
    assert(error.status == REAPER_TYPECHECK_TYPE_MISMATCH);
    reaper_ast_free(&ast);

    assert(parse_expression("unbound_name", &ast));
    assert(!reaper_typecheck_expression(&ast, &typed, &error));
    assert(error.status == REAPER_TYPECHECK_UNRESOLVED_IDENTIFIER);
    reaper_ast_free(&ast);
}

static void test_invalid_ast_source_span_is_rejected(void) {
    ReaperAstNode node = {
        .kind = REAPER_AST_INTEGER,
        .left = REAPER_AST_NO_NODE,
        .right = REAPER_AST_NO_NODE,
        .text = "1",
        .line = 1u,
        .column = 1u,
        .byte_start = 0u,
        .byte_end = 2u
    };
    ReaperAst ast = {
        .items = &node,
        .length = 1u,
        .capacity = 1u,
        .root = 0u,
        .source_bytes = 1u
    };
    ReaperTypedExpression typed;
    ReaperTypecheckError error;
    assert(!reaper_typecheck_expression(&ast, &typed, &error));
    assert(error.status == REAPER_TYPECHECK_INVALID_AST);
}

static void test_signed_i64_minimum_literal(void) {
    const char *source = "-9223372036854775808";
    ReaperAst ast;
    ReaperTypedExpression typed;
    ReaperTypecheckError error;

    assert(parse_expression(source, &ast));
    assert(reaper_typecheck_expression(&ast, &typed, &error));
    assert(typed.items[typed.root].kind == REAPER_TYPED_I64_CONSTANT);
    assert(typed.items[typed.root].i64_value == INT64_MIN);
    assert(typed.items[typed.root].byte_start == 0u);
    assert(typed.items[typed.root].byte_end == strlen(source));
    reaper_typed_expression_free(&typed);
    reaper_ast_free(&ast);

    source = "9223372036854775808";
    assert(parse_expression(source, &ast));
    assert(!reaper_typecheck_expression(&ast, &typed, &error));
    assert(error.status == REAPER_TYPECHECK_INVALID_LITERAL);
    reaper_ast_free(&ast);
}

int main(void) {
    test_checked_integer_expression_types_and_spans();
    test_utf8_byte_spans_survive_typed_expression();
    test_scalar_literal_types();
    test_unary_typed_operations();
    test_implicit_conversions_and_unknown_symbols_are_rejected();
    test_invalid_ast_source_span_is_rejected();
    test_signed_i64_minimum_literal();
    puts("native typed expression tests: 7 groups passed");
    return 0;
}
