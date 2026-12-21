#include "reaper/ast.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ProgramParser {
    const ReaperTokenArray *tokens;
    size_t pos;
    unsigned depth;
    ReaperAst *ast;
    ReaperParseError *error;
} ProgramParser;

static const ReaperToken *program_peek(const ProgramParser *parser) {
    if (parser == NULL || parser->tokens == NULL ||
        parser->pos >= parser->tokens->length) return NULL;
    return &parser->tokens->items[parser->pos];
}

static const char *canonical_text(const ReaperToken *token) {
    if (token == NULL) return "";
    return reaper_token_canonical_text(token);
}

static int program_is_text(const ProgramParser *parser, const char *text) {
    const ReaperToken *token = program_peek(parser);
    return token != NULL && text != NULL && strcmp(token->text, text) == 0;
}

static int program_is_keyword(const ProgramParser *parser, const char *keyword) {
    const ReaperToken *token = program_peek(parser);
    return token != NULL && token->kind == REAPER_TOK_KEYWORD &&
        strcmp(canonical_text(token), keyword) == 0;
}

static int program_fail_at(
    ProgramParser *parser,
    size_t position,
    const char *message
) {
    if (parser != NULL && parser->error != NULL &&
        parser->error->message[0] == '\0') {
        const ReaperToken *token = NULL;
        if (position < parser->tokens->length)
            token = &parser->tokens->items[position];
        else if (parser->tokens->length != 0U)
            token = &parser->tokens->items[parser->tokens->length - 1U];
        (void)snprintf(parser->error->message,
            sizeof parser->error->message, "%s", message);
        parser->error->line = token != NULL ? token->line : 1U;
        parser->error->column = token != NULL ? token->column : 1U;
    }
    return 0;
}

static int program_fail(ProgramParser *parser, const char *message) {
    return program_fail_at(parser, parser->pos, message);
}

static char *program_copy_text(const char *text) {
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

static uint32_t program_add_node(
    ProgramParser *parser,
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
    owned_text = program_copy_text(text);
    if (owned_text == NULL) return REAPER_AST_NO_NODE;
    {
        const uint32_t id = (uint32_t)parser->ast->length;
        parser->ast->items[parser->ast->length++] = (ReaperAstNode){
            .kind = kind, .left = left, .right = right, .text = owned_text,
            .line = line, .column = column,
            .byte_start = byte_start, .byte_end = byte_end
        };
        return id;
    }
}

static int reserve_node_ids(uint32_t **items, size_t *capacity, size_t count) {
    size_t next_capacity;
    uint32_t *next_items;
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

static uint32_t program_build_sequence(
    ProgramParser *parser,
    const uint32_t *items,
    size_t count
) {
    uint32_t next = REAPER_AST_NO_NODE;
    for (size_t i = count; i > 0U; --i) {
        const uint32_t child_id = items[i - 1U];
        const ReaperAstNode *child;
        size_t byte_end;
        if (child_id >= parser->ast->length) return REAPER_AST_NO_NODE;
        child = &parser->ast->items[child_id];
        byte_end = next == REAPER_AST_NO_NODE
            ? child->byte_end : parser->ast->items[next].byte_end;
        next = program_add_node(parser, REAPER_AST_SEQUENCE, "",
            child_id, next, child->line, child->column,
            child->byte_start, byte_end);
        if (next == REAPER_AST_NO_NODE) {
            (void)program_fail(parser, "out of memory building program sequence");
            return next;
        }
    }
    return next;
}

static void skip_statement_separators(ProgramParser *parser) {
    while (parser->pos < parser->tokens->length) {
        const ReaperToken *token = program_peek(parser);
        if (token->kind == REAPER_TOK_NEWLINE ||
            strcmp(token->text, ";") == 0) {
            ++parser->pos;
            continue;
        }
        break;
    }
}

static int merge_expression_ast(
    ProgramParser *parser,
    ReaperAst *expression,
    uint32_t *root_out
) {
    size_t base;
    if (parser == NULL || expression == NULL || root_out == NULL ||
        expression->items == NULL || expression->length == 0U ||
        expression->root >= expression->length ||
        parser->ast->length > UINT32_MAX - expression->length ||
        parser->ast->length + expression->length >
            SIZE_MAX / sizeof *parser->ast->items)
        return program_fail(parser, "expression AST exceeds program limits");

    base = parser->ast->length;
    {
        size_t needed = base + expression->length;
        if (needed > parser->ast->capacity) {
            size_t next_capacity = parser->ast->capacity == 0U
                ? 16U : parser->ast->capacity;
            ReaperAstNode *next_items;
            while (next_capacity < needed) {
                if (next_capacity > SIZE_MAX / 2U) {
                    next_capacity = needed;
                    break;
                }
                next_capacity *= 2U;
            }
            if (next_capacity > SIZE_MAX / sizeof *parser->ast->items)
                return program_fail(parser, "program AST allocation overflows");
            next_items = realloc(parser->ast->items,
                next_capacity * sizeof *parser->ast->items);
            if (next_items == NULL)
                return program_fail(parser, "unable to grow program AST");
            parser->ast->items = next_items;
            parser->ast->capacity = next_capacity;
        }
    }

    for (size_t i = 0U; i < expression->length; ++i) {
        ReaperAstNode node = expression->items[i];
        if (node.left != REAPER_AST_NO_NODE) {
            if ((size_t)node.left > UINT32_MAX - base) {
                reaper_ast_free(expression);
                return program_fail(parser, "expression child index overflows");
            }
            node.left = (uint32_t)(base + node.left);
        }
        if (node.right != REAPER_AST_NO_NODE) {
            if ((size_t)node.right > UINT32_MAX - base) {
                reaper_ast_free(expression);
                return program_fail(parser, "expression child index overflows");
            }
            node.right = (uint32_t)(base + node.right);
        }
        parser->ast->items[parser->ast->length++] = node;
        expression->items[i].text = NULL;
    }
    *root_out = (uint32_t)(base + expression->root);
    free(expression->items);
    memset(expression, 0, sizeof *expression);
    return 1;
}

static uint32_t parse_expression_until_delimiter(ProgramParser *parser) {
    size_t end;
    size_t paren_depth = 0U;
    size_t bracket_depth = 0U;
    size_t count;
    ReaperToken *slice_items;
    ReaperTokenArray slice;
    ReaperAst expression;
    ReaperParseError expression_error;
    uint32_t root = REAPER_AST_NO_NODE;

    end = parser->pos;
    while (end < parser->tokens->length) {
        const ReaperToken *token = &parser->tokens->items[end];
        const char *text = token->text;
        if (token->kind == REAPER_TOK_EOF) break;
        if (paren_depth == 0U && bracket_depth == 0U &&
            (token->kind == REAPER_TOK_NEWLINE ||
             strcmp(text, ";") == 0 || strcmp(text, ",") == 0 ||
             strcmp(text, "{") == 0 || strcmp(text, "}") == 0))
            break;
        if (strcmp(text, "(") == 0) {
            ++paren_depth;
        } else if (strcmp(text, ")") == 0) {
            if (paren_depth == 0U) break;
            --paren_depth;
        } else if (strcmp(text, "[") == 0) {
            ++bracket_depth;
        } else if (strcmp(text, "]") == 0) {
            if (bracket_depth == 0U) break;
            --bracket_depth;
        }
        ++end;
    }

    count = end - parser->pos;
    if (count == 0U) {
        (void)program_fail(parser, "expected an expression before statement delimiter");
        return REAPER_AST_NO_NODE;
    }
    if (count >= SIZE_MAX / sizeof *slice_items) {
        (void)program_fail(parser, "expression token slice is too large");
        return REAPER_AST_NO_NODE;
    }
    slice_items = calloc(count + 1U, sizeof *slice_items);
    if (slice_items == NULL) {
        (void)program_fail(parser, "unable to allocate expression token slice");
        return REAPER_AST_NO_NODE;
    }
    memcpy(slice_items, &parser->tokens->items[parser->pos],
        count * sizeof *slice_items);
    {
        const ReaperToken *last = &slice_items[count - 1U];
        slice_items[count] = (ReaperToken){
            .kind = REAPER_TOK_EOF,
            .text = "",
            .line = last->line,
            .column = last->column + strlen(last->text),
            .byte_start = last->byte_end,
            .byte_end = last->byte_end
        };
    }
    slice = (ReaperTokenArray){slice_items, count + 1U, count + 1U};
    memset(&expression, 0, sizeof expression);
    memset(&expression_error, 0, sizeof expression_error);
    if (!reaper_parse_expression(&slice, &expression, &expression_error)) {
        free(slice_items);
        (void)program_fail_at(parser, parser->pos,
            expression_error.message[0] != '\0'
                ? expression_error.message : "invalid expression");
        if (parser->error != NULL && parser->error->message[0] != '\0') {
            parser->error->line = expression_error.line;
            parser->error->column = expression_error.column;
        }
        return REAPER_AST_NO_NODE;
    }
    free(slice_items);
    if (!merge_expression_ast(parser, &expression, &root))
        return REAPER_AST_NO_NODE;
    parser->pos = end;
    return root;
}

static int expect_text(ProgramParser *parser, const char *text, const char *message) {
    if (!program_is_text(parser, text)) return program_fail(parser, message);
    ++parser->pos;
    return 1;
}

static int expect_identifier(
    ProgramParser *parser,
    const ReaperToken **identifier,
    const char *message
) {
    const ReaperToken *token = program_peek(parser);
    if (token == NULL || token->kind != REAPER_TOK_IDENTIFIER)
        return program_fail(parser, message);
    *identifier = token;
    ++parser->pos;
    return 1;
}

static uint32_t parse_statement(ProgramParser *parser);
static uint32_t parse_block(ProgramParser *parser);

static uint32_t parse_parameter_sequence(ProgramParser *parser) {
    uint32_t *parameters = NULL;
    size_t count = 0U;
    size_t capacity = 0U;
    uint32_t sequence;
    if (!expect_text(parser, "(", "expected '(' before function parameters")) {
        free(parameters);
        return REAPER_AST_NO_NODE;
    }
    if (!program_is_text(parser, ")")) {
        for (;;) {
            const ReaperToken *parameter;
            uint32_t parameter_id;
            if (!expect_identifier(parser, &parameter,
                    "expected a parameter name")) {
                free(parameters);
                return REAPER_AST_NO_NODE;
            }
            parameter_id = program_add_node(parser, REAPER_AST_IDENTIFIER,
                parameter->text, REAPER_AST_NO_NODE, REAPER_AST_NO_NODE,
                parameter->line, parameter->column,
                parameter->byte_start, parameter->byte_end);
            if (parameter_id == REAPER_AST_NO_NODE ||
                !reserve_node_ids(&parameters, &capacity, count)) {
                free(parameters);
                (void)program_fail(parser, "unable to store function parameters");
                return REAPER_AST_NO_NODE;
            }
            parameters[count++] = parameter_id;
            if (!program_is_text(parser, ",")) break;
            ++parser->pos;
            if (program_is_text(parser, ")")) break;
        }
    }
    if (!expect_text(parser, ")", "expected ')' after function parameters")) {
        free(parameters);
        return REAPER_AST_NO_NODE;
    }
    sequence = program_build_sequence(parser, parameters, count);
    free(parameters);
    return sequence;
}

static uint32_t parse_statement_sequence(
    ProgramParser *parser,
    int stop_at_brace
) {
    uint32_t *statements = NULL;
    size_t count = 0U;
    size_t capacity = 0U;
    size_t safety_count = 0U;

    for (;;) {
        uint32_t statement;
        size_t before;
        skip_statement_separators(parser);
        {
            const ReaperToken *token = program_peek(parser);
            if (token == NULL || token->kind == REAPER_TOK_EOF ||
                (stop_at_brace && strcmp(token->text, "}") == 0))
                break;
        }
        before = parser->pos;
        statement = parse_statement(parser);
        if (statement == REAPER_AST_NO_NODE) {
            free(statements);
            return REAPER_AST_NO_NODE;
        }
        if (parser->pos <= before || ++safety_count > parser->tokens->length) {
            free(statements);
            (void)program_fail(parser, "program parser made no progress");
            return REAPER_AST_NO_NODE;
        }
        if (!reserve_node_ids(&statements, &capacity, count)) {
            free(statements);
            (void)program_fail(parser, "unable to store program statements");
            return REAPER_AST_NO_NODE;
        }
        statements[count++] = statement;

        {
            const ReaperToken *next = program_peek(parser);
            if (next != NULL && next->kind != REAPER_TOK_EOF &&
                strcmp(next->text, "}") != 0 &&
                next->kind != REAPER_TOK_NEWLINE &&
                strcmp(next->text, ";") != 0) {
                free(statements);
                (void)program_fail(parser,
                    "expected a newline or ';' after statement");
                return REAPER_AST_NO_NODE;
            }
        }
    }

    {
        uint32_t sequence = program_build_sequence(parser, statements, count);
        free(statements);
        return sequence;
    }
}

static uint32_t parse_block(ProgramParser *parser) {
    const ReaperToken *open = program_peek(parser);
    uint32_t sequence;
    size_t byte_end;
    uint32_t block;
    if (!expect_text(parser, "{", "expected '{' to begin block"))
        return REAPER_AST_NO_NODE;
    if (++parser->depth > REAPER_PARSE_MAX_DEPTH) {
        --parser->depth;
        (void)program_fail(parser, "program block nesting limit exceeded");
        return REAPER_AST_NO_NODE;
    }
    sequence = parse_statement_sequence(parser, 1);
    if (parser->error != NULL && parser->error->message[0] != '\0') {
        --parser->depth;
        return REAPER_AST_NO_NODE;
    }
    if (!program_is_text(parser, "}")) {
        --parser->depth;
        (void)program_fail(parser, "expected '}' to close block");
        return REAPER_AST_NO_NODE;
    }
    byte_end = program_peek(parser)->byte_end;
    ++parser->pos;
    block = program_add_node(parser, REAPER_AST_BLOCK, "", sequence,
        REAPER_AST_NO_NODE, open->line, open->column,
        open->byte_start, byte_end);
    --parser->depth;
    if (block == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building block node");
    return block;
}

static uint32_t parse_declaration(ProgramParser *parser, int mutable_value,
                                  const ReaperToken *keyword) {
    const ReaperToken *name;
    uint32_t initializer;
    uint32_t node;
    if (!expect_identifier(parser, &name, "expected a binding name after declaration"))
        return REAPER_AST_NO_NODE;
    if (!expect_text(parser, ":=", "expected ':=' after binding name"))
        return REAPER_AST_NO_NODE;
    initializer = parse_expression_until_delimiter(parser);
    if (initializer == REAPER_AST_NO_NODE) return initializer;
    node = program_add_node(parser,
        mutable_value ? REAPER_AST_DECLARE_MUTABLE : REAPER_AST_DECLARE_IMMUTABLE,
        name->text, initializer, REAPER_AST_NO_NODE,
        keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[initializer].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building declaration");
    return node;
}

static uint32_t parse_change(ProgramParser *parser, const ReaperToken *keyword) {
    const ReaperToken *name;
    uint32_t value;
    uint32_t node;
    if (!expect_identifier(parser, &name, "expected a binding name after 'change'"))
        return REAPER_AST_NO_NODE;
    if (!expect_text(parser, ":=", "expected ':=' after changed binding name"))
        return REAPER_AST_NO_NODE;
    value = parse_expression_until_delimiter(parser);
    if (value == REAPER_AST_NO_NODE) return value;
    node = program_add_node(parser, REAPER_AST_CHANGE, name->text,
        value, REAPER_AST_NO_NODE, keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[value].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building change statement");
    return node;
}

static uint32_t parse_function(ProgramParser *parser, const ReaperToken *keyword) {
    const ReaperToken *name;
    uint32_t parameters;
    uint32_t body;
    uint32_t node;
    if (!expect_identifier(parser, &name, "expected a function name after 'craft'"))
        return REAPER_AST_NO_NODE;
    parameters = parse_parameter_sequence(parser);
    if (parser->error != NULL && parser->error->message[0] != '\0')
        return REAPER_AST_NO_NODE;
    body = parse_block(parser);
    if (body == REAPER_AST_NO_NODE) return body;
    node = program_add_node(parser, REAPER_AST_FUNCTION, name->text,
        parameters, body, keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[body].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building function declaration");
    return node;
}

static uint32_t parse_emit_or_yield(ProgramParser *parser, int is_yield) {
    const ReaperToken *keyword = program_peek(parser);
    const ReaperToken *next;
    uint32_t value = REAPER_AST_NO_NODE;
    uint32_t node;
    ++parser->pos;
    next = program_peek(parser);
    if (!is_yield || (next != NULL &&
        next->kind != REAPER_TOK_EOF &&
        next->kind != REAPER_TOK_NEWLINE &&
        strcmp(next->text, "}") != 0 &&
        strcmp(next->text, ";") != 0)) {
        value = parse_expression_until_delimiter(parser);
        if (value == REAPER_AST_NO_NODE) return value;
    }
    node = program_add_node(parser,
        is_yield ? REAPER_AST_YIELD : REAPER_AST_EMIT, "",
        value, REAPER_AST_NO_NODE, keyword->line, keyword->column,
        keyword->byte_start,
        value == REAPER_AST_NO_NODE ? keyword->byte_end
            : parser->ast->items[value].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building output/return statement");
    return node;
}

static uint32_t parse_when(ProgramParser *parser, const ReaperToken *keyword) {
    uint32_t condition = parse_expression_until_delimiter(parser);
    uint32_t *branches = NULL;
    size_t count = 0U;
    size_t capacity = 0U;
    uint32_t branch_sequence;
    uint32_t body;
    uint32_t node;
    if (condition == REAPER_AST_NO_NODE) return condition;
    body = parse_block(parser);
    if (body == REAPER_AST_NO_NODE) return body;
    if (!reserve_node_ids(&branches, &capacity, count)) {
        (void)program_fail(parser, "unable to allocate conditional branches");
        return REAPER_AST_NO_NODE;
    }
    branches[count++] = body;

    while (parser->pos < parser->tokens->length &&
        parser->tokens->items[parser->pos].kind == REAPER_TOK_NEWLINE)
        ++parser->pos;
    if (program_is_keyword(parser, "otherwise")) {
        ++parser->pos;
        body = parse_block(parser);
        if (body == REAPER_AST_NO_NODE) {
            free(branches);
            return body;
        }
        if (!reserve_node_ids(&branches, &capacity, count)) {
            free(branches);
            (void)program_fail(parser, "unable to allocate conditional branches");
            return REAPER_AST_NO_NODE;
        }
        branches[count++] = body;
    }

    branch_sequence = program_build_sequence(parser, branches, count);
    free(branches);
    if (branch_sequence == REAPER_AST_NO_NODE) return branch_sequence;
    node = program_add_node(parser, REAPER_AST_WHEN, "",
        condition, branch_sequence, keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[branch_sequence].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building conditional");
    return node;
}

static uint32_t parse_each(ProgramParser *parser, const ReaperToken *keyword) {
    const ReaperToken *name;
    uint32_t iterable;
    uint32_t body;
    uint32_t node;
    if (!expect_identifier(parser, &name, "expected an iteration variable after 'each'"))
        return REAPER_AST_NO_NODE;
    if (!expect_text(parser, "in", "expected 'in' after iteration variable"))
        return REAPER_AST_NO_NODE;
    iterable = parse_expression_until_delimiter(parser);
    if (iterable == REAPER_AST_NO_NODE) return iterable;
    body = parse_block(parser);
    if (body == REAPER_AST_NO_NODE) return body;
    node = program_add_node(parser, REAPER_AST_EACH, name->text,
        iterable, body, keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[body].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building each statement");
    return node;
}

static uint32_t parse_while(ProgramParser *parser) {
    const ReaperToken *keyword = program_peek(parser);
    uint32_t condition;
    uint32_t body;
    uint32_t node;
    ++parser->pos;
    if (!program_is_text(parser, "while")) {
        (void)program_fail(parser, "expected 'while' after 'loop'");
        return REAPER_AST_NO_NODE;
    }
    ++parser->pos;
    condition = parse_expression_until_delimiter(parser);
    if (condition == REAPER_AST_NO_NODE) return condition;
    body = parse_block(parser);
    if (body == REAPER_AST_NO_NODE) return body;
    node = program_add_node(parser, REAPER_AST_WHILE, "",
        condition, body, keyword->line, keyword->column,
        keyword->byte_start, parser->ast->items[body].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building loop statement");
    return node;
}

static uint32_t parse_statement(ProgramParser *parser) {
    const ReaperToken *token = program_peek(parser);
    uint32_t expression;
    uint32_t node;
    if (token == NULL) {
        (void)program_fail(parser, "expected statement");
        return REAPER_AST_NO_NODE;
    }
    if (program_is_keyword(parser, "make") || program_is_keyword(parser, "vary")) {
        const int mutable_value = program_is_keyword(parser, "vary");
        ++parser->pos;
        return parse_declaration(parser, mutable_value, token);
    }
    if (program_is_keyword(parser, "change")) {
        ++parser->pos;
        return parse_change(parser, token);
    }
    if (program_is_keyword(parser, "craft")) {
        ++parser->pos;
        return parse_function(parser, token);
    }
    if (program_is_keyword(parser, "emit"))
        return parse_emit_or_yield(parser, 0);
    if (program_is_keyword(parser, "yield"))
        return parse_emit_or_yield(parser, 1);
    if (program_is_keyword(parser, "when")) {
        ++parser->pos;
        return parse_when(parser, token);
    }
    if (program_is_keyword(parser, "each")) {
        ++parser->pos;
        return parse_each(parser, token);
    }
    if (program_is_keyword(parser, "loop"))
        return parse_while(parser);

    expression = parse_expression_until_delimiter(parser);
    if (expression == REAPER_AST_NO_NODE) return expression;
    node = program_add_node(parser, REAPER_AST_EXPRESSION_STATEMENT, "",
        expression, REAPER_AST_NO_NODE, token->line, token->column,
        token->byte_start, parser->ast->items[expression].byte_end);
    if (node == REAPER_AST_NO_NODE)
        (void)program_fail(parser, "out of memory building expression statement");
    return node;
}

int reaper_parse_program(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error
) {
    ProgramParser parser;
    ReaperParseError local_error;
    ReaperParseError *active_error = error != NULL ? error : &local_error;
    uint32_t sequence;
    uint32_t root;
    size_t line = 1U;
    size_t column = 1U;
    size_t byte_end = 0U;

    if (out != NULL) {
        memset(out, 0, sizeof *out);
        out->root = REAPER_AST_NO_NODE;
    }
    memset(active_error, 0, sizeof *active_error);
    if (out == NULL || tokens == NULL || tokens->items == NULL ||
        tokens->length == 0U ||
        tokens->items[tokens->length - 1U].kind != REAPER_TOK_EOF) {
        (void)snprintf(active_error->message, sizeof active_error->message,
            "complete token stream and program AST output are required");
        active_error->line = 1U;
        active_error->column = 1U;
        return 0;
    }

    byte_end = tokens->items[tokens->length - 1U].byte_end;
    line = tokens->items[tokens->length - 1U].line;
    column = tokens->items[tokens->length - 1U].column;
    out->source_bytes = byte_end;
    parser = (ProgramParser){tokens, 0U, 0U, out, active_error};
    sequence = parse_statement_sequence(&parser, 0);
    if (active_error->message[0] != '\0') {
        reaper_ast_free(out);
        return 0;
    }
    skip_statement_separators(&parser);
    if (parser.pos >= tokens->length ||
        tokens->items[parser.pos].kind != REAPER_TOK_EOF) {
        (void)program_fail(&parser, "unexpected token after complete program");
        reaper_ast_free(out);
        return 0;
    }

    root = program_add_node(&parser, REAPER_AST_PROGRAM, "",
        sequence, REAPER_AST_NO_NODE, 1U, 1U, 0U, byte_end);
    if (root == REAPER_AST_NO_NODE) {
        (void)program_fail(&parser, "unable to allocate program root");
        reaper_ast_free(out);
        return 0;
    }
    out->root = root;
    (void)line;
    (void)column;
    return 1;
}
