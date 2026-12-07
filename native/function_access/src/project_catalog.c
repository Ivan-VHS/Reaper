#include "ivh/function_access.h"

const fa_item fa_project_items[] = {
    {"reaper-compiler", "Reaper native compiler/runtime", "Language core", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "src/ and include/reaper/", "Native C17 compiler/runtime leaf modules are not the same as the desktop IDE."},
    {"studio-ide", "Reaper Studio IDE", "Desktop", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "reaper/desktop.py", "Current desktop IDE host is Python/Tk and has not yet been ported to C."},
    {"lsp-services", "Language services", "Editor", FA_STATUS_PARTIAL, FA_ROUTE_C_API, "language_service and native compiler modules", "Completion/navigation maturity is limited by the current service contract."},
    {"debugger", "Runtime debugger", "Execution", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "Studio execution menu", "DAP lacks evaluate and step-out; do not advertise a complete debugger protocol."},
    {"embedded-c", "Embedded C workflow", "Embedded", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "embedded compiler and project modules", "MCU profile output is advisory until exact target startup and pin maps are verified."},
    {"noo-tah", "NOO TAH integration", "Runtime", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Studio NOO TAH menu", "Node/npm route has not been ported to C; no new runtime is introduced here."},
    {"application-suite", "17 first-party applications", "Tools", FA_STATUS_HOST_ONLY, FA_ROUTE_CLI, "python -m reaper apps list/run", "The current domain handlers use the reference host runtime."},
    {"codex-66", "CODEX-66 feature navigator", "Governance", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "reaper/codex66_ui.py", "Current data and UI live in the Python Studio host."},
    {"plugin-manager", "Plugin management", "Extensions", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "Studio plugin manager", "No general native shared-library or marketplace loading is claimed."},
    {"git-workflows", "Integrated Git workflows", "Source control", FA_STATUS_PLANNED, FA_ROUTE_NONE, "No native route", "Gutter, staging, diff review, merge and worktree UI are deferred."},
    {"os-sandbox", "OS process sandbox", "Security", FA_STATUS_UNSUPPORTED, FA_ROUTE_NONE, "No native route", "Interpreter quotas are not an OS sandbox."},
    {"native-command-search", "Native C command search", "Command palette", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access/src/project_actions.c", "Ranks the native C action catalogue; it discovers commands but does not invoke IDE menu handlers."},
    {"native-expression-check", "Check an integer expression in C", "Language", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access/src/project_actions.c", "Checks integer literals, unary signs, arithmetic operators and parentheses only; not the full Reaper grammar or type checker."}
};

const size_t fa_project_item_count = sizeof(fa_project_items) / sizeof(fa_project_items[0]);
