/*
 * Reaper native frontend golden runner (C17).
 *
 * Case/result storage is fixed-size and AST nodes use a caller-owned arena.
 * The current public lexer API owns token buffers through malloc, so the full
 * lexer+parser pipeline is not allocation-free.
 *
 * Build:
 *   cmake -S . -B build -DBUILD_TESTING=ON
 *   cmake --build build --target reaper-frontend-golden-tests
 * Run:
 *   ./build/reaper-frontend-golden-tests
 *   ./build/reaper-frontend-golden-tests --json
 */
#include "reaper/ast.h"
#include "reaper/lexer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define GOLDEN_ARENA_BYTES (64u * 1024u)
#define GOLDEN_DIAG_CAPACITY 4u
#define GOLDEN_TEXT_CAPACITY 48u

typedef enum GoldenCaseKind {
    GOLDEN_POSITIVE = 0,
    GOLDEN_NEGATIVE,
    GOLDEN_RECOVERY
} GoldenCaseKind;

typedef struct GoldenDiagnostic {
    char code[16];
    char severity[12];
    char stage[12];
    char message[256];
    size_t line;
    size_t column;
} GoldenDiagnostic;

typedef struct GoldenDiagnosticList {
    GoldenDiagnostic items[GOLDEN_DIAG_CAPACITY];
    size_t count;
    bool overflow;
} GoldenDiagnosticList;

typedef struct GoldenCase {
    const char *name;
    GoldenCaseKind kind;
    const char *source;
    const char *followup_source;
    const char *expected_code;
    const char *expected_root_text;
    const char *expected_right_text;
    bool expected_parse_success;
} GoldenCase;

typedef struct GoldenParseSnapshot {
    bool success;
    bool ast_valid;
    size_t node_count;
    size_t source_bytes;
    ReaperAstKind root_kind;
    char root_text[GOLDEN_TEXT_CAPACITY];
    char right_text[GOLDEN_TEXT_CAPACITY];
} GoldenParseSnapshot;

typedef struct GoldenCaseResult {
    bool passed;
    bool has_error_node;
    bool followup_parse_success;
    size_t recovered_roots;
    GoldenDiagnosticList diagnostics;
    GoldenParseSnapshot primary;
} GoldenCaseResult;

typedef union GoldenArenaStorage {
    max_align_t alignment;
    unsigned char bytes[GOLDEN_ARENA_BYTES];
} GoldenArenaStorage;

static const char *golden_case_kind_name(GoldenCaseKind kind)
{
    switch (kind) {
    case GOLDEN_POSITIVE: return "positive";
    case GOLDEN_NEGATIVE: return "negative";
    case GOLDEN_RECOVERY: return "recovery";
    default: return "unknown";
    }
}

static void diagnostic_push(
    GoldenDiagnosticList *list,
    const char *code,
    const char *stage,
    size_t line,
    size_t column,
    const char *message)
{
    GoldenDiagnostic *item;

    if (list->count >= GOLDEN_DIAG_CAPACITY) {
        list->overflow = true;
        return;
    }

    item = &list->items[list->count++];
    (void)snprintf(item->code, sizeof item->code, "%s", code);
    (void)snprintf(item->severity, sizeof item->severity, "%s", "error");
    (void)snprintf(item->stage, sizeof item->stage, "%s", stage);
    (void)snprintf(item->message, sizeof item->message, "%s", message);
    item->line = line;
    item->column = column;
}

static const ReaperToken *token_at_location(
    const ReaperTokenArray *tokens,
    size_t line,
    size_t column)
{
    if (tokens == NULL) {
        return NULL;
    }

    for (size_t index = 0u; index < tokens->length; ++index) {
        const ReaperToken *token = &tokens->items[index];
        if (token->line == line && token->column == column) {
            return token;
        }
    }

    return NULL;
}

static const char *parser_diagnostic_code(
    const ReaperTokenArray *tokens,
    const ReaperParseError *error)
{
    const ReaperToken *token;

    token = error != NULL
        ? token_at_location(tokens, error->line, error->column)
        : NULL;
    if (token != NULL && token->text != NULL &&
        (strcmp(token->text, ")") == 0 ||
         strcmp(token->text, "}") == 0 ||
         strcmp(token->text, "]") == 0)) {
        return "RPR-E0014";
    }

    return "RPR-E0013";
}

static bool ast_is_valid(const ReaperAst *ast)
{
    if (ast == NULL || ast->items == NULL || ast->length == 0u ||
        ast->root >= ast->length) {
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

static bool parse_source(
    const char *source,
    GoldenParseSnapshot *snapshot,
    GoldenDiagnostic *diagnostic)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperParseError parse_error = {{0}, 0u, 0u};
    GoldenArenaStorage storage;
    ReaperArena arena = {0};
    ReaperAst ast = {0};
    bool lexed;
    bool parsed = false;
    bool arena_ready = false;

    memset(snapshot, 0, sizeof *snapshot);
    if (diagnostic != NULL) {
        memset(diagnostic, 0, sizeof *diagnostic);
    }

    lexed = reaper_lex(source, &tokens, &lex_error) != 0;
    if (!lexed) {
        if (diagnostic != NULL) {
            (void)snprintf(diagnostic->code, sizeof diagnostic->code,
                "%s", "RPR-E0001");
            (void)snprintf(diagnostic->severity, sizeof diagnostic->severity,
                "%s", "error");
            (void)snprintf(diagnostic->stage, sizeof diagnostic->stage,
                "%s", "lexer");
            (void)snprintf(diagnostic->message, sizeof diagnostic->message,
                "%s", lex_error.message[0] != '\0'
                    ? lex_error.message : "invalid source character or token");
            diagnostic->line = lex_error.line;
            diagnostic->column = lex_error.column;
        }
        reaper_tokens_free(&tokens);
        return false;
    }

    if (reaper_arena_init(&arena, storage.bytes, sizeof storage.bytes) ==
        REAPER_MEMORY_OK) {
        arena_ready = true;
        parsed = reaper_parse_expression_in_arena(
            &tokens, &arena, &ast, &parse_error) != 0;
    } else {
        (void)snprintf(parse_error.message, sizeof parse_error.message,
            "%s", "unable to initialize fixed AST arena");
        parse_error.line = 1u;
        parse_error.column = 1u;
    }

    snapshot->success = parsed;
    if (parsed) {
        snapshot->ast_valid = ast_is_valid(&ast);
        snapshot->node_count = ast.length;
        snapshot->source_bytes = ast.source_bytes;

        if (snapshot->ast_valid) {
            const ReaperAstNode *root = &ast.items[ast.root];
            snapshot->root_kind = root->kind;
            (void)snprintf(snapshot->root_text, sizeof snapshot->root_text,
                "%s", root->text);
            if (root->right != REAPER_AST_NO_NODE) {
                (void)snprintf(snapshot->right_text,
                    sizeof snapshot->right_text, "%s",
                    ast.items[root->right].text);
            }
        }
    } else if (diagnostic != NULL) {
        const char *code = parser_diagnostic_code(&tokens, &parse_error);
        (void)snprintf(diagnostic->code, sizeof diagnostic->code, "%s", code);
        (void)snprintf(diagnostic->severity, sizeof diagnostic->severity,
            "%s", "error");
        (void)snprintf(diagnostic->stage, sizeof diagnostic->stage,
            "%s", "parser");
        (void)snprintf(diagnostic->message, sizeof diagnostic->message,
            "%s", parse_error.message[0] != '\0'
                ? parse_error.message : "invalid Reaper syntax");
        diagnostic->line = parse_error.line;
        diagnostic->column = parse_error.column;
    }

    reaper_tokens_free(&tokens);
    if (arena_ready) {
        (void)reaper_arena_destroy(&arena);
    }
    return parsed;
}

static bool diagnostic_matches(
    const GoldenDiagnosticList *actual,
    const char *expected_code)
{
    if (expected_code == NULL) {
        return actual->count == 0u;
    }
    return actual->count == 1u &&
        strcmp(actual->items[0].code, expected_code) == 0;
}

static void run_case(const GoldenCase *test_case, GoldenCaseResult *result)
{
    GoldenDiagnostic diagnostic;
    bool primary_success;
    bool passed;

    memset(result, 0, sizeof *result);
    primary_success = parse_source(
        test_case->source, &result->primary, &diagnostic);

    if (!primary_success || diagnostic.code[0] != '\0') {
        diagnostic_push(&result->diagnostics,
            diagnostic.code[0] != '\0' ? diagnostic.code : "RPR-E0013",
            diagnostic.stage[0] != '\0' ? diagnostic.stage : "parser",
            diagnostic.line, diagnostic.column,
            diagnostic.message[0] != '\0'
                ? diagnostic.message : "invalid Reaper syntax");
    }

    if (test_case->kind == GOLDEN_RECOVERY) {
        GoldenParseSnapshot followup;
        GoldenDiagnostic followup_diagnostic;
        if (test_case->followup_source != NULL) {
            result->followup_parse_success = parse_source(
                test_case->followup_source, &followup, &followup_diagnostic);
            if (result->followup_parse_success && followup.ast_valid) {
                /* The current expression parser exposes one root per parse. */
                result->recovered_roots = 1u;
            } else if (followup_diagnostic.code[0] != '\0') {
                diagnostic_push(&result->diagnostics,
                    followup_diagnostic.code, followup_diagnostic.stage,
                    followup_diagnostic.line, followup_diagnostic.column,
                    followup_diagnostic.message);
            }
        }
    }

    /* The production parser clears failed ASTs; it does not emit error nodes. */
    result->has_error_node = false;

    passed = primary_success == test_case->expected_parse_success;
    passed = passed && diagnostic_matches(
        &result->diagnostics, test_case->expected_code);

    if (test_case->expected_parse_success) {
        passed = passed && result->primary.ast_valid;
        if (test_case->expected_root_text != NULL) {
            passed = passed && strcmp(result->primary.root_text,
                test_case->expected_root_text) == 0;
        }
        if (test_case->expected_right_text != NULL) {
            passed = passed && strcmp(result->primary.right_text,
                test_case->expected_right_text) == 0;
        }
    }

    if (test_case->kind == GOLDEN_RECOVERY) {
        passed = passed && !primary_success &&
            result->followup_parse_success && result->recovered_roots >= 1u;
    }

    result->passed = passed;
}

static void json_print_string(FILE *output, const char *value)
{
    static const char hex[] = "0123456789abcdef";
    const unsigned char *cursor = (const unsigned char *)value;

    fputc('"', output);
    while (*cursor != 0u) {
        unsigned char ch = *cursor++;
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
    const GoldenCase *cases,
    const GoldenCaseResult *results,
    size_t total,
    size_t passed)
{
    FILE *output = stdout;

    fputs("{\n  \"suite\": \"reaper_frontend_golden\",\n", output);
    fprintf(output,
        "  \"summary\": { \"passed\": %zu, \"failed\": %zu, \"total\": %zu },\n",
        passed, total - passed, total);
    fputs("  \"results\": [\n", output);

    for (size_t index = 0u; index < total; ++index) {
        const GoldenCase *test_case = &cases[index];
        const GoldenCaseResult *result = &results[index];

        fputs("    {\n      \"name\": ", output);
        json_print_string(output, test_case->name);
        fputs(",\n      \"file\": \"<embedded>\",\n      \"kind\": ", output);
        json_print_string(output, golden_case_kind_name(test_case->kind));
        fprintf(output,
            ",\n      \"passed\": %s,\n      \"parse_success\": %s,\n      \"has_error_node\": %s,\n      \"followup_parse_success\": %s,\n      \"recovered_roots\": %zu,\n      \"diagnostics_overflow\": %s,\n      \"diagnostics\": [",
            result->passed ? "true" : "false",
            result->primary.success ? "true" : "false",
            result->has_error_node ? "true" : "false",
            result->followup_parse_success ? "true" : "false",
            result->recovered_roots,
            result->diagnostics.overflow ? "true" : "false");

        for (size_t diag_index = 0u;
             diag_index < result->diagnostics.count; ++diag_index) {
            const GoldenDiagnostic *diag =
                &result->diagnostics.items[diag_index];
            fputs(diag_index == 0u ? "\n        { \"code\": "
                                   : ",\n        { \"code\": ", output);
            json_print_string(output, diag->code);
            fputs(", \"severity\": ", output);
            json_print_string(output, diag->severity);
            fputs(", \"stage\": ", output);
            json_print_string(output, diag->stage);
            fprintf(output, ", \"line\": %zu, \"column\": %zu, \"message\": ",
                diag->line, diag->column);
            json_print_string(output, diag->message);
            fputs(" }", output);
        }
        if (result->diagnostics.count != 0u) {
            fputc('\n', output);
            fputs("      ", output);
        }
        fputs("]\n    }", output);
        if (index + 1u < total) {
            fputc(',', output);
        }
        fputc('\n', output);
    }

    fputs("  ]\n}\n", output);
}

static void print_text_report(
    const GoldenCase *cases,
    const GoldenCaseResult *results,
    size_t total,
    size_t passed)
{
    for (size_t index = 0u; index < total; ++index) {
        const GoldenCase *test_case = &cases[index];
        const GoldenCaseResult *result = &results[index];
        FILE *output = result->passed ? stdout : stderr;

        fprintf(output, "[%s] %s (%s)\n",
            result->passed ? "PASS" : "FAIL",
            test_case->name, golden_case_kind_name(test_case->kind));

        for (size_t diag_index = 0u;
             diag_index < result->diagnostics.count; ++diag_index) {
            const GoldenDiagnostic *diag =
                &result->diagnostics.items[diag_index];
            fprintf(output, "  %s %s at %zu:%zu: %s\n",
                diag->code, diag->stage, diag->line, diag->column,
                diag->message);
        }
    }

    printf("Summary: %zu/%zu passed\n", passed, total);
}

int main(int argc, char **argv)
{
    bool json_mode = false;
    static const GoldenCase cases[] = {
        {
            "pos_01_precedence",
            GOLDEN_POSITIVE,
            "1 + 2 * 3",
            NULL,
            NULL,
            "+",
            "*",
            true
        },
        {
            "pos_02_right_associative_power",
            GOLDEN_POSITIVE,
            "2 ** 3 ** 4",
            NULL,
            NULL,
            "**",
            "**",
            true
        },
        {
            "pos_03_unicode_bridge_and_coalesce",
            GOLDEN_POSITIVE,
            "значение :: обработать ?? 7",
            NULL,
            NULL,
            "::",
            NULL,
            true
        },
        {
            "pos_04_boolean_aliases",
            GOLDEN_POSITIVE,
            "истина и не ложь",
            NULL,
            NULL,
            "and",
            NULL,
            true
        },
        {
            "pos_05_escaped_string",
            GOLDEN_POSITIVE,
            "value + \"a\\\"b\"",
            NULL,
            NULL,
            "+",
            NULL,
            true
        },
        {
            "pos_06_unicode_source_spans",
            GOLDEN_POSITIVE,
            "é + 2",
            NULL,
            NULL,
            "+",
            NULL,
            true
        },
        {
            "neg_01_trailing_expression",
            GOLDEN_NEGATIVE,
            "1 2",
            NULL,
            "RPR-E0013",
            NULL,
            NULL,
            false
        },
        {
            "neg_02_unexpected_closing_delimiter",
            GOLDEN_NEGATIVE,
            "1 + )",
            NULL,
            "RPR-E0014",
            NULL,
            NULL,
            false
        },
        {
            "neg_03_missing_closing_parenthesis",
            GOLDEN_NEGATIVE,
            "(1 + 2",
            NULL,
            "RPR-E0013",
            NULL,
            NULL,
            false
        },
        {
            "neg_04_missing_right_operand",
            GOLDEN_NEGATIVE,
            "left +",
            NULL,
            "RPR-E0013",
            NULL,
            NULL,
            false
        },
        {
            "neg_05_invalid_source_character",
            GOLDEN_NEGATIVE,
            "\x60x\x60",
            NULL,
            "RPR-E0001",
            NULL,
            NULL,
            false
        },
        {
            "neg_06_unterminated_string",
            GOLDEN_NEGATIVE,
            "\"unterminated",
            NULL,
            "RPR-E0001",
            NULL,
            NULL,
            false
        },
        {
            "rec_01_parser_reusable_after_failure",
            GOLDEN_RECOVERY,
            "1 + )",
            "valid_value + 2",
            "RPR-E0014",
            NULL,
            NULL,
            false
        },
        {
            "rec_02_lexer_failure_does_not_poison_next_parse",
            GOLDEN_RECOVERY,
            "\x60" "broken" "\x60",
            "valid_value * 3",
            "RPR-E0001",
            NULL,
            NULL,
            false
        }
    };
    enum { CASE_COUNT = sizeof cases / sizeof cases[0] };
    GoldenCaseResult results[CASE_COUNT];
    size_t passed = 0u;

    if (argc == 2 && strcmp(argv[1], "--json") == 0) {
        json_mode = true;
    } else if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        puts("Usage: reaper-frontend-golden-tests [--json]");
        return 0;
    } else if (argc != 1) {
        fprintf(stderr,
            "Usage: reaper-frontend-golden-tests [--json|--help]\n");
        return 2;
    }

    for (size_t index = 0u; index < CASE_COUNT; ++index) {
        run_case(&cases[index], &results[index]);
        if (results[index].passed) {
            ++passed;
        }
    }

    if (json_mode) {
        print_json_report(cases, results, CASE_COUNT, passed);
    } else {
        print_text_report(cases, results, CASE_COUNT, passed);
    }

    return passed == CASE_COUNT ? 0 : 1;
}
