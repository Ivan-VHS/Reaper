# Reaper Studio Function Access Audit v1

**Scope:** Tkinter desktop IDE, CODEX-66, the Reaper application suite and existing host workflows.

## Current functional routes

| Function group | Current entry point |
|---|---|
| Files and project | File menu: new/open/open folder/save/save as; bounded project explorer |
| Editor navigation | Edit menu: find, go to line, Ctrl+K command palette |
| Language services | Check/parse, AST inspection, local LSP diagnostics/completion/navigation |
| Execution and debugging | Run menu: run, debug, breakpoints, continue, step, stop, output |
| Node.js / NOO TAH | Dedicated menu: run/check/debug JavaScript, npm, diagnostics |
| Embedded C | Create project, inspect MCU profile, build firmware |
| Themes and accessibility | View menu: themes, editor zoom, motion preferences |
| Research | Kaskad research workbench entry |
| Application suite | CLI: `python -m reaper apps list/describe/run`; 17 registered tools |
| Capability catalogue | CODEX-66 native browser, export JSON |

## Verified access limitations

CODEX-66 currently counts **17 implemented, 8 partial, 38 planned and 3 not supported**. The catalogue is evidence/status metadata; it does not activate planned items.

The 17 application-suite tools are implemented in the reference-runtime service layer, but the current Studio does not provide a first-class application-suite browser or an in-IDE request form for every app. They remain accessible through CLI and `.rpr` front-ends.

The implementation profile explicitly marks the following as incomplete or deferred:
- completion/hover/rename/references are limited to current-document or lexical behavior;
- AST/IR explorer, test explorer/coverage, integrated Git workflow and plugin SDK/AI actions are deferred;
- multi-tab sessions, cross-file semantic intelligence, integrated Git review and plugin execution are not complete;
- DAP baseline has no evaluate/step-out support;
- interpreter quotas are not an OS sandbox.

## Required access reconciliation

1. Add a searchable **Function & Tools** navigator with separate tabs/filters for IDE commands, CODEX-66 capabilities and the 17 registered applications.
2. Map every implemented item to its real callable command/service. Application-suite actions must call the existing registered app handler with validated input/output paths; the UI must not duplicate application logic.
3. Map partial items to the existing reduced operation and show the exact missing scope.
4. Planned/deferred/not-supported features remain visible with a disabled state, reason and source documentation; they must not appear as active commands.
5. Build the command palette from the same command registry as menus and toolbars, so no action is reachable only by discovering a hidden menu.
6. Keep host effects explicit: opening a project never executes it; Git/AI/plugin changes require review and explicit approval; no sandbox claim without OS isolation.

## Acceptance

- Every implemented menu command is discoverable through menus and Ctrl+K.
- All 17 application IDs appear in a searchable catalogue with accurate maturity and validated input requirements.
- No planned/partial item is represented as fully operational.
- Keyboard-only workflows, status/error navigation and existing shortcuts remain intact.
- The catalogue and UI routes are generated or validated against the same source registry.
