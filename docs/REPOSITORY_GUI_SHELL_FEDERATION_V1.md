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
| DAK (product: Duck) | Duck Desktop | Desktop, launcher, sessions and workspaces | User-space shell, kernel services and compositor remain separate maturity boundaries |
| Kaskad | Kaskad Research Workspace | Foundations, theory and research corpus | Mathematics-first; computation does not become proof |
| SAM | SAM Control Plane | Repository fleet, PRs and merge queue | UI may inspect/plan; host policy gates any auto-merge request |
| Kungen | Kungen Editorial Dojo | Karate handbook, curriculum and learning materials | Preserve karate-only scope, sourcing and safety boundaries |
| Potreby | Potreby Arena | Fighter select, eight-cell planner and match | Native C++20/X11; preserve deterministic 60 Hz simulation |
| DIND | DIND Studio | Project, storyboard, viewer and timeline | Native host adapters render; generation state is evidence-backed |
| Builder-UPT | Builder-UPT Project Foundry | Project inventory, build, verification and packaging | Preserve safe execution and output-root boundaries |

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


## Shared visual system

The shared semantic scale defines 4-point spacing, control/card/panel/dialog radii, 44 logical-pixel minimum interactive targets, visible 2-pixel focus, compact/comfortable/wide viewport modes, four bounded elevation levels and three motion durations. Native hosts map these semantic roles to their own toolkit; web surfaces may use CSS variables, desktop hosts use their native style system, and game/creative hosts retain their own render loops.

All hosts must honor reduced-motion preferences, keep text and non-text contrast targets explicit, and collapse optional navigation/inspector/output regions before clipping the primary work surface. Visual states include default, hover, pressed, selected, disabled, busy, error and keyboard focus. Decorative depth must never imply an action is available.

## Native stack map

| Product | Rendering and UI stack | Shared contract responsibility |
|---|---|---|
| Reaper | Reaper semantic scenes plus bounded C17 layout | View semantics, keyboard, accessibility and capability admission |
| Pytyliki | Python Tk/ttk workbench and native C mechanisms | Shared controls and responsive workspace regions |
| OPlague | Rust + Slint desktop | Read-only device/package inspection and visible evidence state |
| VentuSample | Kotlin + Jetpack Compose; C++20/C11 offline engine | Generator, samples and render state; UI stays outside audio callbacks |
| Duck | Native Python/Tk user-space shell plus OS-specific Reaper contracts | Desktop sessions and user-space tools; kernel/compositor maturity remains distinct |
| Kaskad | Python/Tk research workbench | Research navigation and evidence-kind presentation; mathematical claims remain authoritative |
| SAM | HTML/CSS/JavaScript control center | Fleet/queue inspection; merge admission remains host-owned |
| Kungen | MkDocs with product CSS | Readable karate handbook and curriculum navigation |
| Potreby | Native C++20/X11 renderer | Fighter selection, planner, match and training surfaces |
| DIND | Reaper contracts with native host adapters | Timeline, storyboard, viewer and production evidence |
| Builder-UPT | Python/Tk desktop | Project detection, plan/build/verify/package flow and receipts |

Noi is intentionally not assigned a shell: its current repository contains no application or presentation surface. A real UI must exist before a profile is added.
