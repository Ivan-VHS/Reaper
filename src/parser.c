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
    ReaperArena *arena;
    int expressive_v2;
} Parser;

static void clear_ast(ReaperAst *ast)
{
    if (ast == NULL) {
        return;
    }
    memset(ast, 0, sizeof(*ast));
    ast->root = REAPER_AST_NO_NODE;
}

static int set_error(Parser *parser, const char *message)
{
    if (parser->error != NULL) {
        size_t index = parser->pos < parser->tokens->length
            ? parser->pos
            : parser->tokens->length - 1u;
        const ReaperToken *token = &parser->tokens->items[index];

        (void)snprintf(
            parser->error->message,
            sizeof(parser->error->message),
            "%s",
            message
        );
        parser->error->line = token->line;
        parser->error->column = token->column;
    }

    return 0;
}

static void set_external_error(
    ReaperParseError *error,
    const char *message)
{
    if (error == NULL) {
        return;
    }

    (void)snprintf(error->message, sizeof(error->message), "%s", message);
    error->line = 1u;
    error->column = 1u;
}

static const ReaperToken *peek(Parser *parser)
{
    return parser->pos < parser->tokens->length
        ? &parser->tokens->items[parser->pos]
        : NULL;
}

static int token_is(Parser *parser, const char *text)
{
    const ReaperToken *token = peek(parser);
    return token != NULL && strcmp(token->text, text) == 0;
}

static int reserve_nodes(Parser *parser)
{
    size_t new_capacity;
    size_t bytes;
    ReaperAstNode *new_items;

    if (parser->ast->length < parser->ast->capacity) {
        return 1;
    }

    if (parser->ast->capacity == 0u) {
        new_capacity = 16u;
    } else {
        if (parser->ast->capacity > SIZE_MAX / 2u) {
            return 0;
        }
        new_capacity = parser->ast->capacity * 2u;
    }

    if (new_capacity > SIZE_MAX / sizeof(*parser->ast->items)) {
        return 0;
    }
    bytes = new_capacity * sizeof(*parser->ast->items);

    if (parser->arena != NULL) {
        void *allocation = NULL;
        ReaperMemoryStatus status = reaper_arena_alloc(
            parser->arena,
            bytes,
            _Alignof(ReaperAstNode),
            &allocation
        );

        if (status != REAPER_MEMORY_OK) {
            return 0;
        }
        new_items = (ReaperAstNode *)allocation;
        if (parser->ast->length > 0u) {
            memcpy(
                new_items,
                parser->ast->items,
                parser->ast->length * sizeof(*new_items)
            );
        }
    } else {
        new_items = (ReaperAstNode *)realloc(
            parser->ast->items,
            bytes
        );
        if (new_items == NULL) {
            return 0;
        }
    }

    parser->ast->items = new_items;
    parser->ast->capacity = new_capacity;
    return 1;
}

static char *copy_node_text(Parser *parser, const char *text)
{
    size_t length = text != NULL ? strlen(text) : 0u;
    char *copy;

    if (length == SIZE_MAX) {
        return NULL;
    }

    if (parser->arena != NULL) {
        void *allocation = NULL;
        ReaperMemoryStatus status = reaper_arena_alloc(
            parser->arena,
            length + 1u,
            1u,
            &allocation
        );

        if (status != REAPER_MEMORY_OK) {
            return NULL;
        }
        copy = (char *)allocation;
    } else {
        copy = (char *)malloc(length + 1u);
        if (copy == NULL) {
            return NULL;
        }
    }

    if (length > 0u) {
        memcpy(copy, text, length);
    }
    copy[length] = '\0';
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
    size_t byte_end)
{
    char *copy;
    uint32_t identifier;

    if (parser->ast->length >= (size_t)UINT32_MAX ||
        !reserve_nodes(parser)) {
        return REAPER_AST_NO_NODE;
    }

    copy = copy_node_text(parser, text);
    if (copy == NULL) {
        return REAPER_AST_NO_NODE;
    }

    identifier = (uint32_t)parser->ast->length;
    parser->ast->items[parser->ast->length++] = (ReaperAstNode){
        .kind = kind,
        .left = left,
        .right = right,
        .text = copy,
        .line = line,
        .column = column,
        .byte_start = byte_start,
        .byte_end = byte_end
    };
    return identifier;
}

static int precedence(const char *text, int expressive_v2)
{
    if (expressive_v2) {
        if (strcmp(text, "::") == 0) return 1;
        if (strcmp(text, "??") == 0) return 2;
        if (strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0) return 2;
        if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
        if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
        if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
        if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 ||
            strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0) return 6;
        if (strcmp(text, "..") == 0 || strcmp(text, "..<") == 0 ||
            strcmp(text, "..=") == 0) return 7;
        if (strcmp(text, "++") == 0) return 8;
        if (strcmp(text, "|") == 0) return 9;
        if (strcmp(text, "^") == 0) return 10;
        if (strcmp(text, "&") == 0) return 11;
        if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 12;
        if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 ||
            strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 ||
            strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 13;
        if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 ||
            strcmp(text, "%") == 0) return 14;
        if (strcmp(text, "**") == 0) return 15;
        return 0;
    }
    if (strcmp(text, "::") == 0) return 1;
    if (strcmp(text, "??") == 0 ||
        strcmp(text, "=+") == 0 ||
        strcmp(text, "=$=") == 0) return 2;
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
        strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 ||
        strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 11;
    if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 ||
        strcmp(text, "%") == 0) return 12;
    if (strcmp(text, "**") == 0) return 13;
    return 0;
}

static uint32_t parse_bp(Parser *parser, int min_binding_power);

static uint32_t parse_primary(Parser *parser)
{
    const ReaperToken *token = peek(parser);
    ReaperAstKind kind;

    if (token == NULL) {
        return REAPER_AST_NO_NODE;
    }

    if (token_is(parser, "-") || token_is(parser, "+") ||
        token_is(parser, "!") || token_is(parser, "not") ||
        token_is(parser, "~")) {
        char operation[16];
        size_t operation_length = strlen(token->text);
        size_t line = token->line;
        size_t column = token->column;
        uint32_t right;
        uint32_t identifier;

        if (operation_length >= sizeof(operation)) {
            return REAPER_AST_NO_NODE;
        }

        memcpy(operation, token->text, operation_length + 1u);
        ++parser->pos;
        right = parse_bp(parser, parser->expressive_v2 ? 16 : 10);
        if (right == REAPER_AST_NO_NODE) {
            return right;
        }

        identifier = add_node(
            parser,
            REAPER_AST_UNARY,
            operation,
            right,
            REAPER_AST_NO_NODE,
            line,
            column,
            token->byte_start,
            parser->ast->items[right].byte_end
        );
        if (identifier == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
        }
        return identifier;
    }

    if (token_is(parser, "(")) {
        const ReaperToken *opening = token;
        size_t byte_start = opening->byte_start;
        size_t line = opening->line;
        size_t column = opening->column;
        uint32_t identifier;

        ++parser->pos;
        identifier = parse_bp(parser, 1);
        if (identifier == REAPER_AST_NO_NODE) {
            return identifier;
        }

        if (!token_is(parser, ")")) {
            set_error(parser, "expected ')' to close expression");
            return REAPER_AST_NO_NODE;
        }

        token = peek(parser);
        parser->ast->items[identifier].byte_start = byte_start;
        parser->ast->items[identifier].byte_end = token->byte_end;
        parser->ast->items[identifier].line = line;
        parser->ast->items[identifier].column = column;
        ++parser->pos;
        return identifier;
    }

    if (token->kind == REAPER_TOK_CATALOG_OPERATOR) {
        set_error(
            parser,
            "catalogue operator is reserved; executable semantics are not registered"
        );
        return REAPER_AST_NO_NODE;
    }

    if (token->kind == REAPER_TOK_NUMBER) {
        kind = strchr(token->text, '.') != NULL
            ? REAPER_AST_DECIMAL
            : REAPER_AST_INTEGER;
    } else if (token->kind == REAPER_TOK_STRING) {
        kind = REAPER_AST_STRING;
    } else if (token->kind == REAPER_TOK_IDENTIFIER) {
        kind = REAPER_AST_IDENTIFIER;
    } else if (token->kind == REAPER_TOK_KEYWORD &&
               (strcmp(reaper_token_canonical_text(token), "true") == 0 ||
                strcmp(reaper_token_canonical_text(token), "false") == 0)) {
        kind = REAPER_AST_BOOLEAN;
    } else if (token->kind == REAPER_TOK_KEYWORD &&
               strcmp(reaper_token_canonical_text(token), "nothing") == 0) {
        kind = REAPER_AST_NULL;
    } else {
        set_error(
            parser,
            "expected a literal, identifier, or parenthesized expression"
        );
        return REAPER_AST_NO_NODE;
    }

    {
        uint32_t identifier = add_node(
            parser,
            kind,
            token->text,
            REAPER_AST_NO_NODE,
            REAPER_AST_NO_NODE,
            token->line,
            token->column,
            token->byte_start,
            token->byte_end
        );

        if (identifier == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
            return identifier;
        }

        ++parser->pos;
        return identifier;
    }
}

static uint32_t parse_bp(Parser *parser, int min_binding_power)
{
    uint32_t left;

    if (++parser->depth > REAPER_PARSE_MAX_DEPTH) {
        --parser->depth;
        set_error(parser, "expression nesting limit exceeded");
        return REAPER_AST_NO_NODE;
    }

    left = parse_primary(parser);
    if (left == REAPER_AST_NO_NODE) {
        --parser->depth;
        return left;
    }

    for (;;) {
        const ReaperToken *operation = peek(parser);
        const char *name;
        size_t line;
        size_t column;
        int binding_power;
        int next_binding_power;
        uint32_t right;
        uint32_t combined;

        if (operation == NULL) {
            break;
        }
        if (operation->kind == REAPER_TOK_CATALOG_OPERATOR) {
            set_error(
                parser,
                "catalogue operator is reserved; executable semantics are not registered"
            );
            --parser->depth;
            return REAPER_AST_NO_NODE;
        }

        /* Do not infer data flow from bitwise OR; :: is the canonical flow operator. */
        if (strcmp(operation->text, "|") == 0 &&
            parser->pos + 1u < parser->tokens->length &&
            strcmp(parser->tokens->items[parser->pos + 1u].text, ">") == 0) {
            break;
        }

        if (parser->expressive_v2 &&
            (strcmp(operation->text, "..") == 0 ||
             strcmp(operation->text, "..<") == 0 ||
             strcmp(operation->text, "..=") == 0) &&
            parser->ast->items[left].kind == REAPER_AST_BINARY &&
            (strcmp(parser->ast->items[left].text, "..") == 0 ||
             strcmp(parser->ast->items[left].text, "..<") == 0 ||
             strcmp(parser->ast->items[left].text, "..=") == 0)) {
            set_error(parser, "range operators cannot be chained; bind the intermediate range");
            --parser->depth;
            return REAPER_AST_NO_NODE;
        }

        binding_power = precedence(operation->text, parser->expressive_v2);
        if (binding_power < min_binding_power || binding_power == 0) {
            break;
        }

        name = operation->text;
        line = operation->line;
        column = operation->column;
        ++parser->pos;

        {
            const int right_associative =
                strcmp(name, "**") == 0 ||
                strcmp(name, "=+") == 0 ||
                strcmp(name, "=$=") == 0 ||
                (parser->expressive_v2 && strcmp(name, "??") == 0);
            next_binding_power = binding_power +
                (right_associative ? 0 : 1);
        }
        right = parse_bp(parser, next_binding_power);
        if (right == REAPER_AST_NO_NODE) {
            --parser->depth;
            return right;
        }

        combined = add_node(
            parser,
            REAPER_AST_BINARY,
            name,
            left,
            right,
            line,
            column,
            parser->ast->items[left].byte_start,
            parser->ast->items[right].byte_end
        );
        if (combined == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
            --parser->depth;
            return combined;
        }

        left = combined;
    }

    --parser->depth;
    return left;
}

static int parse_expression_internal(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperArena *arena,
    ReaperAst *out,
    ReaperParseError *error,
    int expressive_v2)
{
    ReaperArenaMark arena_mark;
    Parser parser;

    (void)source_id;

    if (out == NULL || tokens == NULL || tokens->items == NULL ||
        tokens->length == 0u) {
        clear_ast(out);
        set_external_error(error, "tokens and output are required");
        return 0;
    }

    if (arena != NULL) {
        ReaperMemoryStatus status = reaper_arena_mark(arena, &arena_mark);
        if (status != REAPER_MEMORY_OK) {
            clear_ast(out);
            set_external_error(error, reaper_memory_status_string(status));
            return 0;
        }
    }

    clear_ast(out);
    out->source_bytes = tokens->items[tokens->length - 1u].byte_end;
    if (error != NULL) {
        memset(error, 0, sizeof(*error));
    }

    parser.tokens = tokens;
    parser.pos = 0u;
    parser.depth = 0u;
    parser.ast = out;
    parser.error = error;
    parser.arena = arena;
    parser.expressive_v2 = expressive_v2;

    out->root = parse_bp(&parser, 1);
    if (out->root == REAPER_AST_NO_NODE) {
        if (arena != NULL) {
            (void)reaper_arena_rewind(arena, arena_mark, 0);
            clear_ast(out);
        } else {
            reaper_ast_free(out);
        }
        return 0;
    }

    while (parser.pos < tokens->length &&
           tokens->items[parser.pos].kind == REAPER_TOK_NEWLINE) {
        ++parser.pos;
    }

    if (parser.pos >= tokens->length ||
        tokens->items[parser.pos].kind != REAPER_TOK_EOF) {
        set_error(&parser, "unexpected token after expression");
        if (arena != NULL) {
            (void)reaper_arena_rewind(arena, arena_mark, 0);
            clear_ast(out);
        } else {
            reaper_ast_free(out);
        }
        return 0;
    }

    return 1;
}

int reaper_parse_expression_with_source(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperAst *out,
    ReaperParseError *error)
{
    return parse_expression_internal(tokens, source_id, NULL, out, error, 0);
}

int reaper_parse_expression(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error)
{
    return reaper_parse_expression_with_source(tokens, 0u, out, error);
}

int reaper_parse_expression_expressive_v2(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error)
{
    return parse_expression_internal(tokens, 0u, NULL, out, error, 1);
}

int reaper_parse_expression_in_arena(
    const ReaperTokenArray *tokens,
    ReaperArena *arena,
    ReaperAst *out,
    ReaperParseError *error)
{
    if (arena == NULL) {
        clear_ast(out);
        set_external_error(error, "a valid memory arena is required");
        return 0;
    }

    return parse_expression_internal(tokens, 0u, arena, out, error, 0);
}

void reaper_ast_free(ReaperAst *ast)
{
    if (ast == NULL) {
        return;
    }

    for (size_t index = 0u; index < ast->length; ++index) {
        free(ast->items[index].text);
    }
    free(ast->items);
    clear_ast(ast);
}

const char *reaper_ast_kind_name(ReaperAstKind kind)
{
    switch (kind) {
    case REAPER_AST_INTEGER: return "integer";
    case REAPER_AST_DECIMAL: return "decimal";
    case REAPER_AST_STRING: return "string";
    case REAPER_AST_BOOLEAN: return "boolean";
    case REAPER_AST_NULL: return "null";
    case REAPER_AST_IDENTIFIER: return "identifier";
    case REAPER_AST_UNARY: return "unary";
    case REAPER_AST_BINARY: return "binary";
    default: return "invalid";
    }
}
