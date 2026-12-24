#include "reaper/parser_recovery.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_recovery_error(
    ReaperParseRecoveryError *error,
    const char *message
) {
    if (error != NULL) {
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
}

void reaper_parse_recovery_report_free(ReaperParseRecoveryReport *report) {
    if (report == NULL) {
        return;
    }

    for (size_t index = 0U; index < report->root_count; ++index) {
        reaper_ast_free(&report->roots[index]);
    }
    free(report->roots);
    free(report->diagnostics);
    memset(report, 0, sizeof *report);
}

static int append_root(ReaperParseRecoveryReport *report, ReaperAst *root) {
    if (report->root_count == report->root_capacity) {
        size_t next_capacity = report->root_capacity == 0U
            ? 4U : report->root_capacity * 2U;
        ReaperAst *next_roots;

        if (next_capacity < report->root_capacity ||
            next_capacity > SIZE_MAX / sizeof *report->roots) {
            return 0;
        }

        next_roots = (ReaperAst *)realloc(
            report->roots,
            next_capacity * sizeof *report->roots
        );
        if (next_roots == NULL) {
            return 0;
        }

        report->roots = next_roots;
        report->root_capacity = next_capacity;
    }

    report->roots[report->root_count++] = *root;
    memset(root, 0, sizeof *root);
    root->root = REAPER_AST_NO_NODE;
    return 1;
}

static int append_diagnostic(
    ReaperParseRecoveryReport *report,
    const ReaperParseError *parse_error,
    const ReaperTokenArray *tokens,
    size_t start,
    size_t end,
    size_t maximum_diagnostics
) {
    const ReaperToken *anchor = NULL;

    if (report->diagnostic_count >= maximum_diagnostics) {
        ++report->diagnostics_dropped;
        report->diagnostics_truncated = 1;
        return 1;
    }

    for (size_t index = start; index < end; ++index) {
        const ReaperToken *token = &tokens->items[index];
        if (token->line == parse_error->line &&
            token->column == parse_error->column) {
            anchor = token;
            break;
        }
        if (token->line < parse_error->line ||
            (token->line == parse_error->line &&
             token->column < parse_error->column)) {
            anchor = token;
        }
    }

    if (report->diagnostic_count == report->diagnostic_capacity) {
        size_t next_capacity = report->diagnostic_capacity == 0U
            ? 4U : report->diagnostic_capacity * 2U;
        ReaperRecoveryDiagnostic *next_diagnostics;

        if (next_capacity < report->diagnostic_capacity ||
            next_capacity > maximum_diagnostics) {
            next_capacity = maximum_diagnostics;
        }
        if (next_capacity <= report->diagnostic_capacity ||
            next_capacity > SIZE_MAX / sizeof *report->diagnostics) {
            return 0;
        }

        next_diagnostics = (ReaperRecoveryDiagnostic *)realloc(
            report->diagnostics,
            next_capacity * sizeof *report->diagnostics
        );
        if (next_diagnostics == NULL) {
            return 0;
        }

        report->diagnostics = next_diagnostics;
        report->diagnostic_capacity = next_capacity;
    }

    {
        ReaperRecoveryDiagnostic *diagnostic =
            &report->diagnostics[report->diagnostic_count++];
        memset(diagnostic, 0, sizeof *diagnostic);
        (void)snprintf(diagnostic->code, sizeof diagnostic->code,
            "%s", "RPR-E0013");
        (void)snprintf(diagnostic->message, sizeof diagnostic->message,
            "%s", parse_error->message);
        diagnostic->line = parse_error->line;
        diagnostic->column = parse_error->column;

        if (anchor != NULL) {
            diagnostic->byte_start = anchor->byte_end;
            diagnostic->byte_end = anchor->byte_end;
            if (anchor->line == parse_error->line &&
                anchor->column == parse_error->column) {
                diagnostic->byte_start = anchor->byte_start;
                diagnostic->byte_end = anchor->byte_end;
            }
        } else if (start < end) {
            diagnostic->byte_start = tokens->items[start].byte_start;
            diagnostic->byte_end = tokens->items[start].byte_end;
        }
    }

    return 1;
}

static size_t utf8_column_width(const char *text) {
    size_t width = 0U;
    const unsigned char *cursor = (const unsigned char *)text;

    while (*cursor != 0U) {
        if ((*cursor & 0xC0u) != 0x80u) {
            if (width == SIZE_MAX) {
                return SIZE_MAX;
            }
            ++width;
        }
        ++cursor;
    }
    return width;
}

static int parse_segment(
    const ReaperTokenArray *tokens,
    size_t start,
    size_t end,
    ReaperParseRecoveryReport *report,
    size_t maximum_diagnostics
) {
    const size_t count = end - start;
    ReaperToken *slice_items;
    ReaperTokenArray slice;
    ReaperAst ast = {0};
    ReaperParseError parse_error = {{0}, 0U, 0U};
    int parsed;

    if (count == 0U) {
        return 1;
    }
    if (count >= SIZE_MAX / sizeof *slice_items) {
        return 0;
    }

    slice_items = (ReaperToken *)calloc(count + 1U, sizeof *slice_items);
    if (slice_items == NULL) {
        return 0;
    }
    memcpy(slice_items, &tokens->items[start], count * sizeof *slice_items);

    if (end < tokens->length &&
        tokens->items[end].kind == REAPER_TOK_EOF) {
        slice_items[count] = tokens->items[end];
    } else {
        const ReaperToken *last = &tokens->items[end - 1U];
        const size_t width = utf8_column_width(last->text);
        size_t eof_column = last->column;

        if (width == SIZE_MAX || eof_column > SIZE_MAX - width) {
            free(slice_items);
            return 0;
        }
        eof_column += width;
        slice_items[count] = (ReaperToken) {
            .kind = REAPER_TOK_EOF,
            .text = "",
            .line = last->line,
            .column = eof_column,
            .byte_start = last->byte_end,
            .byte_end = last->byte_end
        };
    }

    slice = (ReaperTokenArray) {
        .items = slice_items,
        .length = count + 1U,
        .capacity = count + 1U
    };
    parsed = reaper_parse_program(&slice, &ast, &parse_error);
    free(slice_items);

    if (parsed) {
        if (!append_root(report, &ast)) {
            reaper_ast_free(&ast);
            return 0;
        }
        return 1;
    }

    reaper_ast_free(&ast);
    if (report->tokens_skipped > SIZE_MAX - count) {
        return 0;
    }
    report->tokens_skipped += count;
    return append_diagnostic(
        report,
        &parse_error,
        tokens,
        start,
        end,
        maximum_diagnostics
    );
}

static int is_delimiter_token(const ReaperToken *token) {
    return token->kind == REAPER_TOK_OPERATOR ||
           token->kind == REAPER_TOK_PUNCTUATION;
}

static void update_delimiter_depth(
    const ReaperToken *token,
    size_t limit,
    size_t *parentheses,
    size_t *brackets,
    size_t *braces
) {
    if (!is_delimiter_token(token)) {
        return;
    }

    if (strcmp(token->text, "(") == 0) {
        if (*parentheses < limit) ++*parentheses;
    } else if (strcmp(token->text, ")") == 0) {
        if (*parentheses > 0U) --*parentheses;
    } else if (strcmp(token->text, "[") == 0) {
        if (*brackets < limit) ++*brackets;
    } else if (strcmp(token->text, "]") == 0) {
        if (*brackets > 0U) --*brackets;
    } else if (strcmp(token->text, "{") == 0) {
        if (*braces < limit) ++*braces;
    } else if (strcmp(token->text, "}") == 0) {
        if (*braces > 0U) --*braces;
    }
}

int reaper_parse_program_recovering(
    const ReaperTokenArray *tokens,
    size_t maximum_diagnostics,
    ReaperParseRecoveryReport *out,
    ReaperParseRecoveryError *error
) {
    size_t start = 0U;
    size_t parentheses = 0U;
    size_t brackets = 0U;
    size_t braces = 0U;

    if (out == NULL) {
        set_recovery_error(error, "a recovery report output is required");
        return 0;
    }
    memset(out, 0, sizeof *out);
    if (error != NULL) {
        memset(error, 0, sizeof *error);
    }

    if (tokens == NULL || tokens->items == NULL || tokens->length == 0U ||
        tokens->items[tokens->length - 1U].kind != REAPER_TOK_EOF) {
        set_recovery_error(error,
            "a complete token stream ending in EOF is required");
        return 0;
    }

    for (size_t index = 0U; index < tokens->length; ++index) {
        if (tokens->items[index].text == NULL) {
            set_recovery_error(error, "token text must not be null");
            return 0;
        }
        if (tokens->items[index].kind == REAPER_TOK_EOF &&
            index + 1U != tokens->length) {
            set_recovery_error(error, "EOF may only appear as the final token");
            return 0;
        }
    }

    if (maximum_diagnostics == 0U) {
        maximum_diagnostics = REAPER_PARSE_RECOVERY_DEFAULT_DIAGNOSTICS;
    }
    if (maximum_diagnostics > REAPER_PARSE_RECOVERY_MAX_DIAGNOSTICS) {
        maximum_diagnostics = REAPER_PARSE_RECOVERY_MAX_DIAGNOSTICS;
    }

    for (size_t index = 0U; index < tokens->length; ++index) {
        const ReaperToken *token = &tokens->items[index];
        const int at_top_level = parentheses == 0U &&
            brackets == 0U && braces == 0U;

        if (token->kind == REAPER_TOK_EOF) {
            if (!parse_segment(tokens, start, index, out,
                    maximum_diagnostics)) {
                set_recovery_error(error, "unable to store a recovered parse unit");
                reaper_parse_recovery_report_free(out);
                return 0;
            }
            break;
        }

        if (at_top_level &&
            (token->kind == REAPER_TOK_NEWLINE ||
             (is_delimiter_token(token) && strcmp(token->text, ";") == 0))) {
            if (!parse_segment(tokens, start, index, out,
                    maximum_diagnostics)) {
                set_recovery_error(error, "unable to store a recovered parse unit");
                reaper_parse_recovery_report_free(out);
                return 0;
            }
            if (index == SIZE_MAX) {
                set_recovery_error(error, "token index overflow");
                reaper_parse_recovery_report_free(out);
                return 0;
            }
            start = index + 1U;
            continue;
        }

        update_delimiter_depth(token, tokens->length,
            &parentheses, &brackets, &braces);
    }

    out->segments_seen = out->root_count + out->diagnostic_count +
        out->diagnostics_dropped;
    return 1;
}
