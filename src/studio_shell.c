#include "reaper/studio_shell.h"

#include "reaper/command_palette.h"
#include "reaper/ui_extent.h"
#include "reaper/lexer.h"

#include <limits.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const ReaperStudioCommand STUDIO_COMMANDS[] = {
    {"project.list", "List projects", "project files workspace", REAPER_STUDIO_PAGE_PROJECTS, REAPER_STUDIO_ACTION_LIST, REAPER_STUDIO_CAP_PROJECT_READ, 0},
    {"project.open", "Open local project", "open file folder project", REAPER_STUDIO_PAGE_PROJECTS, REAPER_STUDIO_ACTION_OPEN_LOCAL, REAPER_STUDIO_CAP_PROJECT_READ, 0},
    {"project.create", "Create local project", "new create project", REAPER_STUDIO_PAGE_PROJECTS, REAPER_STUDIO_ACTION_CREATE_LOCAL, REAPER_STUDIO_CAP_PROJECT_READ, 1},
    {"project.inspect", "Inspect project", "project metadata inspect", REAPER_STUDIO_PAGE_PROJECTS, REAPER_STUDIO_ACTION_INSPECT, REAPER_STUDIO_CAP_PROJECT_READ, 0},
    {"editor.edit", "Edit source", "edit code source buffer", REAPER_STUDIO_PAGE_EDITOR, REAPER_STUDIO_ACTION_EDIT, REAPER_STUDIO_CAP_SOURCE_EDIT, 0},
    {"editor.save", "Save source", "save write file", REAPER_STUDIO_PAGE_EDITOR, REAPER_STUDIO_ACTION_SAVE, REAPER_STUDIO_CAP_SOURCE_EDIT, 0},
    {"editor.format", "Format source", "format reindent formatter", REAPER_STUDIO_PAGE_EDITOR, REAPER_STUDIO_ACTION_FORMAT, REAPER_STUDIO_CAP_SOURCE_EDIT, 0},
    {"editor.check", "Check source", "syntax type diagnostics validate", REAPER_STUDIO_PAGE_EDITOR, REAPER_STUDIO_ACTION_CHECK, REAPER_STUDIO_CAP_SOURCE_EDIT, 0},
    {"editor.run", "Run source", "run execute launch vm", REAPER_STUDIO_PAGE_EDITOR, REAPER_STUDIO_ACTION_RUN, REAPER_STUDIO_CAP_SOURCE_EDIT, 1},
    {"compiler.compile", "Compile project", "compile build native artifact", REAPER_STUDIO_PAGE_COMPILER, REAPER_STUDIO_ACTION_COMPILE, REAPER_STUDIO_CAP_COMPILER_INSPECT, 1},
    {"compiler.inspect", "Inspect compiler pipeline", "compiler pipeline passes ir", REAPER_STUDIO_PAGE_COMPILER, REAPER_STUDIO_ACTION_INSPECT_PIPELINE, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"compiler.cancel", "Cancel compiler job", "cancel stop build", REAPER_STUDIO_PAGE_COMPILER, REAPER_STUDIO_ACTION_CANCEL, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"diagnostics.filter", "Filter diagnostics", "problems warnings errors filter", REAPER_STUDIO_PAGE_DIAGNOSTICS, REAPER_STUDIO_ACTION_FILTER, REAPER_STUDIO_CAP_DIAGNOSTICS_READ, 0},
    {"diagnostics.navigate", "Navigate to diagnostic", "source line location", REAPER_STUDIO_PAGE_DIAGNOSTICS, REAPER_STUDIO_ACTION_NAVIGATE_SOURCE, REAPER_STUDIO_CAP_DIAGNOSTICS_READ, 0},
    {"diagnostics.export", "Export diagnostics", "save diagnostics report", REAPER_STUDIO_PAGE_DIAGNOSTICS, REAPER_STUDIO_ACTION_EXPORT, REAPER_STUDIO_CAP_DIAGNOSTICS_READ, 0},
    {"debug.start", "Start debugger", "debug breakpoint launch", REAPER_STUDIO_PAGE_DEBUGGER, REAPER_STUDIO_ACTION_START, REAPER_STUDIO_CAP_DEBUG_SESSION, 1},
    {"debug.continue", "Continue debugger", "continue resume", REAPER_STUDIO_PAGE_DEBUGGER, REAPER_STUDIO_ACTION_CONTINUE, REAPER_STUDIO_CAP_DEBUG_SESSION, 0},
    {"debug.step", "Step debugger", "step next line", REAPER_STUDIO_PAGE_DEBUGGER, REAPER_STUDIO_ACTION_STEP, REAPER_STUDIO_CAP_DEBUG_SESSION, 0},
    {"debug.stop", "Stop debugger", "stop terminate", REAPER_STUDIO_PAGE_DEBUGGER, REAPER_STUDIO_ACTION_STOP, REAPER_STUDIO_CAP_DEBUG_SESSION, 0},
    {"debug.inspect", "Inspect debug state", "locals stack variables", REAPER_STUDIO_PAGE_DEBUGGER, REAPER_STUDIO_ACTION_INSPECT_STATE, REAPER_STUDIO_CAP_DEBUG_SESSION, 0},
    {"ir.hir", "Inspect HIR", "high level intermediate representation", REAPER_STUDIO_PAGE_IR, REAPER_STUDIO_ACTION_INSPECT_HIR, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"ir.mir", "Inspect MIR", "mid level intermediate representation", REAPER_STUDIO_PAGE_IR, REAPER_STUDIO_ACTION_INSPECT_MIR, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"ir.verify", "Verify IR", "verify invariants", REAPER_STUDIO_PAGE_IR, REAPER_STUDIO_ACTION_VERIFY, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"ir.compare", "Compare IR", "diff parity compare", REAPER_STUDIO_PAGE_IR, REAPER_STUDIO_ACTION_COMPARE, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"conformance.list", "List conformance fixtures", "conformance tests fixtures", REAPER_STUDIO_PAGE_CONFORMANCE, REAPER_STUDIO_ACTION_LIST_FIXTURES, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"conformance.run", "Run conformance fixture", "test execute fixture", REAPER_STUDIO_PAGE_CONFORMANCE, REAPER_STUDIO_ACTION_RUN_FIXTURE, REAPER_STUDIO_CAP_COMPILER_INSPECT, 1},
    {"conformance.compare", "Compare runtime engines", "treewalk vm engine parity", REAPER_STUDIO_PAGE_CONFORMANCE, REAPER_STUDIO_ACTION_COMPARE_ENGINES, REAPER_STUDIO_CAP_COMPILER_INSPECT, 0},
    {"plugins.discover", "Discover local plugins", "plugin extensions", REAPER_STUDIO_PAGE_PLUGINS, REAPER_STUDIO_ACTION_DISCOVER, REAPER_STUDIO_CAP_PLUGIN_INSPECT, 0},
    {"plugins.enable", "Enable approved plugin", "trust permissions enable", REAPER_STUDIO_PAGE_PLUGINS, REAPER_STUDIO_ACTION_ENABLE_APPROVED, REAPER_STUDIO_CAP_PLUGIN_INSPECT, 1},
    {"search.local", "Search workspace", "find search source symbols", REAPER_STUDIO_PAGE_SEARCH, REAPER_STUDIO_ACTION_SEARCH_LOCAL, REAPER_STUDIO_CAP_LOCAL_INDEX, 0},
    {"search.open", "Open search result", "navigate result", REAPER_STUDIO_PAGE_SEARCH, REAPER_STUDIO_ACTION_OPEN_RESULT, REAPER_STUDIO_CAP_LOCAL_INDEX, 0},
    {"settings.inspect", "Inspect preferences", "settings theme layout", REAPER_STUDIO_PAGE_SETTINGS, REAPER_STUDIO_ACTION_INSPECT, REAPER_STUDIO_CAP_PREFERENCES_WRITE, 0},
    {"settings.save", "Save preferences", "persist preferences", REAPER_STUDIO_PAGE_SETTINGS, REAPER_STUDIO_ACTION_SAVE_PREFERENCES, REAPER_STUDIO_CAP_PREFERENCES_WRITE, 0}
};

const ReaperStudioCommand *reaper_studio_command_catalog(size_t *count) {
    if (count != NULL) *count = sizeof STUDIO_COMMANDS / sizeof STUDIO_COMMANDS[0];
    return STUDIO_COMMANDS;
}

static int page_action_valid(ReaperStudioPage page, ReaperStudioAction action,
                             ReaperStudioCapability *required) {
    if (required == NULL) return 0;
    switch (page) {
        case REAPER_STUDIO_PAGE_PROJECTS:
            *required = REAPER_STUDIO_CAP_PROJECT_READ;
            return action == REAPER_STUDIO_ACTION_LIST ||
                   action == REAPER_STUDIO_ACTION_OPEN_LOCAL ||
                   action == REAPER_STUDIO_ACTION_CREATE_LOCAL ||
                   action == REAPER_STUDIO_ACTION_INSPECT;
        case REAPER_STUDIO_PAGE_EDITOR:
            *required = REAPER_STUDIO_CAP_SOURCE_EDIT;
            return action == REAPER_STUDIO_ACTION_EDIT ||
                   action == REAPER_STUDIO_ACTION_SAVE ||
                   action == REAPER_STUDIO_ACTION_FORMAT ||
                   action == REAPER_STUDIO_ACTION_CHECK ||
                   action == REAPER_STUDIO_ACTION_RUN;
        case REAPER_STUDIO_PAGE_COMPILER:
            *required = REAPER_STUDIO_CAP_COMPILER_INSPECT;
            return action == REAPER_STUDIO_ACTION_COMPILE ||
                   action == REAPER_STUDIO_ACTION_INSPECT_PIPELINE ||
                   action == REAPER_STUDIO_ACTION_CANCEL;
        case REAPER_STUDIO_PAGE_DIAGNOSTICS:
            *required = REAPER_STUDIO_CAP_DIAGNOSTICS_READ;
            return action == REAPER_STUDIO_ACTION_FILTER ||
                   action == REAPER_STUDIO_ACTION_NAVIGATE_SOURCE ||
                   action == REAPER_STUDIO_ACTION_EXPORT;
        case REAPER_STUDIO_PAGE_DEBUGGER:
            *required = REAPER_STUDIO_CAP_DEBUG_SESSION;
            return action == REAPER_STUDIO_ACTION_START ||
                   action == REAPER_STUDIO_ACTION_CONTINUE ||
                   action == REAPER_STUDIO_ACTION_STEP ||
                   action == REAPER_STUDIO_ACTION_STOP ||
                   action == REAPER_STUDIO_ACTION_INSPECT_STATE;
        case REAPER_STUDIO_PAGE_IR:
            *required = REAPER_STUDIO_CAP_COMPILER_INSPECT;
            return action == REAPER_STUDIO_ACTION_INSPECT_HIR ||
                   action == REAPER_STUDIO_ACTION_INSPECT_MIR ||
                   action == REAPER_STUDIO_ACTION_VERIFY ||
                   action == REAPER_STUDIO_ACTION_COMPARE;
        case REAPER_STUDIO_PAGE_CONFORMANCE:
            *required = REAPER_STUDIO_CAP_COMPILER_INSPECT;
            return action == REAPER_STUDIO_ACTION_LIST_FIXTURES ||
                   action == REAPER_STUDIO_ACTION_RUN_FIXTURE ||
                   action == REAPER_STUDIO_ACTION_COMPARE_ENGINES;
        case REAPER_STUDIO_PAGE_PLUGINS:
            *required = REAPER_STUDIO_CAP_PLUGIN_INSPECT;
            return action == REAPER_STUDIO_ACTION_DISCOVER ||
                   action == REAPER_STUDIO_ACTION_INSPECT ||
                   action == REAPER_STUDIO_ACTION_ENABLE_APPROVED;
        case REAPER_STUDIO_PAGE_SEARCH:
            *required = REAPER_STUDIO_CAP_LOCAL_INDEX;
            return action == REAPER_STUDIO_ACTION_SEARCH_LOCAL ||
                   action == REAPER_STUDIO_ACTION_OPEN_RESULT;
        case REAPER_STUDIO_PAGE_SETTINGS:
            *required = REAPER_STUDIO_CAP_PREFERENCES_WRITE;
            return action == REAPER_STUDIO_ACTION_INSPECT ||
                   action == REAPER_STUDIO_ACTION_SAVE_PREFERENCES;
        default:
            return 0;
    }
}

static int action_requires_confirmation(ReaperStudioPage page, ReaperStudioAction action) {
    return (page == REAPER_STUDIO_PAGE_PROJECTS && action == REAPER_STUDIO_ACTION_CREATE_LOCAL) ||
           (page == REAPER_STUDIO_PAGE_EDITOR && action == REAPER_STUDIO_ACTION_RUN) ||
           (page == REAPER_STUDIO_PAGE_COMPILER && action == REAPER_STUDIO_ACTION_COMPILE) ||
           (page == REAPER_STUDIO_PAGE_DEBUGGER && action == REAPER_STUDIO_ACTION_START) ||
           (page == REAPER_STUDIO_PAGE_CONFORMANCE && action == REAPER_STUDIO_ACTION_RUN_FIXTURE) ||
           (page == REAPER_STUDIO_PAGE_PLUGINS && action == REAPER_STUDIO_ACTION_ENABLE_APPROVED);
}

ReaperStudioDecision reaper_studio_command_decide(
    ReaperStudioPage page, ReaperStudioAction action, ReaperStudioScope scope,
    ReaperStudioCapability granted_capability, int confirmed) {
    ReaperStudioCapability required = REAPER_STUDIO_CAP_COUNT;
    if (confirmed != 0 && confirmed != 1) return REAPER_STUDIO_DENY_INVALID_ARGUMENT;
    if ((int)page < 0 || (int)page >= (int)REAPER_STUDIO_PAGE_COUNT)
        return REAPER_STUDIO_DENY_UNKNOWN_PAGE;
    if ((int)action < 0 || (int)action >= (int)REAPER_STUDIO_ACTION_COUNT)
        return REAPER_STUDIO_DENY_UNKNOWN_ACTION;
    if (!page_action_valid(page, action, &required)) return REAPER_STUDIO_DENY_UNKNOWN_ACTION;
    if (scope != REAPER_STUDIO_SCOPE_SESSION) return REAPER_STUDIO_DENY_SCOPE;
    if ((int)granted_capability < 0 ||
        (int)granted_capability >= (int)REAPER_STUDIO_CAP_COUNT ||
        granted_capability != required) return REAPER_STUDIO_DENY_CAPABILITY;
    if (action_requires_confirmation(page, action) && confirmed != 1)
        return REAPER_STUDIO_DENY_CONFIRMATION;
    return REAPER_STUDIO_DECISION_DISPATCH;
}

size_t reaper_studio_command_search(const char *query, size_t *command_indices,
                                    size_t capacity) {
    ReaperPaletteCommand palette_commands[sizeof STUDIO_COMMANDS / sizeof STUDIO_COMMANDS[0]];
    ReaperPaletteMatch matches[sizeof STUDIO_COMMANDS / sizeof STUDIO_COMMANDS[0]];
    const size_t command_count = sizeof STUDIO_COMMANDS / sizeof STUDIO_COMMANDS[0];
    size_t count, index;
    if (query == NULL || command_indices == NULL || capacity == 0u) return 0u;
    if (capacity > command_count) capacity = command_count;
    for (index = 0u; index < command_count; ++index) {
        palette_commands[index].id = STUDIO_COMMANDS[index].id;
        palette_commands[index].label = STUDIO_COMMANDS[index].label;
        palette_commands[index].keywords = STUDIO_COMMANDS[index].keywords;
    }
    count = reaper_palette_rank(palette_commands, command_count, query,
                                matches, capacity);
    for (index = 0u; index < count; ++index)
        command_indices[index] = matches[index].command_index;
    return count;
}

int reaper_studio_worker_result_is_current(uint64_t current_revision,
                                           uint64_t result_revision,
                                           int result_valid) {
    if (result_valid != 0 && result_valid != 1) return 0;
    return result_valid == 1 && current_revision == result_revision;
}

int reaper_studio_layout_for_viewport(unsigned int width, unsigned int height,
                                      ReaperStudioLayout *layout) {
    ReaperUiBreakpoint breakpoint;
    if (layout == NULL || width < REAPER_STUDIO_LAYOUT_MIN_WIDTH ||
        height < REAPER_STUDIO_LAYOUT_MIN_HEIGHT ||
        width > 16384u || height > 16384u ||
        !reaper_ui_breakpoint_for_width((double)width, &breakpoint)) return 0;
    if (breakpoint == REAPER_UI_BREAKPOINT_NARROW) {
        layout->mode = REAPER_STUDIO_LAYOUT_NARROW;
        layout->project_width = 0u;
        layout->inspector_width = 0u;
        layout->show_project_tree = 0;
        layout->show_inspector = 0;
    } else if (breakpoint == REAPER_UI_BREAKPOINT_MEDIUM) {
        layout->mode = REAPER_STUDIO_LAYOUT_MEDIUM;
        layout->project_width = 208u;
        layout->inspector_width = 0u;
        layout->show_project_tree = 1;
        layout->show_inspector = 0;
    } else {
        layout->mode = REAPER_STUDIO_LAYOUT_WIDE;
        layout->project_width = 232u;
        layout->inspector_width = 224u;
        layout->show_project_tree = 1;
        layout->show_inspector = 1;
    }
    layout->output_height = height / 4u;
    if (layout->output_height < 112u) layout->output_height = 112u;
    if (layout->output_height > 240u) layout->output_height = 240u;
    return 1;
}


static void format_error_set(ReaperStudioFormatError *error,
                             size_t line, size_t column,
                             size_t required_bytes, const char *message) {
    if (error == NULL) return;
    error->line = line;
    error->column = column;
    error->required_bytes = required_bytes;
    (void)snprintf(error->message, sizeof error->message, "%s",
                   message != NULL ? message : "formatting failed");
}

static int format_ascii_space(unsigned char value) {
    return value == (unsigned char)' ' || value == (unsigned char)'\t' ||
           value == (unsigned char)'\r' || value == (unsigned char)'\v' ||
           value == (unsigned char)'\f';
}

static int format_pass(const char *source, size_t source_size,
                       const ReaperTokenArray *tokens,
                       unsigned int indent_width, char *output,
                       size_t output_capacity, size_t *output_size,
                       ReaperStudioFormatError *error) {
    size_t position = 0u;
    size_t token_index = 0u;
    size_t written = 0u;
    size_t line = 1u;
    unsigned int depth = 0u;
    const int count_only = output == NULL;

    while (position < source_size) {
        size_t line_end = position;
        size_t content_start;
        size_t content_end;
        size_t line_token_end = token_index;
        size_t closing_count = 0u;
        size_t indentation;
        size_t content_length;
        size_t required;
        unsigned int line_depth;

        while (line_end < source_size && source[line_end] != '\n') ++line_end;
        content_start = position;
        content_end = line_end;
        while (content_start < content_end &&
               format_ascii_space((unsigned char)source[content_start])) ++content_start;
        while (content_end > content_start &&
               format_ascii_space((unsigned char)source[content_end - 1u])) --content_end;

        while (line_token_end < tokens->length &&
               tokens->items[line_token_end].line == line) {
            const ReaperToken *token = &tokens->items[line_token_end];
            if (token->kind != REAPER_TOK_STRING && token->text != NULL &&
                token->text[0] == '}' && token->text[1] == '\0') {
                ++closing_count;
            }
            ++line_token_end;
        }

        line_depth = depth;
        if (closing_count >= (size_t)line_depth) line_depth = 0u;
        else line_depth -= (unsigned int)closing_count;

        if (content_start < content_end) {
            if ((size_t)line_depth > SIZE_MAX / (size_t)indent_width) {
                format_error_set(error, line, 1u, 0u, "indentation size overflow");
                return 0;
            }
            indentation = (size_t)line_depth * (size_t)indent_width;
            content_length = content_end - content_start;
            if (written > SIZE_MAX - indentation ||
                written + indentation > SIZE_MAX - content_length - 1u) {
                format_error_set(error, line, 1u, 0u, "formatted source size overflow");
                return 0;
            }
            required = indentation + content_length;
            if (!count_only) {
                if (required > output_capacity - (written < output_capacity ? written : output_capacity) ||
                    output_capacity == 0u || written + required >= output_capacity) {
                    format_error_set(error, line, 1u, written + required + 2u,
                                     "output buffer is too small");
                    return 0;
                }
                memset(output + written, ' ', indentation);
                written += indentation;
                memcpy(output + written, source + content_start, content_length);
                written += content_length;
            } else {
                written += required;
            }
        }

        if (line_end < source_size) {
            if (written >= SIZE_MAX - 1u) {
                format_error_set(error, line, 1u, 0u, "formatted source size overflow");
                return 0;
            }
            if (!count_only) {
                if (written + 1u >= output_capacity) {
                    format_error_set(error, line, 1u, written + 2u,
                                     "output buffer is too small");
                    return 0;
                }
                output[written] = '\n';
            }
            ++written;
        } else {
            /* Match the reference formatter: a non-empty document ends in one newline. */
            if (written >= SIZE_MAX - 1u) {
                format_error_set(error, line, 1u, 0u, "formatted source size overflow");
                return 0;
            }
            if (!count_only) {
                if (written + 1u >= output_capacity) {
                    format_error_set(error, line, 1u, written + 2u,
                                     "output buffer is too small");
                    return 0;
                }
                output[written] = '\n';
            }
            ++written;
        }

        while (token_index < line_token_end) {
            const ReaperToken *token = &tokens->items[token_index];
            if (token->kind != REAPER_TOK_STRING && token->text != NULL) {
                if (token->text[0] == '{' && token->text[1] == '\0') {
                    if (depth >= REAPER_STUDIO_FORMAT_MAX_NESTING) {
                        format_error_set(error, line, token->column, 0u,
                                         "block nesting exceeds the native formatter limit");
                        return 0;
                    }
                    ++depth;
                } else if (token->text[0] == '}' && token->text[1] == '\0') {
                    if (depth > 0u) --depth;
                }
            }
            ++token_index;
        }

        position = line_end < source_size ? line_end + 1u : line_end;
        ++line;
    }

    if (!count_only) {
        if (written >= output_capacity) {
            format_error_set(error, line, 1u, written + 1u,
                             "output buffer is too small");
            return 0;
        }
        output[written] = '\0';
    }
    *output_size = written;
    format_error_set(error, 0u, 0u, written + 1u, "");
    return 1;
}

int reaper_studio_format_source(const char *source, size_t source_size,
                                unsigned int indent_width, char *output,
                                size_t output_capacity, size_t *output_size,
                                ReaperStudioFormatError *error) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    size_t measured_size = 0u;
    int result = 0;

    if (output_size == NULL || source == NULL ||
        (output == NULL && output_capacity != 0u) ||
        (output != NULL && output_capacity == 0u)) {
        format_error_set(error, 0u, 0u, 0u, "invalid formatter arguments");
        return 0;
    }
    *output_size = 0u;
    if (indent_width < 1u || indent_width > 8u) {
        format_error_set(error, 0u, 0u, 0u, "indent width must be between 1 and 8");
        return 0;
    }
    if (source_size > REAPER_STUDIO_FORMAT_SOURCE_MAX) {
        format_error_set(error, 0u, 0u, 0u, "source exceeds the 2 MiB native formatter limit");
        return 0;
    }
    if (memchr(source, '\0', source_size) != NULL || source[source_size] != '\0') {
        format_error_set(error, 0u, 0u, 0u, "source must be NUL-terminated UTF-8 text without embedded NUL bytes");
        return 0;
    }
    if (!reaper_lex(source, &tokens, &lex_error)) {
        format_error_set(error, lex_error.line, lex_error.column, 0u,
                         lex_error.message);
        reaper_tokens_free(&tokens);
        return 0;
    }

    if (!format_pass(source, source_size, &tokens, indent_width, NULL, 0u,
                     &measured_size, error)) {
        reaper_tokens_free(&tokens);
        return 0;
    }
    if (measured_size > REAPER_STUDIO_FORMAT_OUTPUT_MAX) {
        format_error_set(error, 0u, 0u, 0u,
                         "formatted source exceeds the 16 MiB native output limit");
        reaper_tokens_free(&tokens);
        return 0;
    }
    if (output == NULL) {
        *output_size = measured_size;
        format_error_set(error, 0u, 0u, measured_size + 1u, "");
        reaper_tokens_free(&tokens);
        return 1;
    }
    if (measured_size >= output_capacity) {
        format_error_set(error, 0u, 0u, measured_size + 1u,
                         "output buffer is too small");
        reaper_tokens_free(&tokens);
        return 0;
    }
    result = format_pass(source, source_size, &tokens, indent_width, output,
                         output_capacity, output_size, error);
    reaper_tokens_free(&tokens);
    return result;
}
