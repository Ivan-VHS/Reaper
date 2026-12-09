#include "reaper/studio_shell.h"

#include "reaper/command_palette.h"
#include "reaper/ui_extent.h"

#include <limits.h>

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
    if (page < 0 || page >= REAPER_STUDIO_PAGE_COUNT) return REAPER_STUDIO_DENY_UNKNOWN_PAGE;
    if (action < 0 || action >= REAPER_STUDIO_ACTION_COUNT) return REAPER_STUDIO_DENY_UNKNOWN_ACTION;
    if (!page_action_valid(page, action, &required)) return REAPER_STUDIO_DENY_UNKNOWN_ACTION;
    if (scope != REAPER_STUDIO_SCOPE_SESSION) return REAPER_STUDIO_DENY_SCOPE;
    if (granted_capability < 0 || granted_capability >= REAPER_STUDIO_CAP_COUNT ||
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
