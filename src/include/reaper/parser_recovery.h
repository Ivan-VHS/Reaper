#ifndef REAPER_PARSER_RECOVERY_H
#define REAPER_PARSER_RECOVERY_H

#include "reaper/ast.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PARSE_RECOVERY_DEFAULT_DIAGNOSTICS 64u
#define REAPER_PARSE_RECOVERY_MAX_DIAGNOSTICS 256u

typedef struct ReaperRecoveryDiagnostic {
    char code[16];
    char message[256];
    size_t line;
    size_t column;
    size_t byte_start;
    size_t byte_end;
} ReaperRecoveryDiagnostic;

/*
 * Each recovered root is an independently owned REAPER_AST_PROGRAM. This
 * keeps ownership explicit: a consumer may lower successful units while
 * still presenting diagnostics from rejected units.
 */
typedef struct ReaperParseRecoveryReport {
    ReaperAst *roots;
    size_t root_count;
    size_t root_capacity;
    ReaperRecoveryDiagnostic *diagnostics;
    size_t diagnostic_count;
    size_t diagnostic_capacity;
    size_t segments_seen;
    size_t tokens_skipped;
    size_t diagnostics_dropped;
    int diagnostics_truncated;
} ReaperParseRecoveryReport;

typedef struct ReaperParseRecoveryError {
    char message[256];
} ReaperParseRecoveryError;

/*
 * Parse top-level units independently, synchronizing at NEWLINE or ';' only
 * when parentheses, brackets and braces are balanced. Syntax failures are
 * returned in the report; the function returns 0 only for invalid arguments
 * or resource/overflow failures.
 *
 * A zero maximum selects the default diagnostic limit. Larger values are
 * capped at REAPER_PARSE_RECOVERY_MAX_DIAGNOSTICS. The caller must pass an
 * empty/zero-initialized report and release it with
 * reaper_parse_recovery_report_free().
 *
 * Recovery is currently top-level: an invalid statement inside a block
 * rejects that complete block unit. An unterminated delimiter keeps the
 * remainder of the file in one unit and is diagnosed at EOF.
 */
int reaper_parse_program_recovering(
    const ReaperTokenArray *tokens,
    size_t maximum_diagnostics,
    ReaperParseRecoveryReport *out,
    ReaperParseRecoveryError *error
);

void reaper_parse_recovery_report_free(ReaperParseRecoveryReport *report);

#ifdef __cplusplus
}
#endif

#endif
