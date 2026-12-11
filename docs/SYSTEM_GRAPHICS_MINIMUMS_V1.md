# Reaper System Graphics Minimums v1

**Source:** `frameworks/system_graphics_minimums.rpr`  
**Base atoms:** `frameworks/graphics_minimums.rpr`  
**Schema:** `reaper.system-graphics-minimums.v1`  
**Conformance:** `tests/system_graphics_minimums_conformance.rpr` and `tests/test_system_graphics_minimums.py`  
**Runnable composition:** `examples/system_graphics_minimums_smoke.rpr`

## Purpose

System Graphics Minimums is the system-level vocabulary above Reaper's portable 22-atom graphics base. It supplies complete semantic window surfaces and the common pieces that appear in desktop shells, application windows, file managers, settings, dialogs, taskbars, menus, notification centers and system panels.

The key distinction is that **window**, **row**, **text line** and **button** are first-class reusable contracts rather than ad hoc combinations of low-level drawing instructions. A row is a horizontal layout primitive; a text line is a readable content primitive. Both are supplied because system inventories use “строка” for both concepts.

## Import

```rpr
import "../frameworks/system_graphics_minimums.rpr" as system

make label := system["sgm_text_line"](
    "window.caption", "Window caption",
    16, 12, 320, 32, "Projects", "primary", "semibold", true
)
make launch := system["sgm_button"](
    "window.launch", "Launch",
    16, 56, 128, 44, "project.launch", "primary", true, false, false
)
make body := system["sgm_panel"](
    "window.body", "Window content",
    0, 0, 480, 320, "surface", [label[1], launch[1]]
)
make controls := system["sgm_window_controls"](
    "window.controls", "Window controls",
    380, 4, 132, 40, true, true, true, true
)
make title := system["sgm_title_bar"](
    "window.title", "Window title bar",
    0, 0, 520, 48, "Project Manager", "project-manager", true, [controls[1]]
)
make window := system["sgm_window"](
    "window.main", "Project Manager",
    80, 60, 520, 400, 320, 240, 1280, 900,
    "normal", true, true, true, true, true, [title[1], body[1]]
)
```

Constructors return `["OK", node]` or `["ERR", message]`. Each node uses the same twelve-field Graphics Minimums record, so system widgets can be nested inside base panels, cards, grids and scenes. Node IDs must be stable and sibling IDs must be unique.

## The 24 system minimums

| System family | Constructors |
|---|---|
| Window chrome | `sgm_window`, `sgm_title_bar`, `sgm_window_controls` |
| Structure and text | `sgm_row`, `sgm_column`, `sgm_text_line` |
| Input | `sgm_button`, `sgm_input_line`, `sgm_switch` |
| System surfaces | `sgm_toolbar`, `sgm_status_bar`, `sgm_panel`, `sgm_separator` |
| Navigation | `sgm_list_row`, `sgm_menu_item`, `sgm_menu`, `sgm_tab`, `sgm_tab_strip`, `sgm_navigation_rail` |
| System feedback | `sgm_dialog`, `sgm_notification`, `sgm_progress_line` |
| Composition | `sgm_scene`, `sgm_scene_packet` |

The 24 contracts cover the recurring structures behind desktop shells, app windows, settings panels, toolbars, navigation bars, command menus, list/file rows, tabbed panes, confirmation dialogs, notifications and status/progress areas. Larger OS features are composed from these widgets plus domain-owned services.

## Window contract

A system window has an explicit rectangle, minimum and maximum size, state (`normal`, `minimized`, `maximized`, `fullscreen`), active state and capability flags for resizing, minimizing, maximizing and closing. Its first child must be a `title_bar`; the remaining children carry content, toolbars, sidebars and status areas. The native host owns window registration, z-order, focus, dragging, resizing, snap behavior and lifecycle.

The title bar is a separate node. Caption controls are separate button nodes with command keys; constructing the tree does not minimize, maximize or close a real window. The host maps those command keys to the native window manager after its own capability and lifecycle checks.

## “Строка” has two reusable forms

- `sgm_row` is a horizontal component sequence with gap, alignment, justification and explicit wrap policy.
- `sgm_text_line` is a content line with semantic tone, font role, weight and truncation policy.
- `sgm_input_line` is a controlled text/search/path/number entry line; the native host owns keyboard, IME and text selection behavior.
- `sgm_status_bar` and `sgm_menu_item` cover system status and command rows.

## Theme and accessibility

The layer uses the semantic theme roles from Graphics Minimums and adds system accessibility roles such as window, dialog, toolbar, navigation, list item, menu, tab list, search box and switch. The native host still publishes the final accessibility tree and performs keyboard focus traversal. Status severity and selection are always carried as semantic data; color alone is not the state contract.

Buttons require an accessible label, explicit command key, enabled/busy/selected state and a minimum 32 logical-pixel hit extent. Product hosts may enforce a larger touch target, such as 44 logical pixels. Text, layout, selection and progress are all explicit; no synthetic completion or action success is generated.

## Host boundary

A valid Reaper node tree is a **semantic composition plan**, not proof of an instantiated native window. The scene packet retains the base state `not_rendered` and requires a native host adapter. Platform adapters are responsible for:

- native window creation, title-bar policy, window controls, dragging, resize, snap, z-order and focus;
- theme resolution, typography, icon/font/asset loading, DPI scaling and text measurement;
- layout measurement, reflow, clipping, scroll areas, tabs, popup placement and material fallbacks;
- rendering pixels and publishing the platform accessibility tree;
- physical input, focus, IME, keyboard shortcuts and capability-checked command dispatch.

The Reaper layer does not read files, reach devices, create processes, manage network connections, or execute command keys while building the scene.

## Verification

```sh
python -m unittest discover -s tests -p test_system_graphics_minimums.py -v
python -m reaper examples/system_graphics_minimums_smoke.rpr
```

The fixture covers window bounds and title-bar ordering, controls, rows and text lines, buttons, input, switch, menu/navigation, tabs, dialogs, notifications, progress and packet-state honesty. Native pixel drawing and real OS window lifecycle remain separate adapter acceptance tests.
