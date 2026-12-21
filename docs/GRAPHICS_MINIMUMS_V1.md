# Reaper Graphics Minimums v1

**Source:** `frameworks/graphics_minimums.rpr`  
**Schema:** `reaper.graphics-minimums.v1`  
**Scene packet:** `reaper.graphics-scene-packet.v1`  
**Conformance:** `tests/graphics_minimums_conformance.rpr` and `tests/test_graphics_minimums.py`  
**Example:** `examples/graphics_minimums_smoke.rpr`

## Purpose

Graphics Minimums is a small portable component vocabulary for Reaper applications. It turns common interface building blocks into validated scene nodes that can be imported, composed, inspected, translated and embedded by different native hosts. It is deliberately not a competing window toolkit or renderer.

The supplied OS component inventory is treated as a composition vocabulary rather than a one-function-per-product catalogue. Windows, taskbars, file views, navigation, dialogs, notifications and settings screens can be assembled from the atoms below. Product-specific services and policies stay in their owning applications.

## Import and call

```rpr
import "../frameworks/graphics_minimums.rpr" as graphics

make title := graphics["gm_text"]("window.title", "Project title", 16, 12, 320, 32, "Projects", "text")
make save := graphics["gm_button"]("window.save", "Save project", 16, 56, 128, 44, true, "brand")
make panel := graphics["gm_panel"]("window.panel", "Project panel", 0, 0, 480, 320, [title[1], save[1]])
make scene := graphics["gm_scene"]("window.scene", "Project window", 1280, 800, "theme:product.default", [panel[1]])
make packet := graphics["gm_scene_packet"](scene)
```

Each constructor returns `["OK", node]` or `["ERR", stable_message]`. A node has twelve ordered fields:

`[schema, version, id, kind, semantic_role, frame, style, payload, children, accessibility, constraints, host_requirement]`

Frames use logical pixels. Style values refer to semantic theme tokens, not arbitrary hexadecimal values. Payload contains data, never executable callbacks. Children are validated nodes, and duplicate sibling identifiers are rejected.

## The 22 minimums

| Family | Atoms |
|---|---|
| Geometry | `gm_rect`, `gm_round_rect`, `gm_circle`, `gm_line`, `gm_divider` |
| Content | `gm_text`, `gm_icon`, `gm_image` |
| Controls | `gm_button`, `gm_field`, `gm_toggle`, `gm_progress`, `gm_badge`, `gm_menu_item`, `gm_tab` |
| Layout and surface | `gm_row`, `gm_column`, `gm_grid`, `gm_card`, `gm_panel` |
| Composition | `gm_scene`, `gm_scene_packet` |

### Coverage of larger interface systems

- Desktop shell, taskbar, dock, menu bar, notification center and quick settings: row/column/grid + icon + button + badge + text + panel/card.
- Windows, tabs, toolbars, dialogs, context menus and navigation panes: panel/card + tab + menu item + button + field + divider.
- File managers, trees, lists, metadata views and previews: row/column/grid + text + icon + image + badge + progress.
- Settings and system controls: field + toggle + button + progress + semantic status badge.
- Dashboards, widgets and status surfaces: card/panel + grid + text + icon + progress.

These are semantic building blocks. File operations, networking, authentication, process management and system controls are not executed by the visual component layer.

## Semantic theme contract

Accepted theme roles are `page`, `surface`, `elevated`, `text`, `secondary`, `muted`, `brand`, `onBrand`, `border`, `focus`, `selection`, `success`, `warning`, `error`, `info`, `glass`, plus `none` and `transparent` for unused paint channels. A host maps roles to the canonical palette of its product. Graphics Minimums does not replace project brand palettes.

## Composition and embedding

`gm_row`, `gm_column` and `gm_grid` describe layout intent and child order; the host measures and places them. `gm_card` and `gm_panel` group nodes with material intent. `gm_scene` establishes viewport size and a theme profile. `gm_scene_packet` wraps a validated scene in a stable transport envelope for a renderer adapter.

The packet deliberately reports `not_rendered` and `native_host_adapter_required`. This is an explicit boundary, not a failure: the same node tree can be consumed by Win32, Qt, Tk, Cairo, Direct2D, Vulkan or another adapter without changing application-domain code.

## Host responsibilities

A native host adapter is responsible for theme-token resolution and font/icon/asset lookup, text measurement, layout, DPI scaling, clipping, scroll behavior, pixel rendering, material/shadows, native pointer/keyboard/touch input, accessibility-tree publication and capability-checked command dispatch.

A scene descriptor does not prove that a widget was drawn, a resource was loaded, focus was delivered or an action ran. The module does not read ambient files, make network requests, access devices, start timers or dispatch commands.

## Safety and accessibility

- Stable non-empty IDs and accessible names are mandatory.
- Semantic color roles are used instead of raw color literals.
- Controls expose explicit enabled/selected/checked state.
- Progress is determinate and derived only from supplied counters.
- Images use host asset keys and require alternative text; icons use local registry keys.
- Menu items carry command keys, not executable callbacks.
- Construction has no action side effects; native dispatch is a separate capability-checked operation.
- Child count is bounded and duplicate sibling IDs are rejected.
- Logical-pixel geometry is independent of output scale and device pixels.
- Glass/material effects require an opaque, legible host fallback.

## Verification

Run the focused reference-runtime test:

```sh
python -m unittest discover -s tests -p test_graphics_minimums.py -v
```

Run the example:

```sh
python -m reaper examples/graphics_minimums_smoke.rpr
```

The conformance fixture covers geometry, text/icon/image nodes, controls, semantic-token rejection, child composition, duplicate identity rejection, layout contracts, scene packets and the explicit not-rendered host boundary. It does not claim native pixel-renderer conformance; that belongs to each platform adapter.
