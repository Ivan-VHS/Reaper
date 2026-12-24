#include "reaper/lexer.h"
#include "reaper/parser_recovery.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int recover_source(
    const char *source,
    size_t maximum_diagnostics,
    ReaperParseRecoveryReport *report,
    ReaperParseRecoveryError *error
) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0U, 0U};
    int recovered;

    if (!reaper_lex(source, &tokens, &lex_error)) {
        return 0;
    }
    recovered = reaper_parse_program_recovering(
        &tokens, maximum_diagnostics, report, error);
    reaper_tokens_free(&tokens);
    return recovered;
}

static size_t count_kind(const ReaperAst *ast, ReaperAstKind kind) {
    size_t count = 0U;
    for (size_t index = 0U; index < ast->length; ++index) {
        if (ast->items[index].kind == kind) {
            ++count;
        }
    }
    return count;
}

static void recovers_after_independent_top_level_errors(void) {
    const char *source =
        "make first := 1\n"
        "make broken :=\n"
        "emit first +\n"
        "make later := 3\n";
    ReaperParseRecoveryReport report = {0};
    ReaperParseRecoveryError error = {{0}};

    assert(recover_source(source, 0U, &report, &error));
    assert(error.message[0] == '\0');
    assert(report.segments_seen == 4U);
    assert(report.root_count == 2U);
    assert(report.diagnostic_count == 2U);
    assert(report.diagnostics_dropped == 0U);
    assert(report.tokens_skipped > 0U);
    assert(report.roots[0].items[report.roots[0].root].kind == REAPER_AST_PROGRAM);
    assert(report.roots[1].items[report.roots[1].root].kind == REAPER_AST_PROGRAM);
    assert(count_kind(&report.roots[0], REAPER_AST_DECLARE_IMMUTABLE) == 1U);
    assert(count_kind(&report.roots[1], REAPER_AST_DECLARE_IMMUTABLE) == 1U);
    assert(strcmp(report.diagnostics[0].code, "RPR-E0013") == 0);
    assert(strcmp(report.diagnostics[1].code, "RPR-E0013") == 0);
    assert(report.diagnostics[0].line == 2U);
    assert(report.diagnostics[1].line == 3U);
    assert(report.diagnostics[0].column > 1U);
    assert(report.diagnostics[1].column > 1U);

    reaper_parse_recovery_report_free(&report);
    assert(report.root_count == 0U && report.diagnostic_count == 0U);
}

static void diagnostic_limit_is_bounded_and_deterministic(void) {
    const char *source =
        "make first :=\n"
        "emit +\n"
        "make third :=\n"
        "emit *\n";
    ReaperParseRecoveryReport first = {0};
    ReaperParseRecoveryReport second = {0};
    ReaperParseRecoveryError error = {{0}};

    assert(recover_source(source, 2U, &first, &error));
    assert(recover_source(source, 2U, &second, &error));
    assert(first.segments_seen == 4U);
    assert(first.diagnostic_count == 2U);
    assert(first.diagnostics_dropped == 2U);
    assert(first.diagnostics_truncated == 1);
    assert(second.segments_seen == first.segments_seen);
    assert(second.diagnostic_count == first.diagnostic_count);
    for (size_t index = 0U; index < first.diagnostic_count; ++index) {
        assert(strcmp(first.diagnostics[index].code,
            second.diagnostics[index].code) == 0);
        assert(strcmp(first.diagnostics[index].message,
            second.diagnostics[index].message) == 0);
        assert(first.diagnostics[index].line == second.diagnostics[index].line);
        assert(first.diagnostics[index].column ==
            second.diagnostics[index].column);
    }

    reaper_parse_recovery_report_free(&first);
    reaper_parse_recovery_report_free(&second);
}

static void nested_delimiters_form_one_recovery_unit(void) {
    const char *source =
        "make broken := (1 + 2\n"
        "make later := 3\n";
    ReaperParseRecoveryReport report = {0};
    ReaperParseRecoveryError error = {{0}};

    assert(recover_source(source, 4U, &report, &error));
    assert(report.segments_seen == 1U);
    assert(report.root_count == 0U);
    assert(report.diagnostic_count == 1U);
    assert(report.diagnostics[0].line == 3U);

    reaper_parse_recovery_report_free(&report);
}

static void empty_and_invalid_streams_are_safe(void) {
    ReaperParseRecoveryReport report = {0};
    ReaperParseRecoveryError error = {{0}};
    ReaperToken eof = {
        .kind = REAPER_TOK_EOF,
        .text = "",
        .line = 1U,
        .column = 1U,
        .byte_start = 0U,
        .byte_end = 0U
    };
    ReaperTokenArray empty = {&eof, 1U, 1U};
    ReaperTokenArray missing_eof = {&eof, 0U, 1U};

    assert(reaper_parse_program_recovering(&empty, 4U, &report, &error));
    assert(report.segments_seen == 0U);
    assert(report.root_count == 0U);
    assert(report.diagnostic_count == 0U);
    reaper_parse_recovery_report_free(&report);

    assert(!reaper_parse_program_recovering(
        &missing_eof, 4U, &report, &error));
    assert(strstr(error.message, "EOF") != NULL);
    reaper_parse_recovery_report_free(&report);
}

int main(void) {
    recovers_after_independent_top_level_errors();
    diagnostic_limit_is_bounded_and_deterministic();
    nested_delimiters_form_one_recovery_unit();
    empty_and_invalid_streams_are_safe();
    puts("native parser recovery tests: 4 groups passed");
    return 0;
}
