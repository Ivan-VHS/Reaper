#include "reaper/godra.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    TOKEN_EOF = 0,
    TOKEN_NEWLINE,
    TOKEN_WORD,
    TOKEN_NUMBER,
    TOKEN_STRING,
    TOKEN_SYMBOL
} TokenKind;

typedef struct {
    TokenKind kind;
    const char *start;
    size_t length;
    size_t line;
    size_t column;
} Token;

typedef struct {
    Token *items;
    size_t length;
    size_t capacity;
} TokenList;

typedef struct {
    const TokenList *tokens;
    size_t position;
    unsigned depth;
    const Token **declarations;
    size_t declaration_count;
    size_t declaration_capacity;
    GodRaError *error;
} Parser;

static int set_error(
    GodRaError *error,
    const char *code,
    size_t line,
    size_t column,
    const char *message
)
{
    if (error != NULL && error->code[0] == '\0') {
        (void)snprintf(error->code, sizeof error->code, "%s", code);
        (void)snprintf(error->message, sizeof error->message, "%s", message);
        error->line = line;
        error->column = column;
    }
    return 0;
}

static size_t utf8_width(const unsigned char *text, size_t remaining)
{
    unsigned char lead;

    if (remaining == 0u) return 0u;
    lead = text[0];

    if (lead < 0x80u) return 1u;
    if (lead >= 0xC2u && lead <= 0xDFu) {
        return remaining >= 2u && (text[1] & 0xC0u) == 0x80u ? 2u : 0u;
    }
    if (lead >= 0xE0u && lead <= 0xEFu) {
        if (remaining < 3u ||
            (text[1] & 0xC0u) != 0x80u ||
            (text[2] & 0xC0u) != 0x80u) return 0u;
        if ((lead == 0xE0u && text[1] < 0xA0u) ||
            (lead == 0xEDu && text[1] > 0x9Fu)) return 0u;
        return 3u;
    }
    if (lead >= 0xF0u && lead <= 0xF4u) {
        if (remaining < 4u ||
            (text[1] & 0xC0u) != 0x80u ||
            (text[2] & 0xC0u) != 0x80u ||
            (text[3] & 0xC0u) != 0x80u) return 0u;
        if ((lead == 0xF0u && text[1] < 0x90u) ||
            (lead == 0xF4u && text[1] > 0x8Fu)) return 0u;
        return 4u;
    }
    return 0u;
}

static int is_unicode_operator(const char *text, size_t remaining, size_t *width)
{
    static const char *const operators[] = {
        "§", "¤", "⊢", "⋈", "≡", "↦", "⟦", "⟧", "⟲", "⊥",
        "−", "·", "∘", "⊗", "⊕", "⇒", "≤", "≥", "≠"
    };
    size_t index;

    for (index = 0u; index < sizeof operators / sizeof operators[0]; ++index) {
        size_t length = strlen(operators[index]);
        if (remaining >= length && memcmp(text, operators[index], length) == 0) {
            *width = length;
            return 1;
        }
    }
    return 0;
}

static int append_token(
    TokenList *tokens,
    TokenKind kind,
    const char *start,
    size_t length,
    size_t line,
    size_t column
)
{
    if (tokens->length >= GODRA_MAX_TOKENS) return 0;

    if (tokens->length == tokens->capacity) {
        size_t next = tokens->capacity == 0u ? 32u : tokens->capacity * 2u;
        Token *grown;

        if (next < tokens->capacity || next > GODRA_MAX_TOKENS) {
            next = GODRA_MAX_TOKENS;
        }
        if (next > SIZE_MAX / sizeof *tokens->items) return 0;

        grown = realloc(tokens->items, next * sizeof *grown);
        if (grown == NULL) return 0;
        tokens->items = grown;
        tokens->capacity = next;
    }

    tokens->items[tokens->length++] = (Token) {
        .kind = kind,
        .start = start,
        .length = length,
        .line = line,
        .column = column
    };
    return 1;
}

static int is_ascii_digit(unsigned char value)
{
    return value >= (unsigned char)'0' && value <= (unsigned char)'9';
}

static int is_ascii_alpha(unsigned char value)
{
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z');
}

static int is_ascii_word_start(unsigned char value)
{
    return is_ascii_alpha(value) != 0 || value == (unsigned char)'_';
}

static int is_ascii_word_more(unsigned char value)
{
    return is_ascii_alpha(value) != 0 || is_ascii_digit(value) != 0 || value == (unsigned char)'_';
}

static int is_pair_operator(const char *text, size_t remaining)
{
    static const char *const operators[] = {
        ":=", "->", "==", "!=", "<=", ">=", "**", "::", "=>", "&&", "||"
    };
    size_t index;

    for (index = 0u; index < sizeof operators / sizeof operators[0]; ++index) {
        if (remaining >= 2u && text[0] == operators[index][0] &&
            text[1] == operators[index][1]) return 1;
    }
    return 0;
}

static int is_single_symbol(char value)
{
    return strchr("+-*/%^<>!=|&~:@,;()[]{}.$", value) != NULL;
}

static int lex_source(const char *source, TokenList *tokens, GodRaError *error)
{
    size_t length;
    size_t offset = 0u;
    size_t line = 1u;
    size_t column = 1u;

    length = strlen(source);
    if (length > GODRA_MAX_SOURCE_BYTES) {
        return set_error(error, "GDR-E001", 1u, 1u, "source exceeds the 2 MiB limit");
    }

    while (offset < length) {
        const unsigned char *bytes = (const unsigned char *)source;
        unsigned char current = bytes[offset];
        size_t width;

        if (current == ' ' || current == '\t' || current == '\r') {
            ++offset;
            ++column;
            continue;
        }

        if (current == '\n') {
            if (!append_token(tokens, TOKEN_NEWLINE, source + offset, 1u, line, column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            ++offset;
            ++line;
            column = 1u;
            continue;
        }

        if (current == '#' ||
            (current == '/' && offset + 1u < length && source[offset + 1u] == '/')) {
            while (offset < length && source[offset] != '\n') {
                width = utf8_width(bytes + offset, length - offset);
                if (width == 0u) {
                    return set_error(error, "GDR-E003", line, column, "source is not valid UTF-8");
                }
                offset += width;
                ++column;
            }
            continue;
        }

        if (current == '"') {
            size_t start = offset;
            size_t start_line = line;
            size_t start_column = column;
            int closed = 0;

            ++offset;
            ++column;
            while (offset < length) {
                current = bytes[offset];
                if (current == '\n' || current == '\r') break;
                if (current == '"') {
                    ++offset;
                    ++column;
                    closed = 1;
                    break;
                }
                if (current == '\\') {
                    ++offset;
                    ++column;
                    if (offset >= length ||
                        (source[offset] != '"' && source[offset] != '\\' &&
                         source[offset] != 'n' && source[offset] != 'r' &&
                         source[offset] != 't')) {
                        return set_error(error, "GDR-E004", line, column, "unsupported string escape");
                    }
                }
                width = utf8_width(bytes + offset, length - offset);
                if (width == 0u) {
                    return set_error(error, "GDR-E003", line, column, "source is not valid UTF-8");
                }
                offset += width;
                ++column;
            }
            if (!closed) {
                return set_error(error, "GDR-E005", start_line, start_column, "unterminated or multi-line string");
            }
            if (!append_token(tokens, TOKEN_STRING, source + start, offset - start,
                              start_line, start_column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            continue;
        }

        if (is_ascii_digit(current) != 0) {
            size_t start = offset;
            size_t start_column = column;
            while (offset < length && is_ascii_digit((unsigned char)source[offset]) != 0) {
                ++offset;
                ++column;
            }
            if (offset + 1u < length && source[offset] == '.' &&
                is_ascii_digit((unsigned char)source[offset + 1u]) != 0) {
                ++offset;
                ++column;
                while (offset < length && is_ascii_digit((unsigned char)source[offset]) != 0) {
                    ++offset;
                    ++column;
                }
            }
            if (offset < length && (source[offset] == 'e' || source[offset] == 'E')) {
                size_t exponent = offset;
                ++offset;
                ++column;
                if (offset < length && (source[offset] == '+' || source[offset] == '-')) {
                    ++offset;
                    ++column;
                }
                if (offset >= length || is_ascii_digit((unsigned char)source[offset]) == 0) {
                    return set_error(error, "GDR-E006", line, column, "malformed numeric exponent");
                }
                while (offset < length && is_ascii_digit((unsigned char)source[offset]) != 0) {
                    ++offset;
                    ++column;
                }
                if (offset == exponent) {
                    return set_error(error, "GDR-E006", line, column, "malformed numeric exponent");
                }
            }
            if (!append_token(tokens, TOKEN_NUMBER, source + start, offset - start,
                              line, start_column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            continue;
        }

        if (is_ascii_word_start(current) != 0 || current >= 0x80u) {
            size_t start = offset;
            size_t start_column = column;

            if (current >= 0x80u &&
                is_unicode_operator(source + offset, length - offset, &width)) {
                if (!append_token(tokens, TOKEN_SYMBOL, source + offset, width, line, column)) {
                    return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
                }
                offset += width;
                ++column;
                continue;
            }

            while (offset < length) {
                current = bytes[offset];
                if (current < 0x80u) {
                    if (is_ascii_word_more(current) == 0) break;
                    ++offset;
                    ++column;
                    continue;
                }

                width = utf8_width(bytes + offset, length - offset);
                if (width == 0u) {
                    return set_error(error, "GDR-E003", line, column, "source is not valid UTF-8");
                }
                if (is_unicode_operator(source + offset, length - offset, &width)) break;
                offset += width;
                ++column;
            }

            if (!append_token(tokens, TOKEN_WORD, source + start, offset - start,
                              line, start_column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            continue;
        }

        if (is_pair_operator(source + offset, length - offset)) {
            if (!append_token(tokens, TOKEN_SYMBOL, source + offset, 2u, line, column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            offset += 2u;
            column += 2u;
            continue;
        }

        if (is_single_symbol((char)current) != 0) {
            if (!append_token(tokens, TOKEN_SYMBOL, source + offset, 1u, line, column)) {
                return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
            }
            ++offset;
            ++column;
            continue;
        }

        width = utf8_width(bytes + offset, length - offset);
        if (width == 0u) {
            return set_error(error, "GDR-E003", line, column, "source is not valid UTF-8");
        }
        return set_error(error, "GDR-E007", line, column, "unsupported character");
    }

    if (!append_token(tokens, TOKEN_EOF, source + length, 0u, line, column)) {
        return set_error(error, "GDR-E002", line, column, "token limit or allocation failure");
    }
    return 1;
}

static const Token *peek(const Parser *parser)
{
    if (parser->position >= parser->tokens->length) return NULL;
    return &parser->tokens->items[parser->position];
}

static int token_is(const Token *token, const char *text)
{
    size_t length;
    if (token == NULL) return 0;
    length = strlen(text);
    return token->length == length && memcmp(token->start, text, length) == 0;
}

static int parser_fail(Parser *parser, const char *code, const char *message)
{
    const Token *token = peek(parser);
    size_t line = token == NULL ? 1u : token->line;
    size_t column = token == NULL ? 1u : token->column;
    return set_error(parser->error, code, line, column, message);
}

static int enter_depth(Parser *parser)
{
    if (parser->depth >= GODRA_MAX_PARSER_FRAMES) {
        return parser_fail(parser, "GDR-E008", "parser nesting limit exceeded");
    }
    ++parser->depth;
    return 1;
}

static void leave_depth(Parser *parser)
{
    if (parser->depth > 0u) --parser->depth;
}

static int is_closer(const Token *token)
{
    return token_is(token, ")") || token_is(token, "]") ||
           token_is(token, "}") || token_is(token, "⟧");
}

static int parse_expression(Parser *parser, int minimum_precedence);

static int parse_lambda(Parser *parser, const char *close_text)
{
    const Token *token;

    if (!enter_depth(parser)) return 0;
    ++parser->position;
    token = peek(parser);
    if (token == NULL || token->kind != TOKEN_WORD) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E009", "expected lambda parameter");
    }
    ++parser->position;

    token = peek(parser);
    if (!token_is(token, "↦") && !token_is(token, "->")) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E009", "expected map arrow in operator lambda");
    }
    ++parser->position;

    if (!parse_expression(parser, 1)) {
        leave_depth(parser);
        return 0;
    }
    if (!token_is(peek(parser), close_text)) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E009", "expected closing operator-lambda delimiter");
    }
    ++parser->position;
    leave_depth(parser);
    return 1;
}

static int parse_primary(Parser *parser)
{
    const Token *token = peek(parser);
    int is_word;

    if (!enter_depth(parser)) return 0;
    if (token == NULL || token->kind == TOKEN_EOF ||
        token->kind == TOKEN_NEWLINE || is_closer(token)) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E010", "expected expression");
    }

    if (token_is(token, "+") || token_is(token, "-") ||
        token_is(token, "−") || token_is(token, "!") ||
        token_is(token, "not")) {
        ++parser->position;
        if (!parse_expression(parser, 8)) {
            leave_depth(parser);
            return 0;
        }
        leave_depth(parser);
        return 1;
    }

    if (token_is(token, "(")) {
        ++parser->position;
        if (!parse_expression(parser, 1)) {
            leave_depth(parser);
            return 0;
        }
        if (!token_is(peek(parser), ")")) {
            leave_depth(parser);
            return parser_fail(parser, "GDR-E011", "expected closing parenthesis");
        }
        ++parser->position;
    } else if (token_is(token, "⟦")) {
        if (!parse_lambda(parser, "⟧")) {
            leave_depth(parser);
            return 0;
        }
    } else if (token_is(token, "{")) {
        if (!parse_lambda(parser, "}")) {
            leave_depth(parser);
            return 0;
        }
    } else if (token->kind == TOKEN_WORD || token->kind == TOKEN_NUMBER ||
               token->kind == TOKEN_STRING || token_is(token, "⊥")) {
        is_word = token->kind == TOKEN_WORD;
        ++parser->position;

        for (;;) {
            token = peek(parser);
            if (token_is(token, "(")) {
                ++parser->position;
                if (!token_is(peek(parser), ")")) {
                    if (!parse_expression(parser, 1)) {
                        leave_depth(parser);
                        return 0;
                    }
                    while (token_is(peek(parser), ",")) {
                        ++parser->position;
                        if (!parse_expression(parser, 1)) {
                            leave_depth(parser);
                            return 0;
                        }
                    }
                }
                if (!token_is(peek(parser), ")")) {
                    leave_depth(parser);
                    return parser_fail(parser, "GDR-E011", "expected closing call parenthesis");
                }
                ++parser->position;
            } else if (token_is(token, "[")) {
                ++parser->position;
                if (!parse_expression(parser, 1)) {
                    leave_depth(parser);
                    return 0;
                }
                if (!token_is(peek(parser), "]")) {
                    leave_depth(parser);
                    return parser_fail(parser, "GDR-E011", "expected closing index bracket");
                }
                ++parser->position;
            } else if (token_is(token, ".")) {
                ++parser->position;
                token = peek(parser);
                if (token == NULL || token->kind != TOKEN_WORD) {
                    leave_depth(parser);
                    return parser_fail(parser, "GDR-E009", "expected member name after dot");
                }
                ++parser->position;
            } else if (is_word && token_is(token, "⟦")) {
                if (!parse_lambda(parser, "⟧")) {
                    leave_depth(parser);
                    return 0;
                }
            } else if (is_word && token_is(token, "{")) {
                if (!parse_lambda(parser, "}")) {
                    leave_depth(parser);
                    return 0;
                }
            } else {
                break;
            }
        }
    } else {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E010", "expected a literal, name or grouped expression");
    }

    leave_depth(parser);
    return 1;
}

static int binary_precedence(const Token *token, int *right_associative)
{
    *right_associative = 0;
    if (token_is(token, "⇒")) return 1;
    if (token_is(token, "⋈") || token_is(token, "compatible")) return 2;
    if (token_is(token, "≡") || token_is(token, "==") ||
        token_is(token, "=") || token_is(token, "!=") || token_is(token, "≠")) return 3;
    if (token_is(token, "<") || token_is(token, ">") ||
        token_is(token, "≤") || token_is(token, "≥") ||
        token_is(token, "<=") || token_is(token, ">=")) return 4;
    if (token_is(token, "+") || token_is(token, "-") ||
        token_is(token, "−") || token_is(token, "⊕")) return 5;
    if (token_is(token, "*") || token_is(token, "·") ||
        token_is(token, "/") || token_is(token, "%") ||
        token_is(token, "⊗") || token_is(token, "∘") ||
        token_is(token, "compose")) return 6;
    if (token_is(token, "**")) {
        *right_associative = 1;
        return 7;
    }
    return 0;
}

static int parse_expression(Parser *parser, int minimum_precedence)
{
    if (!enter_depth(parser)) return 0;
    if (!parse_primary(parser)) {
        leave_depth(parser);
        return 0;
    }

    for (;;) {
        const Token *token = peek(parser);
        int right_associative = 0;
        int precedence = binary_precedence(token, &right_associative);
        int next_minimum;

        if (precedence < minimum_precedence || precedence == 0) break;
        ++parser->position;
        next_minimum = precedence + (right_associative != 0 ? 0 : 1);
        if (!parse_expression(parser, next_minimum)) {
            leave_depth(parser);
            return 0;
        }
    }

    leave_depth(parser);
    return 1;
}

static int same_name(const Token *left, const Token *right)
{
    return left->length == right->length &&
           memcmp(left->start, right->start, left->length) == 0;
}

static int add_declaration(Parser *parser, const Token *name)
{
    size_t index;

    for (index = 0u; index < parser->declaration_count; ++index) {
        if (same_name(parser->declarations[index], name)) {
            return set_error(parser->error, "GDR-E012", name->line, name->column,
                             "duplicate binding name");
        }
    }

    if (parser->declaration_count == parser->declaration_capacity) {
        size_t next = parser->declaration_capacity == 0u
            ? 16u : parser->declaration_capacity * 2u;
        const Token **grown;

        if (next < parser->declaration_capacity ||
            next > SIZE_MAX / sizeof *parser->declarations) {
            return parser_fail(parser, "GDR-E002", "declaration table limit exceeded");
        }
        grown = realloc(parser->declarations, next * sizeof *grown);
        if (grown == NULL) {
            return parser_fail(parser, "GDR-E002", "allocation failure");
        }
        parser->declarations = grown;
        parser->declaration_capacity = next;
    }

    parser->declarations[parser->declaration_count++] = name;
    return 1;
}

static int parse_section(Parser *parser)
{
    const Token *token;
    int expect_segment = 1;

    ++parser->position;
    for (;;) {
        token = peek(parser);
        if (expect_segment != 0) {
            if (token == NULL || token->kind != TOKEN_WORD) {
                return parser_fail(parser, "GDR-E013", "expected section name");
            }
            ++parser->position;
            expect_segment = 0;
        } else if (token_is(token, ".")) {
            ++parser->position;
            expect_segment = 1;
        } else {
            break;
        }
    }
    if (expect_segment != 0) {
        return parser_fail(parser, "GDR-E013", "section name cannot end with a dot");
    }
    return 1;
}

static int parse_binding(Parser *parser)
{
    const Token *name;
    const Token *token;

    ++parser->position;
    name = peek(parser);
    if (name == NULL || name->kind != TOKEN_WORD) {
        return parser_fail(parser, "GDR-E014", "expected binding name");
    }
    if (!add_declaration(parser, name)) return 0;
    ++parser->position;

    if (token_is(peek(parser), "(")) {
        ++parser->position;
        if (!token_is(peek(parser), ")")) {
            for (;;) {
                token = peek(parser);
                if (token == NULL || token->kind != TOKEN_WORD) {
                    return parser_fail(parser, "GDR-E014", "expected parameter name");
                }
                ++parser->position;
                if (!token_is(peek(parser), ",")) break;
                ++parser->position;
            }
        }
        if (!token_is(peek(parser), ")")) {
            return parser_fail(parser, "GDR-E011", "expected closing parameter parenthesis");
        }
        ++parser->position;
    }

    if (token_is(peek(parser), ":")) {
        ++parser->position;
        if (!parse_expression(parser, 1)) return 0;
    }
    if (!token_is(peek(parser), ":=")) {
        return parser_fail(parser, "GDR-E015", "expected := after binding name and optional type");
    }
    ++parser->position;
    return parse_expression(parser, 1);
}

static int parse_assertion(Parser *parser)
{
    ++parser->position;
    return parse_expression(parser, 1);
}

static int parse_statement(Parser *parser);

static int parse_block(Parser *parser)
{
    if (!enter_depth(parser)) return 0;
    if (!token_is(peek(parser), "{")) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E016", "expected repeat block");
    }
    ++parser->position;

    while (peek(parser) != NULL && !token_is(peek(parser), "}")) {
        const Token *before;
        while (peek(parser) != NULL &&
               (peek(parser)->kind == TOKEN_NEWLINE || token_is(peek(parser), ";"))) {
            ++parser->position;
        }
        if (token_is(peek(parser), "}")) break;
        before = peek(parser);
        if (before == NULL || before->kind == TOKEN_EOF) {
            leave_depth(parser);
            return parser_fail(parser, "GDR-E016", "unterminated repeat block");
        }
        if (!parse_statement(parser)) {
            leave_depth(parser);
            return 0;
        }
        if (peek(parser) == before) {
            leave_depth(parser);
            return parser_fail(parser, "GDR-E017", "parser made no progress in block");
        }
        if (peek(parser) != NULL &&
            peek(parser)->kind != TOKEN_NEWLINE &&
            !token_is(peek(parser), ";") &&
            !token_is(peek(parser), "}")) {
            leave_depth(parser);
            return parser_fail(parser, "GDR-E018", "expected statement separator");
        }
    }

    if (!token_is(peek(parser), "}")) {
        leave_depth(parser);
        return parser_fail(parser, "GDR-E016", "unterminated repeat block");
    }
    ++parser->position;
    leave_depth(parser);
    return 1;
}

static int parse_repeat(Parser *parser)
{
    const Token *count;
    size_t index;
    unsigned value = 0u;

    ++parser->position;
    count = peek(parser);
    if (count == NULL || count->kind != TOKEN_NUMBER || count->length == 0u) {
        return parser_fail(parser, "GDR-E019", "repeat requires an integer count");
    }
    for (index = 0u; index < count->length; ++index) {
        unsigned digit;
        if (count->start[index] < '0' || count->start[index] > '9') {
            return set_error(parser->error, "GDR-E019", count->line, count->column,
                             "repeat count must be an integer");
        }
        digit = (unsigned)(count->start[index] - '0');
        if (value > (GODRA_MAX_REPEAT - digit) / 10u) {
            return set_error(parser->error, "GDR-E020", count->line, count->column,
                             "repeat count exceeds the 1,000,000 syntax limit");
        }
        value = value * 10u + digit;
    }
    if (value > GODRA_MAX_REPEAT) {
        return set_error(parser->error, "GDR-E020", count->line, count->column,
                         "repeat count exceeds the 1,000,000 syntax limit");
    }
    ++parser->position;
    return parse_block(parser);
}

static int parse_statement(Parser *parser)
{
    const Token *token = peek(parser);

    if (token == NULL) return parser_fail(parser, "GDR-E021", "unexpected end of source");
    if (token_is(token, "§") || token_is(token, "section")) return parse_section(parser);
    if (token_is(token, "¤") || token_is(token, "$")) return parse_binding(parser);
    if (token_is(token, "⊢") || token_is(token, "check")) return parse_assertion(parser);
    if (token_is(token, "⟲") || token_is(token, "repeat")) return parse_repeat(parser);

    return parser_fail(parser, "GDR-E022", "expected section, binding, check or repeat statement");
}

static int parse_program(Parser *parser)
{
    size_t statement_count = 0u;

    while (peek(parser) != NULL && peek(parser)->kind != TOKEN_EOF) {
        const Token *before;
        while (peek(parser) != NULL &&
               (peek(parser)->kind == TOKEN_NEWLINE || token_is(peek(parser), ";"))) {
            ++parser->position;
        }
        if (peek(parser) == NULL || peek(parser)->kind == TOKEN_EOF) break;

        before = peek(parser);
        if (!parse_statement(parser)) return 0;
        ++statement_count;
        if (peek(parser) == before) {
            return parser_fail(parser, "GDR-E017", "parser made no progress");
        }
        if (peek(parser) != NULL &&
            peek(parser)->kind != TOKEN_NEWLINE &&
            peek(parser)->kind != TOKEN_EOF &&
            !token_is(peek(parser), ";")) {
            return parser_fail(parser, "GDR-E018", "expected statement separator");
        }
    }

    if (statement_count == 0u) {
        return set_error(parser->error, "GDR-E023", 1u, 1u, "source contains no statements");
    }
    return 1;
}

int godra_check(const char *source, GodRaError *error)
{
    TokenList tokens = {0};
    Parser parser;
    int result;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (source == NULL) {
        return set_error(error, "GDR-E024", 1u, 1u, "source is required");
    }
    if (!lex_source(source, &tokens, error)) {
        free(tokens.items);
        return 0;
    }

    memset(&parser, 0, sizeof parser);
    parser.tokens = &tokens;
    parser.error = error;
    result = parse_program(&parser);

    free(parser.declarations);
    free(tokens.items);
    return result;
}


static void godra_write_le16(unsigned char *output, uint16_t value)
{
    output[0] = (unsigned char)(value & UINT16_C(0x00FF));
    output[1] = (unsigned char)((value >> 8) & UINT16_C(0x00FF));
}

static void godra_write_le32(unsigned char *output, uint32_t value)
{
    output[0] = (unsigned char)(value & UINT32_C(0x000000FF));
    output[1] = (unsigned char)((value >> 8) & UINT32_C(0x000000FF));
    output[2] = (unsigned char)((value >> 16) & UINT32_C(0x000000FF));
    output[3] = (unsigned char)((value >> 24) & UINT32_C(0x000000FF));
}

static uint16_t godra_read_le16(const unsigned char *input)
{
    return (uint16_t)((uint16_t)input[0] | ((uint16_t)input[1] << 8));
}

static uint32_t godra_read_le32(const unsigned char *input)
{
    return (uint32_t)input[0] |
           ((uint32_t)input[1] << 8) |
           ((uint32_t)input[2] << 16) |
           ((uint32_t)input[3] << 24);
}

static uint32_t godra_crc32(const unsigned char *bytes, size_t length)
{
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    size_t index;

    for (index = 0u; index < length; ++index) {
        unsigned bit;
        crc ^= (uint32_t)bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)(0u - (crc & 1u));
            crc = (crc >> 1) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

size_t godra_exchange_size(size_t source_bytes)
{
    if (source_bytes == 0u || source_bytes > GODRA_MAX_SOURCE_BYTES ||
        source_bytes > (size_t)(UINT32_MAX - GODRA_EXCHANGE_HEADER_BYTES)) {
        return 0u;
    }
    return GODRA_EXCHANGE_HEADER_BYTES + source_bytes;
}

int godra_exchange_encode(
    const char *source,
    unsigned char *output,
    size_t output_capacity,
    size_t *written,
    GodRaError *error
)
{
    size_t source_length;
    size_t required;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (written != NULL) *written = 0u;
    if (source == NULL || output == NULL || written == NULL) {
        return set_error(error, "GDR-E025", 1u, 1u, "source, output and written are required");
    }

    if (!godra_check(source, error)) return 0;
    source_length = strlen(source);
    required = godra_exchange_size(source_length);
    if (required == 0u || output_capacity < required) {
        return set_error(error, "GDR-E025", 1u, 1u, "exchange output buffer is too small or source is oversized");
    }

    output[0] = (unsigned char)'G';
    output[1] = (unsigned char)'D';
    output[2] = (unsigned char)'R';
    output[3] = (unsigned char)'X';
    godra_write_le16(output + 4u, (uint16_t)GODRA_EXCHANGE_MAJOR);
    godra_write_le16(output + 6u, (uint16_t)GODRA_EXCHANGE_MINOR);
    godra_write_le32(output + 8u, (uint32_t)source_length);
    memcpy(output + GODRA_EXCHANGE_HEADER_BYTES, source, source_length);
    godra_write_le32(output + 12u,
        godra_crc32(output + GODRA_EXCHANGE_HEADER_BYTES, source_length));
    *written = required;
    return 1;
}

int godra_exchange_validate(
    const unsigned char *exchange,
    size_t exchange_length,
    GodRaError *error
)
{
    uint16_t major;
    uint16_t minor;
    uint32_t payload_length;
    uint32_t expected_crc;
    uint32_t actual_crc;
    char *source;
    int result;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (exchange == NULL || exchange_length < GODRA_EXCHANGE_HEADER_BYTES) {
        return set_error(error, "GDR-E026", 1u, 1u, "exchange envelope is missing or truncated");
    }
    if (exchange[0] != (unsigned char)'G' ||
        exchange[1] != (unsigned char)'D' ||
        exchange[2] != (unsigned char)'R' ||
        exchange[3] != (unsigned char)'X') {
        return set_error(error, "GDR-E026", 1u, 1u, "invalid GDX magic");
    }

    major = godra_read_le16(exchange + 4u);
    minor = godra_read_le16(exchange + 6u);
    if (major != GODRA_EXCHANGE_MAJOR || minor > GODRA_EXCHANGE_MINOR) {
        return set_error(error, "GDR-E027", 1u, 1u, "unsupported GDX version");
    }

    payload_length = godra_read_le32(exchange + 8u);
    if (payload_length == 0u ||
        payload_length > GODRA_MAX_SOURCE_BYTES ||
        exchange_length != GODRA_EXCHANGE_HEADER_BYTES + (size_t)payload_length) {
        return set_error(error, "GDR-E028", 1u, 1u, "invalid GDX payload length");
    }

    expected_crc = godra_read_le32(exchange + 12u);
    actual_crc = godra_crc32(exchange + GODRA_EXCHANGE_HEADER_BYTES, (size_t)payload_length);
    if (actual_crc != expected_crc) {
        return set_error(error, "GDR-E029", 1u, 1u, "GDX payload checksum mismatch");
    }
    if (memchr(exchange + GODRA_EXCHANGE_HEADER_BYTES, 0, (size_t)payload_length) != NULL) {
        return set_error(error, "GDR-E030", 1u, 1u, "GDX source contains an embedded NUL byte");
    }

    source = malloc((size_t)payload_length + 1u);
    if (source == NULL) {
        return set_error(error, "GDR-E031", 1u, 1u, "allocation failure while validating GDX source");
    }
    memcpy(source, exchange + GODRA_EXCHANGE_HEADER_BYTES, (size_t)payload_length);
    source[payload_length] = '\0';
    result = godra_check(source, error);
    free(source);
    return result;
}

int godra_exchange_decode(
    const unsigned char *exchange,
    size_t exchange_length,
    char *source_output,
    size_t source_capacity,
    size_t *source_bytes_written,
    GodRaError *error
)
{
    uint32_t payload_length;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (source_bytes_written != NULL) *source_bytes_written = 0u;
    if (source_output == NULL || source_bytes_written == NULL) {
        return set_error(error, "GDR-E032", 1u, 1u, "source output and byte count are required");
    }
    if (!godra_exchange_validate(exchange, exchange_length, error)) return 0;

    payload_length = godra_read_le32(exchange + 8u);
    if (source_capacity <= (size_t)payload_length) {
        return set_error(error, "GDR-E032", 1u, 1u, "decoded source buffer needs one extra NUL byte");
    }

    memcpy(source_output, exchange + GODRA_EXCHANGE_HEADER_BYTES, (size_t)payload_length);
    source_output[payload_length] = '\0';
    *source_bytes_written = (size_t)payload_length;
    return 1;
}
