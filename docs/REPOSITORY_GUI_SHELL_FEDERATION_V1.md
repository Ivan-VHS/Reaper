# Repository GUI Shell Federation v1

## Purpose

Provide one reusable Reaper semantic contract for the visual shells of the the current 11 UI-bearing Ivan-VHS repositories without moving domain code or pretending that a declarative view model is a native renderer.

Reaper owns shared UI semantics, product profiles, navigation/accessibility vocabulary, keyboard behavior and capability-admission decisions. Each repository owns its product-specific workspace and data. The native host owns pixels, input dispatch, desktop services, file dialogs and accessibility-tree export.

## Product shells

The profile registry is synchronized to the current GitHub account inventory (11 repositories with an actual UI surface). Noi is infrastructure-only at the inspected revision and has no application or presentation layer, so it is intentionally excluded until a real UI exists.



| Repository | Shell | Primary surface | Boundary |
|---|---|---|---|
| Reaper | Reaper Studio | Source editor and project workspace | Language semantics remain in Reaper; host renders and dispatches |
| Pytyliki | Pytyliki Station | Processor, memory and bounded measurement workspace | Read-only discovery and bounded native capabilities |
| OPlague | OPlague Workbench | Device/package inventory | Static read-only inspection; no install, load, extract or execute |
| VentuSample | VentuSample Studio | Samples, generator recipe and timeline | Offline rendering only; UI never enters audio callbacks |
| DAK (product: Duck) | Duck Desktop | Desktop, launcher, sessions and workspaces | Host desktop, kernel services and compositor have separate maturity |
| Kaskad | Kaskad Research Workspace | Foundations, theory and research corpus | Mathematics-first; computation does not become proof |
| Ynifed | Ynifed Decision Archive | Decisions, alternatives and snapshots | Archive/YNI remain domain-owned; peer repositories stay independent |
| Kungen | Kungen Editorial Dojo | Karate handbook, curriculum and learning materials | Source, terminology, safety and editorial review |
| SAM | SAM Control Plane | Repository fleet, PRs and merge queue | UI may inspect/plan; host policy gates any auto-merge request |

## Shared semantic components

The contract registers window chrome, buttons, text/search inputs, checkbox/radio/switch/slider/select controls, tabs, trees, tables, cards, dialogs, toasts, progress indicators, menus, tooltips, split panes, scroll areas, status bars, notification centers, command palettes and host file pickers.

Interactive controls require an accessible name and a 44x44 logical-pixel minimum target. This is a semantic requirement; the host must still render visible focus, keyboard navigation, labels and screen-reader relationships.

## Common shell regions and keys

The semantic shell provides global navigation, workspace navigation, command header, contextual toolbar, primary work surface, inspector, graph, transient notifications, output drawer, status and accessibility layers.

- Ctrl+K — command palette
- Ctrl+B — workspace navigation
- Ctrl+Shift+F — workspace search
- Ctrl+Shift+G — source-linked graph
- Ctrl+J — output and diagnostics
- Ctrl+I — inspector
- Esc — dismiss transient surface and restore focus

A product profile enables only its own screens. Kaskad does not acquire OS administration pages; OPlague does not acquire a driver installer; SAM does not gain a UI bypass around its merge gate.

## Effects and security

Reaper produces admission decisions only. A native host may dispatch only an explicitly allow-listed action with a matching capability, user-session scope and available adapter. Destructive actions require confirmation. Driver installation, firmware/register writes, kernel calls, arbitrary DLL loading, package execution, external uploads and network writes are denied by the shared contract.

## Native layout leaf

The reaper_ui_shell_layout function supplements the existing C17 geometry API. It computes wide, medium and narrow pane rectangles, collapsing optional sidebars/inspectors/drawers before clipping the primary surface. It performs no drawing, OS calls, allocations or host actions.

## Maturity

The Reaper source and C17 layout code are executable contracts/geometry. They do not establish that every native toolkit renderer, operating-system service or kernel compositor is complete. Each product host must supply and test its own rendering, event dispatch, accessibility and system-service adapters.
