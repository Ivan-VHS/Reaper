#ifndef REAPER_STUDIO_SHELL_H
#define REAPER_STUDIO_SHELL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_STUDIO_COMMAND_ID_MAX 64u
#define REAPER_STUDIO_COMMAND_TEXT_MAX 192u
#define REAPER_STUDIO_LAYOUT_MIN_WIDTH 320u
#define REAPER_STUDIO_LAYOUT_MIN_HEIGHT 240u

typedef enum {
    REAPER_STUDIO_PAGE_PROJECTS = 0,
    REAPER_STUDIO_PAGE_EDITOR,
    REAPER_STUDIO_PAGE_COMPILER,
    REAPER_STUDIO_PAGE_DIAGNOSTICS,
    REAPER_STUDIO_PAGE_DEBUGGER,
    REAPER_STUDIO_PAGE_IR,
    REAPER_STUDIO_PAGE_CONFORMANCE,
    REAPER_STUDIO_PAGE_PLUGINS,
    REAPER_STUDIO_PAGE_SEARCH,
    REAPER_STUDIO_PAGE_SETTINGS,
    REAPER_STUDIO_PAGE_COUNT
} ReaperStudioPage;

typedef enum {
    REAPER_STUDIO_ACTION_LIST = 0,
    REAPER_STUDIO_ACTION_OPEN_LOCAL,
    REAPER_STUDIO_ACTION_CREATE_LOCAL,
    REAPER_STUDIO_ACTION_INSPECT,
    REAPER_STUDIO_ACTION_EDIT,
    REAPER_STUDIO_ACTION_SAVE,
    REAPER_STUDIO_ACTION_FORMAT,
    REAPER_STUDIO_ACTION_CHECK,
    REAPER_STUDIO_ACTION_RUN,
    REAPER_STUDIO_ACTION_COMPILE,
    REAPER_STUDIO_ACTION_INSPECT_PIPELINE,
    REAPER_STUDIO_ACTION_CANCEL,
    REAPER_STUDIO_ACTION_FILTER,
    REAPER_STUDIO_ACTION_NAVIGATE_SOURCE,
    REAPER_STUDIO_ACTION_EXPORT,
    REAPER_STUDIO_ACTION_START,
    REAPER_STUDIO_ACTION_CONTINUE,
    REAPER_STUDIO_ACTION_STEP,
    REAPER_STUDIO_ACTION_STOP,
    REAPER_STUDIO_ACTION_INSPECT_STATE,
    REAPER_STUDIO_ACTION_INSPECT_HIR,
    REAPER_STUDIO_ACTION_INSPECT_MIR,
    REAPER_STUDIO_ACTION_VERIFY,
    REAPER_STUDIO_ACTION_COMPARE,
    REAPER_STUDIO_ACTION_LIST_FIXTURES,
    REAPER_STUDIO_ACTION_RUN_FIXTURE,
    REAPER_STUDIO_ACTION_COMPARE_ENGINES,
    REAPER_STUDIO_ACTION_DISCOVER,
    REAPER_STUDIO_ACTION_ENABLE_APPROVED,
    REAPER_STUDIO_ACTION_SEARCH_LOCAL,
    REAPER_STUDIO_ACTION_OPEN_RESULT,
    REAPER_STUDIO_ACTION_SAVE_PREFERENCES,
    REAPER_STUDIO_ACTION_COUNT
} ReaperStudioAction;

typedef enum {
    REAPER_STUDIO_CAP_PROJECT_READ = 0,
    REAPER_STUDIO_CAP_SOURCE_EDIT,
    REAPER_STUDIO_CAP_COMPILER_INSPECT,
    REAPER_STUDIO_CAP_DIAGNOSTICS_READ,
    REAPER_STUDIO_CAP_DEBUG_SESSION,
    REAPER_STUDIO_CAP_PLUGIN_INSPECT,
    REAPER_STUDIO_CAP_LOCAL_INDEX,
    REAPER_STUDIO_CAP_PREFERENCES_WRITE,
    REAPER_STUDIO_CAP_COUNT
} ReaperStudioCapability;

typedef enum {
    REAPER_STUDIO_SCOPE_INVALID = 0,
    REAPER_STUDIO_SCOPE_SESSION
} ReaperStudioScope;

typedef enum {
    REAPER_STUDIO_DECISION_DISPATCH = 0,
    REAPER_STUDIO_DENY_INVALID_ARGUMENT,
    REAPER_STUDIO_DENY_UNKNOWN_PAGE,
    REAPER_STUDIO_DENY_UNKNOWN_ACTION,
    REAPER_STUDIO_DENY_SCOPE,
    REAPER_STUDIO_DENY_CAPABILITY,
    REAPER_STUDIO_DENY_CONFIRMATION
} ReaperStudioDecision;

typedef struct {
    const char *id;
    const char *label;
    const char *keywords;
    ReaperStudioPage page;
    ReaperStudioAction action;
    ReaperStudioCapability capability;
    int requires_confirmation;
} ReaperStudioCommand;

typedef enum {
    REAPER_STUDIO_LAYOUT_NARROW = 0,
    REAPER_STUDIO_LAYOUT_MEDIUM,
    REAPER_STUDIO_LAYOUT_WIDE
} ReaperStudioLayoutMode;

#define REAPER_STUDIO_FORMAT_SOURCE_MAX (2u * 1024u * 1024u)
#define REAPER_STUDIO_FORMAT_OUTPUT_MAX (16u * 1024u * 1024u)
#define REAPER_STUDIO_FORMAT_MAX_NESTING 128u

typedef struct {
    char message[192];
    size_t line;
    size_t column;
    size_t required_bytes;
} ReaperStudioFormatError;

typedef struct {
    ReaperStudioLayoutMode mode;
    unsigned int project_width;
    unsigned int inspector_width;
    unsigned int output_height;
    int show_project_tree;
    int show_inspector;
} ReaperStudioLayout;

/* The catalog is immutable and process-lifetime. */
const ReaperStudioCommand *reaper_studio_command_catalog(size_t *count);

/* The dispatcher validates page/action/capability/scope before any host effect. */
ReaperStudioDecision reaper_studio_command_decide(
    ReaperStudioPage page,
    ReaperStudioAction action,
    ReaperStudioScope scope,
    ReaperStudioCapability granted_capability,
    int confirmed
);

/* Search is local and deterministic; ranking never executes a command. */
size_t reaper_studio_command_search(
    const char *query,
    size_t *command_indices,
    size_t capacity
);

/* Accepts a worker result only for the current editor revision. */
int reaper_studio_worker_result_is_current(
    uint64_t current_revision,
    uint64_t result_revision,
    int result_valid
);

/*
 * Native indentation formatter. source must expose source_size bytes followed
 * by a NUL sentinel and must not contain embedded NUL bytes. A NULL output
 * with zero capacity is a sizing pass. The operation never writes partial
 * formatted output when validation or capacity checks fail.
 */
int reaper_studio_format_source(
    const char *source,
    size_t source_size,
    unsigned int indent_width,
    char *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperStudioFormatError *error
);

/* Bounded responsive pane plan shared by native UI hosts. */
int reaper_studio_layout_for_viewport(
    unsigned int width,
    unsigned int height,
    ReaperStudioLayout *layout
);

#ifdef __cplusplus
}
#endif
#endif
