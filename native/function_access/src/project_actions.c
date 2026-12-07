#include "ivh/function_access.h"
#include "reaper/command_palette.h"
#include "reaper/ast.h"

#include <stdio.h>
#include <string.h>

static const ReaperPaletteCommand native_commands[] = {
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

int fa_project_action_available(const char *id)
{
    return id != NULL &&
        (strcmp(id, "native-command-search") == 0 ||
         strcmp(id, "native-expression-check") == 0);
}

static fa_action_result check_expression(const char *request,
                                         char *output,
                                         size_t output_capacity)
{
    ReaperTokenArray tokens = {0};
    ReaperAst ast = {0};
    ReaperLexError lex_error;
    ReaperParseError parse_error;
    int success;

    if (request == NULL || request[0] == '\0' ||
        output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strlen(request) > REAPER_MAX_SOURCE_BYTES) {
        (void)snprintf(output, output_capacity,
                       "Expression exceeds the native lexer source limit.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (!reaper_lex(request, &tokens, &lex_error)) {
        (void)snprintf(output, output_capacity,
            "Lexer rejected expression at %zu:%zu: %s",
            lex_error.line, lex_error.column, lex_error.message);
        return FA_ACTION_FAILED;
    }

    success = reaper_parse_expression(&tokens, &ast, &parse_error);
    reaper_tokens_free(&tokens);
    if (!success) {
        (void)snprintf(output, output_capacity,
            "Expression parser rejected input at %zu:%zu: %s",
            parse_error.line, parse_error.column, parse_error.message);
        return FA_ACTION_FAILED;
    }
    if (ast.root >= ast.length) {
        reaper_ast_free(&ast);
        (void)snprintf(output, output_capacity,
                       "Parser returned an invalid AST root.");
        return FA_ACTION_FAILED;
    }

    (void)snprintf(output, output_capacity,
        "Native Reaper expression parse: PASS\n"
        "AST nodes: %zu\nRoot: %s\nRoot text: %s\n"
        "Scope: one expression only; this is not a whole-program compiler/check.",
        ast.length, reaper_ast_kind_name(ast.items[ast.root].kind),
        ast.items[ast.root].text != NULL ? ast.items[ast.root].text : "");
    reaper_ast_free(&ast);
    return FA_ACTION_OK;
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    ReaperPaletteMatch matches[10];
    size_t index;
    size_t count;

    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "native-expression-check") == 0) {
        return check_expression(request, output, output_capacity);
    }
    if (strcmp(id, "native-command-search") != 0) {
        return FA_ACTION_NOT_AVAILABLE;
    }
    if (request[0] == '\0') {
        (void)snprintf(output, output_capacity,
                       "Enter a command name or keyword.");
        return FA_ACTION_INVALID_ARGUMENT;
    }

    count = reaper_palette_rank(native_commands,
        sizeof(native_commands) / sizeof(native_commands[0]),
        request, matches, sizeof(matches) / sizeof(matches[0]));
    if (count == 0u) {
        (void)snprintf(output, output_capacity,
                       "No native command matches '%s'.", request);
        return FA_ACTION_NOT_FOUND;
    }

    (void)snprintf(output, output_capacity,
                   "Native C command matches for '%s':\n", request);
    for (index = 0u; index < count; ++index) {
        const size_t used = strlen(output);
        if (used >= output_capacity) return FA_ACTION_BUFFER_TOO_SMALL;
        (void)snprintf(output + used, output_capacity - used, "%s  %s\n",
            native_commands[matches[index].command_index].id,
            native_commands[matches[index].command_index].label);
    }
    return FA_ACTION_OK;
}
