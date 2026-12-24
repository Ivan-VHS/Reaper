/* golden_runner.c — bounded C17 frontend golden runner.
 *
 * The runner owns only fixed-size buffers and static case metadata. The
 * current Reaper lexer/parser APIs allocate their token and AST storage;
 * this harness does not claim end-to-end zero-allocation behavior.
 *
 * Run:
 *   reaper-golden-runner
 *   reaper-golden-runner --json
 */
#include "reaper/ast.h"
#include "reaper/lexer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifndef REAPER_SOURCE_DIR
#define REAPER_SOURCE_DIR "."
#endif

#define GOLDEN_SOURCE_CAPACITY 8192u
#define GOLDEN_PATH_CAPACITY 512u

typedef enum CaseCategory {
    CASE_POSITIVE = 0,
    CASE_NEGATIVE,
    CASE_RECOVERY
} CaseCategory;

typedef enum ParseMode {
    PARSE_EXPRESSION = 0,
    PARSE_PROGRAM
} ParseMode;

typedef struct GoldenCase {
    const char *name;
    const char *file;
    CaseCategory category;
    ParseMode parse_mode;
    bool expect_lex_success;
    bool expect_parse_success;
    const char *expected_error;
    size_t expected_error_line;
    size_t expected_error_column;
    ReaperAstKind expected_root_kind;
    size_t min_ast_nodes;
    size_t min_top_level_roots;
    const char *recovery_source;
} GoldenCase;

typedef struct CaseResult {
    bool passed;
    size_t diagnostic_count;
    size_t ast_nodes;
    size_t top_level_roots;
    size_t recovered_roots;
    char stage[16];
    char message[256];
    size_t line;
    size_t column;
} CaseResult;

static char source_buffer[GOLDEN_SOURCE_CAPACITY];
static char path_buffer[GOLDEN_PATH_CAPACITY];

static const GoldenCase cases[] = {
    {
        "pos_01_expression_precedence",
        "tests/frontend/pos_01_expression_precedence.rpr",
        CASE_POSITIVE,
        PARSE_EXPRESSION,
        true,
        true,
        NULL,
        0u,
        0u,
        REAPER_AST_BINARY,
        5u,
        0u,
        NULL
    },
    {
        "pos_02_nested_calls_and_blocks",
        "tests/frontend/pos_02_nested_calls_and_blocks.rpr",
        CASE_POSITIVE,
        PARSE_PROGRAM,
        true,
        true,
        NULL,
        0u,
        0u,
        REAPER_AST_PROGRAM,
        10u,
        3u,
        NULL
    },
    {
        "neg_01_invalid_character",
        "tests/frontend/neg_01_invalid_character.rpr",
        CASE_NEGATIVE,
        PARSE_EXPRESSION,
        false,
        false,
        "unexpected character",
        1u,
        16u,
        REAPER_AST_INTEGER,
        0u,
        0u,
        NULL
    },
    {
        "neg_02_missing_operand",
        "tests/frontend/neg_02_missing_operand.rpr",
        CASE_NEGATIVE,
        PARSE_EXPRESSION,
        true,
        false,
        "expected a literal, identifier, or parenthesized expression",
        1u,
        5u,
        REAPER_AST_INTEGER,
        0u,
        0u,
        NULL
    },
    {
        "rec_01_ast_reset_and_next_parse",
        "tests/frontend/rec_01_ast_reset_and_next_parse.rpr",
        CASE_RECOVERY,
        PARSE_PROGRAM,
        true,
        false,
        "expected an expression before statement delimiter",
        1u,
        15u,
        0,
        0u,
        0u,
        "make recovered := 42\n"
    }
};

static const char *category_name(CaseCategory category)
{
    switch (category) {
    case CASE_POSITIVE: return "positive";
    case CASE_NEGATIVE: return "negative";
    case CASE_RECOVERY: return "recovery";
    default: return "unknown";
    }
}

static void copy_text(char *destination, size_t capacity, const char *source)
{
    if (capacity == 0u) {
        return;
    }
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    (void)snprintf(destination, capacity, "%s", source);
}

static bool contains_text(const char *text, const char *part)
{
    return part == NULL || (text != NULL && strstr(text, part) != NULL);
}

static bool read_fixture(const char *relative_path, char *out, size_t capacity)
{
    FILE *file;
    size_t length;
    int trailing;
    int path_length;

    if (relative_path == NULL || out == NULL || capacity < 2u) {
        return false;
    }

    path_length = snprintf(path_buffer, sizeof path_buffer, "%s/%s",
                           REAPER_SOURCE_DIR, relative_path);
    if (path_length < 0 || (size_t)path_length >= sizeof path_buffer) {
        return false;
    }

    file = fopen(path_buffer, "rb");
    if (file == NULL) {
        return false;
    }

    length = fread(out, 1u, capacity - 1u, file);
    trailing = fgetc(file);
    if (ferror(file) != 0 || trailing != EOF) {
        (void)fclose(file);
        return false;
    }
    if (fclose(file) != 0) {
        return false;
    }

    out[length] = '\0';
    return true;
}

static bool ast_is_empty(const ReaperAst *ast)
{
    return ast != NULL &&
        ast->items == NULL &&
        ast->length == 0u &&
        ast->capacity == 0u &&
        ast->root == REAPER_AST_NO_NODE;
}

static bool count_top_level_roots(
    const ReaperAst *ast,
    size_t *out_count)
{
    uint32_t current;
    size_t count = 0u;

    if (ast == NULL || out_count == NULL ||
        ast->root >= ast->length ||
        ast->items[ast->root].kind != REAPER_AST_PROGRAM) {
        return false;
    }

    current = ast->items[ast->root].left;
    while (current != REAPER_AST_NO_NODE) {
        if (current >= ast->length ||
            ast->items[current].kind != REAPER_AST_SEQUENCE ||
            count >= ast->length) {
            return false;
        }
        ++count;
        current = ast->items[current].right;
    }

    *out_count = count;
    return true;
}

static bool parse_follow_up_program(
    const char *source,
    size_t *out_roots,
    size_t *out_nodes)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    bool success;

    if (!reaper_lex(source, &tokens, &lex_error)) {
        reaper_tokens_free(&tokens);
        return false;
    }

    success = reaper_parse_program(&tokens, &ast, &parse_error) != 0;
    reaper_tokens_free(&tokens);
    if (!success) {
        reaper_ast_free(&ast);
        return false;
    }

    success = count_top_level_roots(&ast, out_roots);
    if (out_nodes != NULL) {
        *out_nodes = ast.length;
    }
    reaper_ast_free(&ast);
    return success;
}

static CaseResult run_case(const GoldenCase *test_case)
{
    CaseResult result = {0};
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    ReaperAst ast = {0};
    bool lexed;
    bool parsed;
    bool expectations_met = true;

    copy_text(result.stage, sizeof result.stage, "harness");
    if (!read_fixture(test_case->file, source_buffer, sizeof source_buffer)) {
        copy_text(result.message, sizeof result.message,
                  "unable to read fixture or fixture exceeds fixed buffer");
        return result;
    }

    lexed = reaper_lex(source_buffer, &tokens, &lex_error) != 0;
    if (lexed != test_case->expect_lex_success) {
        expectations_met = false;
    }

    if (!lexed) {
        result.diagnostic_count = 1u;
        result.line = lex_error.line;
        result.column = lex_error.column;
        copy_text(result.stage, sizeof result.stage, "lexer");
        copy_text(result.message, sizeof result.message, lex_error.message);
        expectations_met = expectations_met &&
            test_case->expected_error != NULL &&
            contains_text(lex_error.message, test_case->expected_error) &&
            (test_case->expected_error_line == 0u ||
             lex_error.line == test_case->expected_error_line) &&
            (test_case->expected_error_column == 0u ||
             lex_error.column == test_case->expected_error_column);
        reaper_tokens_free(&tokens);
        result.passed = expectations_met;
        return result;
    }

    if (!test_case->expect_lex_success) {
        copy_text(result.message, sizeof result.message,
                  "lexer accepted an invalid fixture");
        reaper_tokens_free(&tokens);
        return result;
    }

    parsed = (test_case->parse_mode == PARSE_PROGRAM
        ? reaper_parse_program(&tokens, &ast, &parse_error)
        : reaper_parse_expression(&tokens, &ast, &parse_error)) != 0;
    reaper_tokens_free(&tokens);

    if (parsed != test_case->expect_parse_success) {
        expectations_met = false;
    }

    if (!parsed) {
        result.diagnostic_count = 1u;
        result.line = parse_error.line;
        result.column = parse_error.column;
        copy_text(result.stage, sizeof result.stage, "parser");
        copy_text(result.message, sizeof result.message, parse_error.message);
        expectations_met = expectations_met &&
            test_case->expected_error != NULL &&
            contains_text(parse_error.message, test_case->expected_error) &&
            (test_case->expected_error_line == 0u ||
             parse_error.line == test_case->expected_error_line) &&
            (test_case->expected_error_column == 0u ||
             parse_error.column == test_case->expected_error_column) &&
            ast_is_empty(&ast);

        reaper_ast_free(&ast);

        if (test_case->category == CASE_RECOVERY) {
            size_t recovered_roots = 0u;
            size_t recovered_nodes = 0u;
            const bool recovered = test_case->recovery_source != NULL &&
                parse_follow_up_program(test_case->recovery_source,
                                        &recovered_roots, &recovered_nodes);
            result.recovered_roots = recovered ? recovered_roots : 0u;
            expectations_met = expectations_met && recovered &&
                recovered_roots >= 1u && recovered_nodes > 0u;
        }

        result.passed = expectations_met;
        return result;
    }

    if (!test_case->expect_parse_success ||
        ast.root >= ast.length ||
        ast.items[ast.root].kind != test_case->expected_root_kind ||
        ast.length < test_case->min_ast_nodes) {
        expectations_met = false;
    }

    result.ast_nodes = ast.length;
    if (test_case->parse_mode == PARSE_PROGRAM) {
        if (!count_top_level_roots(&ast, &result.top_level_roots)) {
            expectations_met = false;
        } else if (result.top_level_roots < test_case->min_top_level_roots) {
            expectations_met = false;
        }
    }

    reaper_ast_free(&ast);
    result.passed = expectations_met;
    if (!expectations_met) {
        copy_text(result.message, sizeof result.message,
                  "parsed result did not match the golden AST contract");
    }
    return result;
}

static void json_write_string(const char *value)
{
    const unsigned char *cursor = (const unsigned char *)value;

    putchar('"');
    while (*cursor != '\0') {
        const unsigned char byte = *cursor++;
        switch (byte) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (byte < 0x20u) {
                (void)printf("\\u%04x", (unsigned)byte);
            } else {
                putchar((int)byte);
            }
            break;
        }
    }
    putchar('"');
}

int main(int argc, char **argv)
{
    const bool json_output = argc == 2 && strcmp(argv[1], "--json") == 0;
    const size_t total = sizeof cases / sizeof cases[0];
    size_t passed = 0u;

    if (argc > 2 || (argc == 2 && !json_output)) {
        (void)fprintf(stderr, "usage: %s [--json]\n",
                      argc > 0 ? argv[0] : "reaper-golden-runner");
        return 2;
    }

    if (json_output) {
        fputs("{\"cases\":[", stdout);
    }

    for (size_t index = 0u; index < total; ++index) {
        const GoldenCase *test_case = &cases[index];
        const CaseResult result = run_case(test_case);

        if (result.passed) {
            ++passed;
        }

        if (json_output) {
            if (index != 0u) {
                putchar(',');
            }
            fputs("{\"name\":", stdout);
            json_write_string(test_case->name);
            fputs(",\"file\":", stdout);
            json_write_string(test_case->file);
            fputs(",\"category\":", stdout);
            json_write_string(category_name(test_case->category));
            fputs(",\"status\":", stdout);
            json_write_string(result.passed ? "passed" : "failed");
            (void)printf(",\"diagnostic_count\":%zu,\"diagnostic_stage\":",
                         result.diagnostic_count);
            json_write_string(result.stage);
            fputs(",\"message\":", stdout);
            json_write_string(result.message);
            (void)printf(",\"line\":%zu,\"column\":%zu,"
                         "\"ast_nodes\":%zu,\"top_level_roots\":%zu,"
                         "\"recovered_roots\":%zu}",
                         result.line, result.column, result.ast_nodes,
                         result.top_level_roots, result.recovered_roots);
        } else if (result.passed) {
            (void)printf("[PASS] %s (%s)\n",
                         test_case->name, test_case->file);
        } else {
            (void)fprintf(stderr, "[FAIL] %s (%s): %s",
                          test_case->name, test_case->file,
                          result.message[0] != '\0'
                              ? result.message : "golden assertion failed");
            if (result.diagnostic_count != 0u) {
                (void)fprintf(stderr, " at %zu:%zu",
                              result.line, result.column);
            }
            fputc('\n', stderr);
        }
    }

    if (json_output) {
        (void)printf("],\"passed\":%zu,\"total\":%zu,\"ok\":%s}\n",
                     passed, total, passed == total ? "true" : "false");
    } else {
        (void)printf("Summary: %zu/%zu passed\n", passed, total);
    }

    return passed == total ? 0 : 1;
}
