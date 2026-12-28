#include "reaper/source_audit.h"

#include <stdio.h>
#include <string.h>

static void set_argument_error(ReaperLexError *error, const char *message)
{
    if (error == NULL) {
        return;
    }

    memset(error, 0, sizeof *error);
    (void)snprintf(error->message, sizeof error->message, "%s", message);
    error->line = 1u;
    error->column = 1u;
}

int reaper_source_audit_rpr(const char *source,
                            ReaperSourceAudit *audit,
                            ReaperLexError *error)
{
    ReaperTokenArray tokens = {0};
    ReaperSourceAudit result = {0};

    if (audit == NULL) {
        set_argument_error(error, "source audit output must not be null");
        return 0;
    }

    memset(audit, 0, sizeof *audit);
    if (source == NULL) {
        set_argument_error(error, "source audit input must not be null");
        return 0;
    }

    if (!reaper_lex(source, &tokens, error)) {
        return 0;
    }

    for (size_t index = 0u; index < tokens.length; ++index) {
        const ReaperToken *token = &tokens.items[index];

        if (token->kind == REAPER_TOK_EOF) {
            continue;
        }

        ++result.token_count;
        if (token->kind == REAPER_TOK_IDENTIFIER) {
            ++result.identifier_count;
        } else if (token->kind == REAPER_TOK_OPERATOR &&
                   strcmp(token->text, "::") == 0) {
            ++result.flow_operator_count;
        } else if (token->kind == REAPER_TOK_CATALOG_OPERATOR) {
            ++result.catalogue_operator_count;
        }
    }

    *audit = result;
    reaper_tokens_free(&tokens);
    return 1;
}
