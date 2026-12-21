#include "ivh/function_access.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef struct expression_parser {
    const char *cursor;
    size_t nodes;
    size_t depth;
} expression_parser;

typedef struct command_match {
    size_t index;
    unsigned score;
} command_match;

typedef struct command_entry {
    const char *id;
    const char *label;
    const char *keywords;
} command_entry;

static const command_entry native_commands[] = {
    {"source.open", "Open source file", "open file source project"},
    {"source.save", "Save source file", "save write source"},
    {"compiler.check", "Check syntax and types", "check syntax type diagnostics"},
    {"compiler.ast", "Inspect AST", "ast tree inspect"},
    {"compiler.run", "Run native Reaper program", "run execute program"},
    {"compiler.debug", "Start runtime debugger", "debug breakpoint step"},
    {"toolchain.elf", "Inspect ELF toolchain", "elf object linker loader"},
    {"toolchain.dabi64", "Inspect DABI64 contracts", "dabi64 abi process desktop"},
    {"embedded.profile", "Inspect embedded C profiles", "embedded mcu firmware"},
    {"palette.help", "Show native command access", "command palette help search"}
};

static int ascii_contains(const char *haystack, const char *needle)
{
    size_t needle_length;
    const char *start;

    if (haystack == NULL || needle == NULL) return 0;
    needle_length = strlen(needle);
    if (needle_length == 0u) return 1;
    for (start = haystack; *start != '\0'; ++start) {
        size_t index = 0u;
        while (index < needle_length && start[index] != '\0' &&
               tolower((unsigned char)start[index]) ==
                   tolower((unsigned char)needle[index])) {
            ++index;
        }
        if (index == needle_length) return 1;
    }
    return 0;
}

static int ascii_prefix(const char *text, const char *prefix)
{
    size_t index = 0u;
    if (text == NULL || prefix == NULL) return 0;
    while (prefix[index] != '\\0') {
        if (text[index] == '\\0' ||
            tolower((unsigned char)text[index]) !=
                tolower((unsigned char)prefix[index])) return 0;
        ++index;
    }
    return 1;
}

static unsigned command_score(const command_entry *command, const char *query)
{
    if (ascii_contains(command->id, query)) {
        if (ascii_prefix(command->id, query)) return 4u;
        return 3u;
    }
    if (ascii_contains(command->label, query)) return 2u;
    if (ascii_contains(command->keywords, query)) return 1u;
    return 0u;
}

static void skip_space(expression_parser *parser)
{
    while (*parser->cursor != '\0' &&
           isspace((unsigned char)*parser->cursor)) ++parser->cursor;
}

static int parse_additive(expression_parser *parser);

static int parse_primary(expression_parser *parser)
{
    size_t digits = 0u;
    skip_space(parser);
    if (++parser->depth > 256u) return 0;

    if (*parser->cursor == '(') {
        ++parser->cursor;
        if (!parse_additive(parser)) return 0;
        skip_space(parser);
        if (*parser->cursor != ')') return 0;
        ++parser->cursor;
        --parser->depth;
        return 1;
    }

    while (*parser->cursor >= '0' && *parser->cursor <= '9') {
        ++parser->cursor;
        ++digits;
    }
    if (digits == 0u) {
        --parser->depth;
        return 0;
    }
    ++parser->nodes;
    --parser->depth;
    return 1;
}

static int parse_unary(expression_parser *parser)
{
    size_t sign_count = 0u;

    skip_space(parser);
    while (*parser->cursor == '+' || *parser->cursor == '-') {
        ++parser->cursor;
        ++sign_count;
        if (sign_count > 256u) return 0;
        skip_space(parser);
    }
    if (!parse_primary(parser)) return 0;
    parser->nodes += sign_count;
    return 1;
}

static int parse_multiplicative(expression_parser *parser)
{
    if (!parse_unary(parser)) return 0;
    for (;;) {
        skip_space(parser);
        if (*parser->cursor != '*' && *parser->cursor != '/') return 1;
        ++parser->cursor;
        if (!parse_unary(parser)) return 0;
        ++parser->nodes;
    }
}

static int parse_additive(expression_parser *parser)
{
    if (!parse_multiplicative(parser)) return 0;
    for (;;) {
        skip_space(parser);
        if (*parser->cursor != '+' && *parser->cursor != '-') return 1;
        ++parser->cursor;
        if (!parse_multiplicative(parser)) return 0;
        ++parser->nodes;
    }
}

static fa_action_result check_expression(const char *request,
                                         char *output,
                                         size_t output_capacity)
{
    expression_parser parser;

    if (request == NULL || request[0] == '\0' ||
        output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strlen(request) > 4096u) {
        (void)snprintf(output, output_capacity,
                       "Expression exceeds the 4096-byte native C limit.");
        return FA_ACTION_INVALID_ARGUMENT;
    }

    parser.cursor = request;
    parser.nodes = 0u;
    parser.depth = 0u;
    if (!parse_additive(&parser)) {
        (void)snprintf(output, output_capacity,
            "Native C expression check: REJECTED near '%.24s'. "
            "Supported grammar: integer literals, unary +/- and + - * / with parentheses.",
            parser.cursor);
        return FA_ACTION_FAILED;
    }
    skip_space(&parser);
    if (*parser.cursor != '\0') {
        (void)snprintf(output, output_capacity,
            "Native C expression check: REJECTED at trailing input '%.24s'.",
            parser.cursor);
        return FA_ACTION_FAILED;
    }

    (void)snprintf(output, output_capacity,
        "Native C expression check: PASS\n"
        "AST nodes: %zu\n"
        "Scope: bounded integer-arithmetic syntax subset; this is not the full Reaper grammar, type checker or runtime.",
        parser.nodes);
    return FA_ACTION_OK;
}

static fa_action_result search_commands(const char *request,
                                        char *output,
                                        size_t output_capacity)
{
    command_match matches[sizeof(native_commands) / sizeof(native_commands[0])];
    size_t match_count = 0u;
    size_t index;
    size_t write_index;
    size_t used;

    if (request[0] == '\0') {
        (void)snprintf(output, output_capacity, "Enter a command name or keyword.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    for (index = 0u; index < sizeof(native_commands) / sizeof(native_commands[0]); ++index) {
        const unsigned score = command_score(&native_commands[index], request);
        if (score == 0u) continue;
        matches[match_count].index = index;
        matches[match_count].score = score;
        ++match_count;
    }
    if (match_count == 0u) {
        (void)snprintf(output, output_capacity, "No native command matches '%s'.", request);
        return FA_ACTION_NOT_FOUND;
    }

    for (index = 1u; index < match_count; ++index) {
        const command_match selected = matches[index];
        write_index = index;
        while (write_index > 0u &&
               matches[write_index - 1u].score < selected.score) {
            matches[write_index] = matches[write_index - 1u];
            --write_index;
        }
        matches[write_index] = selected;
    }

    (void)snprintf(output, output_capacity, "Native C command matches for '%s':\n", request);
    for (index = 0u; index < match_count; ++index) {
        used = strlen(output);
        if (used >= output_capacity) return FA_ACTION_BUFFER_TOO_SMALL;
        (void)snprintf(output + used, output_capacity - used, "%s  %s\n",
            native_commands[matches[index].index].id,
            native_commands[matches[index].index].label);
    }
    return FA_ACTION_OK;
}

int fa_project_action_available(const char *id)
{
    return id != NULL &&
        (strcmp(id, "native-command-search") == 0 ||
         strcmp(id, "native-expression-check") == 0);
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "native-expression-check") == 0) {
        return check_expression(request, output, output_capacity);
    }
    if (strcmp(id, "native-command-search") == 0) {
        return search_commands(request, output, output_capacity);
    }
    return FA_ACTION_NOT_AVAILABLE;
}
