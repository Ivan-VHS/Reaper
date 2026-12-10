#include "reaper/studio_shell.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_editor_commands_are_scoped(void) {
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_SAVE, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_SOURCE_EDIT, 0) == REAPER_STUDIO_DECISION_DISPATCH);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_RUN, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_SOURCE_EDIT, 0) == REAPER_STUDIO_DENY_CONFIRMATION);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_RUN, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_SOURCE_EDIT, 1) == REAPER_STUDIO_DECISION_DISPATCH);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_SAVE, REAPER_STUDIO_SCOPE_INVALID,
        REAPER_STUDIO_CAP_SOURCE_EDIT, 0) == REAPER_STUDIO_DENY_SCOPE);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_SAVE, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_COMPILER_INSPECT, 0) == REAPER_STUDIO_DENY_CAPABILITY);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
        REAPER_STUDIO_ACTION_COMPILE, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_SOURCE_EDIT, 1) == REAPER_STUDIO_DENY_UNKNOWN_ACTION);
}

static void test_mutating_commands_require_confirmation(void) {
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_PROJECTS,
        REAPER_STUDIO_ACTION_CREATE_LOCAL, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 0) == REAPER_STUDIO_DENY_CONFIRMATION);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_PROJECTS,
        REAPER_STUDIO_ACTION_CREATE_LOCAL, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 1) == REAPER_STUDIO_DECISION_DISPATCH);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_DEBUGGER,
        REAPER_STUDIO_ACTION_START, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_DEBUG_SESSION, 0) == REAPER_STUDIO_DENY_CONFIRMATION);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_DEBUGGER,
        REAPER_STUDIO_ACTION_START, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_DEBUG_SESSION, 1) == REAPER_STUDIO_DECISION_DISPATCH);
}

static void test_invalid_values_fail_closed(void) {
    assert(reaper_studio_command_decide((ReaperStudioPage)-1,
        REAPER_STUDIO_ACTION_LIST, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 0) == REAPER_STUDIO_DENY_UNKNOWN_PAGE);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_PROJECTS,
        (ReaperStudioAction)999, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 0) == REAPER_STUDIO_DENY_UNKNOWN_ACTION);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_PROJECTS,
        REAPER_STUDIO_ACTION_LIST, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 2) == REAPER_STUDIO_DENY_INVALID_ARGUMENT);
    assert(reaper_studio_command_decide(REAPER_STUDIO_PAGE_COUNT,
        REAPER_STUDIO_ACTION_LIST, REAPER_STUDIO_SCOPE_SESSION,
        REAPER_STUDIO_CAP_PROJECT_READ, 0) == REAPER_STUDIO_DENY_UNKNOWN_PAGE);
}

static void test_command_catalog_and_search(void) {
    size_t count = 0u;
    size_t matches[8] = {0u};
    const ReaperStudioCommand *commands = reaper_studio_command_catalog(&count);
    size_t found = reaper_studio_command_search("debug step", matches, 8u);
    assert(commands != NULL);
    assert(count >= 30u);
    assert(found > 0u);
    assert(matches[0] < count);
    assert(commands[matches[0]].action == REAPER_STUDIO_ACTION_STEP);
    assert(reaper_studio_command_search("", matches, 8u) == 0u);
    assert(reaper_studio_command_search("save", NULL, 8u) == 0u);
}

static void test_worker_revision_gate(void) {
    assert(reaper_studio_worker_result_is_current(42u, 42u, 1) == 1);
    assert(reaper_studio_worker_result_is_current(42u, 41u, 1) == 0);
    assert(reaper_studio_worker_result_is_current(42u, 42u, 0) == 0);
    assert(reaper_studio_worker_result_is_current(42u, 42u, 2) == 0);
}

static void test_adaptive_layout_boundaries(void) {
    ReaperStudioLayout layout;
    assert(reaper_studio_layout_for_viewport(1600u, 900u, &layout) == 1);
    assert(layout.mode == REAPER_STUDIO_LAYOUT_WIDE);
    assert(layout.show_project_tree == 1 && layout.show_inspector == 1);
    assert(layout.project_width == 232u && layout.inspector_width == 224u);
    assert(reaper_studio_layout_for_viewport(1100u, 800u, &layout) == 1);
    assert(layout.mode == REAPER_STUDIO_LAYOUT_MEDIUM);
    assert(layout.show_project_tree == 1 && layout.show_inspector == 0);
    assert(reaper_studio_layout_for_viewport(800u, 600u, &layout) == 1);
    assert(layout.mode == REAPER_STUDIO_LAYOUT_NARROW);
    assert(layout.show_project_tree == 0 && layout.show_inspector == 0);
    assert(reaper_studio_layout_for_viewport(100u, 600u, &layout) == 0);
    assert(reaper_studio_layout_for_viewport(800u, 100u, &layout) == 0);
    assert(reaper_studio_layout_for_viewport(20000u, 1000u, &layout) == 0);
}



static void test_native_formatter_preserves_string_tokens(void) {
    const char source[] =
        "export craft main() {\n"
        "when true {\n"
        "emit \"brace } {\";\n"
        "}\n"
        "}";
    const char expected[] =
        "export craft main() {\n"
        "    when true {\n"
        "        emit \"brace } {\";\n"
        "    }\n"
        "}\n";
    char output[256];
    size_t required = 0u;
    size_t written = 0u;
    ReaperStudioFormatError error;
    assert(reaper_studio_format_source(source, sizeof source - 1u, 4u,
        NULL, 0u, &required, &error) == 1);
    assert(required == sizeof expected - 1u);
    assert(reaper_studio_format_source(source, sizeof source - 1u, 4u,
        output, sizeof output, &written, &error) == 1);
    assert(written == required);
    assert(strcmp(output, expected) == 0);
}

static void test_native_formatter_rejects_bad_input_without_writing(void) {
    const char invalid_source[] = "emit \"unterminated";
    char output[8] = "keep";
    size_t written = 0u;
    ReaperStudioFormatError error;
    assert(reaper_studio_format_source(invalid_source,
        sizeof invalid_source - 1u, 4u, output, sizeof output,
        &written, &error) == 0);
    assert(strcmp(output, "keep") == 0);
    assert(error.line > 0u);
    assert(error.message[0] != '\0');
}

static void test_native_formatter_capacity_and_bounds(void) {
    const char source[] = "make value := 1";
    char too_small[2] = {'X', 'Y'};
    size_t written = 0u;
    ReaperStudioFormatError error;
    assert(reaper_studio_format_source(source, sizeof source - 1u, 4u,
        too_small, sizeof too_small, &written, &error) == 0);
    assert(too_small[0] == 'X' && too_small[1] == 'Y');
    assert(error.required_bytes > sizeof too_small);
    assert(reaper_studio_format_source(source, sizeof source - 1u, 0u,
        too_small, sizeof too_small, &written, &error) == 0);
    assert(reaper_studio_format_source(source, sizeof source - 1u, 9u,
        too_small, sizeof too_small, &written, &error) == 0);
}


int main(void) {
    test_editor_commands_are_scoped();
    test_mutating_commands_require_confirmation();
    test_invalid_values_fail_closed();
    test_command_catalog_and_search();
    test_worker_revision_gate();
    test_adaptive_layout_boundaries();
    test_native_formatter_preserves_string_tokens();
    test_native_formatter_rejects_bad_input_without_writing();
    test_native_formatter_capacity_and_bounds();
    puts("native-studio-shell-contract=OK");
    return 0;
}
