#ifndef REAPER_PARSER_CONTRACT_GENERATED_H
#define REAPER_PARSER_CONTRACT_GENERATED_H

/* Generated from grammar/reaper_frontend_contract.v1.json. Do not edit. */
#include <string.h>

#define REAPER_CONTRACT_MAX_PARSE_DEPTH 256u
#define REAPER_CONTRACT_MAX_EXPRESSION_DEPTH 256u
#define REAPER_CONTRACT_RECOVERY_DEFAULT_DIAGNOSTICS 64u
#define REAPER_CONTRACT_RECOVERY_MAX_DIAGNOSTICS 256u

static inline int reaper_contract_precedence(const char *text, int expressive_v2)
{
    if (text == NULL) return 0;
    if (expressive_v2) {
    if (strcmp(text, "::") == 0) return 1;
    if (strcmp(text, "??") == 0 || strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0) return 2;
    if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
    if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
    if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
    if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 || strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0 || strcmp(text, "in") == 0) return 6;
    if (strcmp(text, "..") == 0 || strcmp(text, "..<") == 0 || strcmp(text, "..=") == 0) return 7;
    if (strcmp(text, "++") == 0) return 8;
    if (strcmp(text, "|") == 0) return 9;
    if (strcmp(text, "^") == 0) return 10;
    if (strcmp(text, "&") == 0) return 11;
    if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 12;
    if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 || strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 || strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 13;
    if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 || strcmp(text, "%") == 0 || strcmp(text, "//") == 0) return 14;
    if (strcmp(text, "**") == 0) return 15;
        return 0;
    }
    if (strcmp(text, "::") == 0) return 1;
    if (strcmp(text, "??") == 0 || strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0) return 2;
    if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
    if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
    if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
    if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 || strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0 || strcmp(text, "in") == 0) return 6;
    if (strcmp(text, "|") == 0) return 7;
    if (strcmp(text, "^") == 0) return 8;
    if (strcmp(text, "&") == 0) return 9;
    if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 10;
    if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 || strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 || strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 11;
    if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 || strcmp(text, "%") == 0 || strcmp(text, "//") == 0) return 12;
    if (strcmp(text, "**") == 0) return 13;
    return 0;
}

static inline int reaper_contract_right_associative(const char *text, int expressive_v2)
{
    if (text == NULL) return 0;
    if (expressive_v2) {
        return strcmp(text, "**") == 0 || strcmp(text, "??") == 0 || strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0;
    }
    return strcmp(text, "**") == 0 || strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0;
}

#endif
