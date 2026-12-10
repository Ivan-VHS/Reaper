#include "reaper/ast.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Parser {
    const ReaperTokenArray *tokens;
    size_t pos;
    unsigned depth;
    ReaperAst *ast;
    ReaperParseError *error;
} Parser;

static const ReaperToken *peek(const Parser *parser) {
    if (parser == NULL || parser->tokens == NULL ||
        parser->pos >= parser->tokens->length) return NULL;
    return &parser->tokens->items[parser->pos];
}

static int token_is(const Parser *parser, const char *text) {
    const ReaperToken *token = peek(parser);
    return token != NULL && text != NULL && strcmp(token->text, text) == 0;
}

static int set_error(Parser *parser, const char *message) {
    if (parser != NULL && parser->error != NULL &&
        parser->error->message[0] == '\0') {
        const ReaperToken *token = peek(parser);
        if (token == NULL && parser->tokens != NULL &&
            parser->tokens->length != 0U)
            token = &parser->tokens->items[parser->tokens->length - 1U];
        (void)snprintf(parser->error->message,
            sizeof parser->error->message, "%s",
            message != NULL ? message : "parser error");
        parser->error->line = token != NULL ? token->line : 1U;
        parser->error->column = token != NULL ? token->column : 1U;
    }
    return 0;
}

static char *copy_text(const char *text) {
    size_t length;
    char *copy;
    if (text == NULL) text = "";
    length = strlen(text);
    if (length == SIZE_MAX) return NULL;
    copy = malloc(length + 1U);
    if (copy == NULL) return NULL;
    memcpy(copy, text, length + 1U);
    return copy;
}

static uint32_t add_node(
    Parser *parser,
    ReaperAstKind kind,
    const char *text,
    uint32_t left,
    uint32_t right,
    size_t line,
    size_t column,
    size_t byte_start,
    size_t byte_end
) {
    size_t next_capacity;
    ReaperAstNode *next_items;
    char *owned_text;

    if (parser == NULL || parser->ast == NULL ||
        parser->ast->length >= UINT32_MAX ||
        byte_start > byte_end || byte_end > parser->ast->source_bytes)
        return REAPER_AST_NO_NODE;

    if (parser->ast->length == parser->ast->capacity) {
        next_capacity = parser->ast->capacity == 0U
            ? 16U : parser->ast->capacity * 2U;
        if (next_capacity < parser->ast->capacity ||
            next_capacity > SIZE_MAX / sizeof *parser->ast->items)
            return REAPER_AST_NO_NODE;
        next_items = realloc(parser->ast->items,
            next_capacity * sizeof *parser->ast->items);
        if (next_items == NULL) return REAPER_AST_NO_NODE;
        parser->ast->items = next_items;
        parser->ast->capacity = next_capacity;
    }

    owned_text = copy_text(text);
    if (owned_text == NULL) return REAPER_AST_NO_NODE;

    {
        const uint32_t id = (uint32_t)parser->ast->length;
        parser->ast->items[parser->ast->length++] = (ReaperAstNode){
            .kind = kind,
            .left = left,
            .right = right,
            .text = owned_text,
            .line = line,
            .column = column,
            .byte_start = byte_start,
            .byte_end = byte_end
        };
        return id;
    }
}

static int precedence(const char *text) {
    if (strcmp(text, "::") == 0) return 1;
    if (strcmp(text, "??") == 0) return 2;
    if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
    if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
    if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
    if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 ||
        strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0) return 6;
    if (strcmp(text, "|") == 0) return 7;
    if (strcmp(text, "^") == 0) return 8;
    if (strcmp(text, "&") == 0) return 9;
    if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 10;
    if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 ||
        strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 11;
    if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 ||
        strcmp(text, "%") == 0 || strcmp(text, "//") == 0) return 12;
    if (strcmp(text, "**") == 0) return 13;
    return 0;
}

static uint32_t parse_bp(Parser *parser, int min_binding_power);

static int reserve_ids(uint32_t **items, size_t *capacity, size_t count) {
    size_t next_capacity;
    uint32_t *next_items;
    if (items == NULL || capacity == NULL) return 0;
    if (count < *capacity) return 1;
    next_capacity = *capacity == 0U ? 8U : *capacity * 2U;
    if (next_capacity < *capacity ||
        next_capacity > SIZE_MAX / sizeof **items) return 0;
    next_items = realloc(*items, next_capacity * sizeof **items);
    if (next_items == NULL) return 0;
    *items = next_items;
    *capacity = next_capacity;
    return 1;
}

static uint32_t build_sequence(
    Parser *parser,
    const uint32_t *items,
    size_t count
) {
    uint32_t next = REAPER_AST_NO_NODE;
    for (size_t i = count; i > 0U; --i) {
        const uint32_t child_id = items[i - 1U];
        const ReaperAstNode *child;
        size_t byte_end;
        size_t line;
        size_t column;
        if (child_id >= parser->ast->length) return REAPER_AST_NO_NODE;
        child = &parser->ast->items[child_id];
        byte_end = next == REAPER_AST_NO_NODE
            ? child->byte_end : parser->ast->items[next].byte_end;
        line = child->line;
        column = child->column;
        next = add_node(parser, REAPER_AST_SEQUENCE, "",
            child_id, next, line, column, child->byte_start, byte_end);
        if (next == REAPER_AST_NO_NODE) {
            (void)set_error(parser, "out of memory building AST sequence");
            return next;
        }
    }
    return next;
}

static uint32_t parse_delimited_values(Parser *parser, const char *closing) {
    uint32_t *values = NULL;
    size_t count = 0U;
    size_t capacity = 0U;
    uint32_t sequence;
    size_t start_byte = 0U;

    if (token_is(parser, closing)) return REAPER_AST_NO_NODE;
    for (;;) {
        uint32_t value = parse_bp(parser, 1);
        if (value == REAPER_AST_NO_NODE) {
            free(values);
            return value;
        }
        if (!reserve_ids(&values, &capacity, count)) {
            free(values);
            (void)set_error(parser, "out of memory collecting expression values");
            return REAPER_AST_NO_NODE;
        }
        values[count++] = value;
        if (token_is(parser, ",")) {
            ++parser->pos;
            if (token_is(parser, closing)) break;
            continue;
        }
        break;
    }

    sequence = build_sequence(parser, values, count);
    free(values);
    if (sequence == REAPER_AST_NO_NODE && count != 0U) return sequence;
    (void)start_byte;
    return sequence;
}

static uint32_t parse_primary(Parser *parser) {
    const ReaperToken *token = peek(parser);
    ReaperAstKind kind;
    uint32_t id;

    if (token == NULL) {
        (void)set_error(parser, "expected an expression");
        return REAPER_AST_NO_NODE;
    }

    {
        const char *canonical = reaper_token_canonical_text(token);
        const int is_unary_operator =
            strcmp(token->text, "-") == 0 ||
            strcmp(token->text, "+") == 0 ||
            strcmp(token->text, "!") == 0 ||
            strcmp(token->text, "~") == 0 ||
            (token->kind == REAPER_TOK_KEYWORD &&
             strcmp(canonical, "not") == 0);
        if (is_unary_operator) {
        char *operator_text = copy_text(canonical);
        const size_t line = token->line;
        const size_t column = token->column;
        const size_t byte_start = token->byte_start;
        uint32_t operand;
        if (operator_text == NULL) {
            (void)set_error(parser, "out of memory copying unary operator");
            return REAPER_AST_NO_NODE;
        }
        ++parser->pos;
        operand = parse_bp(parser, 10);
        if (operand == REAPER_AST_NO_NODE) {
            free(operator_text);
            return operand;
        }
        id = add_node(parser, REAPER_AST_UNARY, operator_text, operand,
            REAPER_AST_NO_NODE, line, column, byte_start,
            parser->ast->items[operand].byte_end);
        free(operator_text);
        if (id == REAPER_AST_NO_NODE)
            (void)set_error(parser, "out of memory building unary expression");
        return id;
        }
    }

    if (token_is(parser, "(")) {
        const size_t byte_start = token->byte_start;
        const size_t line = token->line;
        const size_t column = token->column;
        uint32_t expression;
        ++parser->pos;
        expression = parse_bp(parser, 1);
        if (expression == REAPER_AST_NO_NODE) return expression;
        if (!token_is(parser, ")")) {
            (void)set_error(parser, "expected ')' to close expression");
            return REAPER_AST_NO_NODE;
        }
        token = peek(parser);
        parser->ast->items[expression].byte_start = byte_start;
        parser->ast->items[expression].byte_end = token->byte_end;
        parser->ast->items[expression].line = line;
        parser->ast->items[expression].column = column;
        ++parser->pos;
        return expression;
    }

    if (token_is(parser, "[")) {
        const size_t byte_start = token->byte_start;
        const size_t line = token->line;
        const size_t column = token->column;
        uint32_t sequence;
        size_t byte_end;
        ++parser->pos;
        sequence = parse_delimited_values(parser, "]");
        if (parser->error != NULL && parser->error->message[0] != '\0')
            return REAPER_AST_NO_NODE;
        if (!token_is(parser, "]")) {
            (void)set_error(parser, "expected ']' to close list literal");
            return REAPER_AST_NO_NODE;
        }
        token = peek(parser);
        byte_end = token->byte_end;
        ++parser->pos;
        id = add_node(parser, REAPER_AST_LIST, "", sequence,
            REAPER_AST_NO_NODE, line, column, byte_start, byte_end);
        if (id == REAPER_AST_NO_NODE)
            (void)set_error(parser, "out of memory building list literal");
        return id;
    }

    if (token->kind == REAPER_TOK_CATALOG_OPERATOR) {
        (void)set_error(parser,
            "catalogue operator is reserved; executable semantics are not registered");
        return REAPER_AST_NO_NODE;
    }
    if (token->kind == REAPER_TOK_NUMBER)
        kind = strchr(token->text, '.') != NULL
            ? REAPER_AST_DECIMAL : REAPER_AST_INTEGER;
    else if (token->kind == REAPER_TOK_STRING)
        kind = REAPER_AST_STRING;
    else if (token->kind == REAPER_TOK_IDENTIFIER)
        kind = REAPER_AST_IDENTIFIER;
    else if (token->kind == REAPER_TOK_KEYWORD &&
        (strcmp(reaper_token_canonical_text(token), "true") == 0 ||
         strcmp(reaper_token_canonical_text(token), "false") == 0))
        kind = REAPER_AST_BOOLEAN;
    else if (token->kind == REAPER_TOK_KEYWORD &&
        strcmp(reaper_token_canonical_text(token), "nothing") == 0)
        kind = REAPER_AST_NULL;
    else {
        (void)set_error(parser,
            "expected a literal, identifier, list, or parenthesized expression");
        return REAPER_AST_NO_NODE;
    }

    id = add_node(parser, kind,
        token->kind == REAPER_TOK_KEYWORD
            ? reaper_token_canonical_text(token) : token->text,
        REAPER_AST_NO_NODE, REAPER_AST_NO_NODE,
        token->line, token->column, token->byte_start, token->byte_end);
    if (id == REAPER_AST_NO_NODE) {
        (void)set_error(parser, "out of memory building AST");
        return id;
    }
    ++parser->pos;
    return id;
}

static uint32_t parse_bp(Parser *parser, int min_binding_power) {
    uint32_t lhs;
    if (++parser->depth > REAPER_PARSE_MAX_DEPTH) {
        --parser->depth;
        (void)set_error(parser, "expression nesting limit exceeded");
        return REAPER_AST_NO_NODE;
    }

    lhs = parse_primary(parser);
    if (lhs == REAPER_AST_NO_NODE) {
        --parser->depth;
        return lhs;
    }

    for (;;) {
        const ReaperToken *token = peek(parser);
        if (token == NULL) break;

        /* Postfix calls and indexing bind more tightly than every infix op. */
        if (strcmp(token->text, "(") == 0) {
            const size_t line = parser->ast->items[lhs].line;
            const size_t column = parser->ast->items[lhs].column;
            const size_t byte_start = parser->ast->items[lhs].byte_start;
            uint32_t arguments;
            size_t byte_end;
            ++parser->pos;
            arguments = parse_delimited_values(parser, ")");
            if (parser->error != NULL && parser->error->message[0] != '\0') {
                --parser->depth;
                return REAPER_AST_NO_NODE;
            }
            if (!token_is(parser, ")")) {
                --parser->depth;
                (void)set_error(parser, "expected ')' after call arguments");
                return REAPER_AST_NO_NODE;
            }
            token = peek(parser);
            byte_end = token->byte_end;
            ++parser->pos;
            lhs = add_node(parser, REAPER_AST_CALL, "", lhs, arguments,
                line, column, byte_start, byte_end);
            if (lhs == REAPER_AST_NO_NODE) {
                --parser->depth;
                (void)set_error(parser, "out of memory building call expression");
                return lhs;
            }
            continue;
        }

        if (strcmp(token->text, "[") == 0) {
            const size_t line = parser->ast->items[lhs].line;
            const size_t column = parser->ast->items[lhs].column;
            const size_t byte_start = parser->ast->items[lhs].byte_start;
            uint32_t index;
            size_t byte_end;
            ++parser->pos;
            index = parse_bp(parser, 1);
            if (index == REAPER_AST_NO_NODE) {
                --parser->depth;
                return index;
            }
            if (!token_is(parser, "]")) {
                --parser->depth;
                (void)set_error(parser, "expected ']' after index expression");
                return REAPER_AST_NO_NODE;
            }
            token = peek(parser);
            byte_end = token->byte_end;
            ++parser->pos;
            lhs = add_node(parser, REAPER_AST_INDEX, "", lhs, index,
                line, column, byte_start, byte_end);
            if (lhs == REAPER_AST_NO_NODE) {
                --parser->depth;
                (void)set_error(parser, "out of memory building index expression");
                return lhs;
            }
            continue;
        }

        if (token->kind == REAPER_TOK_CATALOG_OPERATOR) {
            --parser->depth;
            (void)set_error(parser,
                "catalogue operator is reserved; executable semantics are not registered");
            return REAPER_AST_NO_NODE;
        }
        /* Keep |> distinct from bitwise OR in this expression frontend. */
        if (strcmp(token->text, "|") == 0 &&
            parser->pos + 1U < parser->tokens->length &&
            strcmp(parser->tokens->items[parser->pos + 1U].text, ">") == 0)
            break;

        {
            const char *canonical_operator =
                token->kind == REAPER_TOK_KEYWORD
                    ? reaper_token_canonical_text(token) : token->text;
            const int binding_power = precedence(canonical_operator);
            char *operator_text;
            uint32_t rhs;
            uint32_t combined;
            size_t line;
            size_t column;
            size_t byte_start;
            size_t byte_end;
            if (binding_power < min_binding_power || binding_power == 0) break;

            operator_text = copy_text(canonical_operator);
            if (operator_text == NULL) {
                --parser->depth;
                (void)set_error(parser, "out of memory copying binary operator");
                return REAPER_AST_NO_NODE;
            }
            line = token->line;
            column = token->column;
            byte_start = parser->ast->items[lhs].byte_start;
            ++parser->pos;
            rhs = parse_bp(parser,
                binding_power + (strcmp(canonical_operator, "**") == 0 ? 0 : 1));
            if (rhs == REAPER_AST_NO_NODE) {
                free(operator_text);
                --parser->depth;
                return rhs;
            }
            byte_end = parser->ast->items[rhs].byte_end;
            combined = add_node(parser, REAPER_AST_BINARY, operator_text,
                lhs, rhs, line, column, byte_start, byte_end);
            free(operator_text);
            if (combined == REAPER_AST_NO_NODE) {
                --parser->depth;
                (void)set_error(parser, "out of memory building binary expression");
                return combined;
            }
            lhs = combined;
        }
    }

    --parser->depth;
    return lhs;
}

int reaper_parse_expression_with_source(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperAst *out,
    ReaperParseError *error
) {
    Parser parser;
    (void)source_id;

    if (out != NULL) {
        memset(out, 0, sizeof *out);
        out->root = REAPER_AST_NO_NODE;
    }
    if (error != NULL) memset(error, 0, sizeof *error);
    if (out == NULL || tokens == NULL || tokens->items == NULL ||
        tokens->length == 0U) {
        if (error != NULL) {
            (void)snprintf(error->message, sizeof error->message,
                "tokens and output are required");
            error->line = 1U;
            error->column = 1U;
        }
        return 0;
    }

    out->source_bytes = tokens->items[tokens->length - 1U].byte_end;
    parser = (Parser){tokens, 0U, 0U, out, error};
    out->root = parse_bp(&parser, 1);
    if (out->root == REAPER_AST_NO_NODE) {
        reaper_ast_free(out);
        return 0;
    }

    while (parser.pos < tokens->length &&
        tokens->items[parser.pos].kind == REAPER_TOK_NEWLINE)
        ++parser.pos;
    if (parser.pos >= tokens->length ||
        tokens->items[parser.pos].kind != REAPER_TOK_EOF) {
        (void)set_error(&parser, "unexpected token after expression");
        reaper_ast_free(out);
        return 0;
    }
    return 1;
}

int reaper_parse_expression(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error
) {
    return reaper_parse_expression_with_source(tokens, 0U, out, error);
}

void reaper_ast_free(ReaperAst *ast) {
    if (ast == NULL) return;
    for (size_t i = 0U; i < ast->length; ++i) free(ast->items[i].text);
    free(ast->items);
    memset(ast, 0, sizeof *ast);
    ast->root = REAPER_AST_NO_NODE;
}

const char *reaper_ast_kind_name(ReaperAstKind kind) {
    switch (kind) {
    case REAPER_AST_INTEGER: return "integer";
    case REAPER_AST_DECIMAL: return "decimal";
    case REAPER_AST_STRING: return "string";
    case REAPER_AST_BOOLEAN: return "boolean";
    case REAPER_AST_NULL: return "null";
    case REAPER_AST_IDENTIFIER: return "identifier";
    case REAPER_AST_UNARY: return "unary";
    case REAPER_AST_BINARY: return "binary";
    case REAPER_AST_CALL: return "call";
    case REAPER_AST_LIST: return "list";
    case REAPER_AST_INDEX: return "index";
    case REAPER_AST_SEQUENCE: return "sequence";
    case REAPER_AST_PROGRAM: return "program";
    case REAPER_AST_BLOCK: return "block";
    case REAPER_AST_DECLARE_IMMUTABLE: return "declare-immutable";
    case REAPER_AST_DECLARE_MUTABLE: return "declare-mutable";
    case REAPER_AST_CHANGE: return "change";
    case REAPER_AST_FUNCTION: return "function";
    case REAPER_AST_EMIT: return "emit";
    case REAPER_AST_YIELD: return "yield";
    case REAPER_AST_WHEN: return "when";
    case REAPER_AST_EACH: return "each";
    case REAPER_AST_WHILE: return "while";
    case REAPER_AST_EXPRESSION_STATEMENT: return "expression-statement";
    default: return "invalid";
    }
}
