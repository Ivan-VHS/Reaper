/* program_golden_runner.c — C17 golden tests for complete Reaper programs.
 *
 * The harness uses fixed-size case/result storage. The public lexer and
 * program parser still allocate token and AST buffers internally.
 *
 * Build through CMake and run:
 *   reaper-program-golden-tests
 *   reaper-program-golden-tests --json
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

#define PROGRAM_GOLDEN_SOURCE_CAPACITY 8192u
#define PROGRAM_GOLDEN_PATH_CAPACITY 512u
#define PROGRAM_GOLDEN_CASE_COUNT 3u

typedef enum ProgramCaseKind {
    PROGRAM_CASE_POSITIVE = 0,
    PROGRAM_CASE_NEGATIVE,
    PROGRAM_CASE_RECOVERY
} ProgramCaseKind;

typedef struct ProgramGoldenCase {
    const char *name;
    const char *file;
    ProgramCaseKind kind;
    const char *expected_error;
    size_t min_nodes;
    size_t min_top_level_roots;
    const char *followup_source;
    size_t min_recovered_roots;
} ProgramGoldenCase;

typedef struct ProgramDiagnostic {
    char code[16];
    char stage[16];
    char message[256];
    size_t line;
    size_t column;
} ProgramDiagnostic;

typedef struct ProgramCaseResult {
    bool passed;
    bool parse_success;
    bool ast_cleared_after_failure;
    bool followup_parse_success;
    bool ast_valid;
    size_t ast_nodes;
    size_t top_level_roots;
    size_t recovered_roots;
    ProgramDiagnostic diagnostic;
} ProgramCaseResult;

static char source_buffer[PROGRAM_GOLDEN_SOURCE_CAPACITY];
static char path_buffer[PROGRAM_GOLDEN_PATH_CAPACITY];

static const ProgramGoldenCase golden_cases[PROGRAM_GOLDEN_CASE_COUNT] = {
    {
        "pos_01_nested_calls_and_blocks",
        "tests/frontend/pos_02_nested_calls_and_blocks.rpr",
        PROGRAM_CASE_POSITIVE,
        NULL,
        10u,
        3u,
        NULL,
        0u
    },
    {
        "neg_01_program_trailing_expression_tokens",
        "tests/frontend/neg_03_program_trailing_tokens.rpr",
        PROGRAM_CASE_NEGATIVE,
        "unexpected token after expression",
        0u,
        0u,
        NULL,
        0u
    },
    {
        "rec_01_ast_reset_and_followup_program",
        "tests/frontend/rec_01_ast_reset_and_next_parse.rpr",
        PROGRAM_CASE_RECOVERY,
        "expected an expression before statement delimiter",
        0u,
        0u,
        "make recovered := 42\nemit recovered\n",
        2u
    }
};

static const char *case_kind_name(ProgramCaseKind kind)
{
    switch (kind) {
    case PROGRAM_CASE_POSITIVE: return "positive";
    case PROGRAM_CASE_NEGATIVE: return "negative";
    case PROGRAM_CASE_RECOVERY: return "recovery";
    default: return "unknown";
    }
}

static void copy_text(char *out, size_t capacity, const char *value)
{
    if (capacity == 0u) {
        return;
    }
    if (value == NULL) {
        out[0] = '\0';
        return;
    }
    (void)snprintf(out, capacity, "%s", value);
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

static bool ast_is_cleared(const ReaperAst *ast)
{
    return ast != NULL &&
        ast->items == NULL &&
        ast->length == 0u &&
        ast->capacity == 0u &&
        ast->root == REAPER_AST_NO_NODE &&
        ast->source_bytes == 0u;
}

static bool ast_is_valid(const ReaperAst *ast)
{
    if (ast == NULL || ast->items == NULL || ast->length == 0u ||
        ast->root >= ast->length ||
        ast->items[ast->root].kind != REAPER_AST_PROGRAM) {
        return false;
    }

    for (size_t index = 0u; index < ast->length; ++index) {
        const ReaperAstNode *node = &ast->items[index];

        if (node->text == NULL || node->byte_start > node->byte_end ||
            node->byte_end > ast->source_bytes) {
            return false;
        }
        if (node->left != REAPER_AST_NO_NODE && node->left >= ast->length) {
            return false;
        }
        if (node->right != REAPER_AST_NO_NODE && node->right >= ast->length) {
            return false;
        }
    }

    return true;
}

static bool count_top_level_roots(const ReaperAst *ast, size_t *out_count)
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

static bool parse_program_source(
    const char *source,
    ReaperAst *ast,
    ProgramDiagnostic *diagnostic)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    bool lexed;
    bool parsed = false;

    if (source == NULL || ast == NULL) {
        return false;
    }

    if (diagnostic != NULL) {
        memset(diagnostic, 0, sizeof *diagnostic);
    }

    lexed = reaper_lex(source, &tokens, &lex_error) != 0;
    if (!lexed) {
        if (diagnostic != NULL) {
            copy_text(diagnostic->code, sizeof diagnostic->code, "RPR-E0001");
            copy_text(diagnostic->stage, sizeof diagnostic->stage, "lexer");
            copy_text(diagnostic->message, sizeof diagnostic->message,
                      lex_error.message);
            diagnostic->line = lex_error.line;
            diagnostic->column = lex_error.column;
        }
        reaper_tokens_free(&tokens);
        return false;
    }

    parsed = reaper_parse_program(&tokens, ast, &parse_error) != 0;
    reaper_tokens_free(&tokens);

    if (!parsed && diagnostic != NULL) {
        /* Stable public diagnostic IDs are not yet part of the parser ABI. */
        copy_text(diagnostic->code, sizeof diagnostic->code, "RPR-E0013");
        copy_text(diagnostic->stage, sizeof diagnostic->stage, "parser");
        copy_text(diagnostic->message, sizeof diagnostic->message,
                  parse_error.message);
        diagnostic->line = parse_error.line;
        diagnostic->column = parse_error.column;
    }

    return parsed;
}

static void run_case(
    const ProgramGoldenCase *test_case,
    ProgramCaseResult *result)
{
    ReaperAst ast = {0};
    size_t roots = 0u;
    bool parsed;
    bool passed;

    memset(result, 0, sizeof *result);
    if (!read_fixture(test_case->file, source_buffer, sizeof source_buffer)) {
        copy_text(result->diagnostic.stage, sizeof result->diagnostic.stage,
                  "harness");
        copy_text(result->diagnostic.message,
                  sizeof result->diagnostic.message,
                  "unable to read fixture or fixture exceeds fixed buffer");
        return;
    }

    parsed = parse_program_source(source_buffer, &ast, &result->diagnostic);
    result->parse_success = parsed;

    if (parsed) {
        result->ast_valid = ast_is_valid(&ast);
        result->ast_nodes = ast.length;
        if (result->ast_valid) {
            result->ast_valid = count_top_level_roots(&ast, &roots);
            result->top_level_roots = roots;
        }
    } else {
        result->ast_cleared_after_failure = ast_is_cleared(&ast);
    }

    passed = parsed == (test_case->kind == PROGRAM_CASE_POSITIVE);

    if (test_case->kind == PROGRAM_CASE_POSITIVE) {
        passed = passed && result->ast_valid &&
            result->ast_nodes >= test_case->min_nodes &&
            result->top_level_roots >= test_case->min_top_level_roots;
    } else {
        passed = passed && result->ast_cleared_after_failure &&
            test_case->expected_error != NULL &&
            strstr(result->diagnostic.message, test_case->expected_error) != NULL &&
            result->diagnostic.line > 0u &&
            result->diagnostic.column > 0u;
    }

    if (test_case->kind == PROGRAM_CASE_RECOVERY) {
        ReaperAst followup_ast = {0};
        ProgramDiagnostic followup_diagnostic;
        size_t followup_roots = 0u;

        result->followup_parse_success = test_case->followup_source != NULL &&
            parse_program_source(test_case->followup_source,
                                 &followup_ast, &followup_diagnostic);
        if (result->followup_parse_success &&
            ast_is_valid(&followup_ast) &&
            count_top_level_roots(&followup_ast, &followup_roots)) {
            result->recovered_roots = followup_roots;
        } else {
            result->followup_parse_success = false;
        }

        passed = passed && result->followup_parse_success &&
            result->recovered_roots >= test_case->min_recovered_roots;
        reaper_ast_free(&followup_ast);
    }

    reaper_ast_free(&ast);
    result->passed = passed;
}

static void json_print_string(FILE *output, const char *value)
{
    static const char hex[] = "0123456789abcdef";
    const unsigned char *cursor = (const unsigned char *)value;

    fputc('"', output);
    while (*cursor != 0u) {
        const unsigned char ch = *cursor++;
        switch (ch) {
        case '"': fputs("\\\"", output); break;
        case '\\': fputs("\\\\", output); break;
        case '\b': fputs("\\b", output); break;
        case '\f': fputs("\\f", output); break;
        case '\n': fputs("\\n", output); break;
        case '\r': fputs("\\r", output); break;
        case '\t': fputs("\\t", output); break;
        default:
            if (ch < 0x20u) {
                fputs("\\u00", output);
                fputc(hex[(ch >> 4u) & 0x0fu], output);
                fputc(hex[ch & 0x0fu], output);
            } else {
                fputc((int)ch, output);
            }
            break;
        }
    }
    fputc('"', output);
}

static void print_json_report(
    const ProgramCaseResult *results,
    size_t total,
    size_t passed)
{
    puts("{");
    puts("  \"suite\": \"reaper_program_frontend_golden\",");
    printf("  \"summary\": {\"passed\": %zu, \"failed\": %zu, \"total\": %zu},\n",
           passed, total - passed, total);
    puts("  \"cases\": [");

    for (size_t index = 0u; index < total; ++index) {
        const ProgramGoldenCase *test_case = &golden_cases[index];
        const ProgramCaseResult *result = &results[index];

        printf("    {\"name\": ");
        json_print_string(stdout, test_case->name);
        fputs(", \"file\": ", stdout);
        json_print_string(stdout, test_case->file);
        fputs(", \"kind\": ", stdout);
        json_print_string(stdout, case_kind_name(test_case->kind));
        printf(", \"passed\": %s, \"parse_success\": %s, "
               "\"ast_valid\": %s, \"ast_nodes\": %zu, "
               "\"top_level_roots\": %zu, "
               "\"ast_cleared_after_failure\": %s, "
               "\"followup_parse_success\": %s, "
               "\"recovered_roots\": %zu, \"diagnostic\": {\"code\": ",
               result->passed ? "true" : "false",
               result->parse_success ? "true" : "false",
               result->ast_valid ? "true" : "false",
               result->ast_nodes,
               result->top_level_roots,
               result->ast_cleared_after_failure ? "true" : "false",
               result->followup_parse_success ? "true" : "false",
               result->recovered_roots);
        json_print_string(stdout, result->diagnostic.code);
        fputs(", \"stage\": ", stdout);
        json_print_string(stdout, result->diagnostic.stage);
        fputs(", \"message\": ", stdout);
        json_print_string(stdout, result->diagnostic.message);
        printf(", \"line\": %zu, \"column\": %zu}}%s\n",
               result->diagnostic.line, result->diagnostic.column,
               index + 1u < total ? "," : "");
    }

    puts("  ]");
    puts("}");
}

static void print_text_report(
    const ProgramCaseResult *results,
    size_t total,
    size_t passed)
{
    for (size_t index = 0u; index < total; ++index) {
        const ProgramGoldenCase *test_case = &golden_cases[index];
        const ProgramCaseResult *result = &results[index];
        FILE *output = result->passed ? stdout : stderr;

        fprintf(output, "[%s] %s (%s)\n",
                result->passed ? "PASS" : "FAIL",
                test_case->name, case_kind_name(test_case->kind));

        if (result->diagnostic.message[0] != '\0') {
            fprintf(output, "  %s %s at %zu:%zu: %s\n",
                    result->diagnostic.code,
                    result->diagnostic.stage,
                    result->diagnostic.line,
                    result->diagnostic.column,
                    result->diagnostic.message);
        }
        if (test_case->kind == PROGRAM_CASE_POSITIVE) {
            fprintf(output, "  AST nodes: %zu; top-level roots: %zu\n",
                    result->ast_nodes, result->top_level_roots);
        }
        if (test_case->kind == PROGRAM_CASE_RECOVERY) {
            fprintf(output,
                    "  AST cleared: %s; follow-up roots: %zu\n",
                    result->ast_cleared_after_failure ? "yes" : "no",
                    result->recovered_roots);
        }
    }

    printf("Summary: %zu/%zu passed\n", passed, total);
}

int main(int argc, char **argv)
{
    const bool json_mode = argc == 2 && strcmp(argv[1], "--json") == 0;
    ProgramCaseResult results[PROGRAM_GOLDEN_CASE_COUNT];
    size_t passed = 0u;

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("Usage: reaper-program-golden-tests [--json|--help]");
        return 0;
    }
    if (argc > 2 || (argc == 2 && !json_mode)) {
        fprintf(stderr, "Usage: %s [--json|--help]\n",
                argc > 0 ? argv[0] : "reaper-program-golden-tests");
        return 2;
    }

    for (size_t index = 0u; index < PROGRAM_GOLDEN_CASE_COUNT; ++index) {
        run_case(&golden_cases[index], &results[index]);
        if (results[index].passed) {
            ++passed;
        }
    }

    if (json_mode) {
        print_json_report(results, PROGRAM_GOLDEN_CASE_COUNT, passed);
    } else {
        print_text_report(results, PROGRAM_GOLDEN_CASE_COUNT, passed);
    }

    return passed == PROGRAM_GOLDEN_CASE_COUNT ? 0 : 1;
}
