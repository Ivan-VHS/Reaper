#ifndef REAPER_SOURCE_AUDIT_H
#define REAPER_SOURCE_AUDIT_H

#include "reaper/lexer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    size_t token_count;
    size_t identifier_count;
    size_t flow_operator_count;
    size_t catalogue_operator_count;
} ReaperSourceAudit;

/*
 * Lexically audit a Reaper source unit before it is admitted to a migration
 * or conformance batch. The function does not rewrite source or infer parser
 * or runtime support. Legacy spellings rejected by the canonical lexer (for
 * example `|>`) are returned as lexical errors.
 */
int reaper_source_audit_rpr(const char *source,
                            ReaperSourceAudit *audit,
                            ReaperLexError *error);

#ifdef __cplusplus
}
#endif

#endif
