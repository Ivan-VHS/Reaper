# Reaper UI/UX Foundry v1

**Application contract:** `reaper.uiux.application/v1`  
**Tool catalogue:** `reaper.uiux.tool-catalog/v1`  
**Primary product language:** Reaper (`.rpr`)  
**Native layout library:** C17  
**First qualified renderer:** Tk / ttk  
**Maturity:** JSON manifest validation, Reaper-native contract helpers, HTML preview, Tk/ttk rendering and C17 flex planning are included in this increment.

## Purpose

Reaper UI/UX Foundry turns a versioned application manifest into a native desktop interface or a self-contained HTML preview. It is intended for repository applications across the Ivan-VHS ecosystem: workbenches, dashboards, editors, launchers, utilities, settings, administration tools and project consoles.

The Foundry separates product policy from host rendering:

- Reaper source owns portable component, screen and application contracts.
- The Python reference host validates manifests, renders Tk/ttk widgets and exports HTML previews.
- C17 owns bounded one-dimensional flex-layout calculations for native UI hosts.
- Existing Reaper theme and motion modules remain the source of truth for palette and motion policy.
- Hosts supply explicit action handlers. A button without a registered handler is disabled.

## Included features

| Area | v1 implementation |
|---|---|
| Application contract | Versioned manifest, stable identity and component validation |
| Components | Heading, text, button, badge, card, metric, metric grid, table, tabs, input, textarea, select, checkbox, progress, divider and empty state |
| Native interface | Tk/ttk shell, sidebar navigation, cards, forms, tables and tabs |
| Preview | Script-free responsive HTML export with escaped content and semantic labels |
| Themes | Reuses Reaper palettes including Mora, Dawn, Sunset, Night, Light and Dark where registered |
| Motion | Reduced Motion and Eco duration policy; uses existing Reaper motion preferences |
| Layout | C17 flex planner with min/preferred/max extents, grow/shrink weights and overflow reporting |
| Accessibility | Accessible labels for controls, semantic tables and progress values, bounded component trees |
| Tool catalogue | All 233 supplied tools grouped in 11 categories, with implementation maturity |

## Quick start

Install Reaper from the repository root:

~~~
python -m pip install -e .
~~~

Inspect the catalogue:

~~~
reaper-uiux catalog
reaper-uiux catalog --all
~~~

Validate the example application:

~~~
reaper-uiux validate examples/uiux/repository_workbench.v1.json
~~~

Export a standalone preview:

~~~
reaper-uiux preview examples/uiux/repository_workbench.v1.json --output /tmp/repository-workbench.html
~~~

Launch the native interface:

~~~
reaper-uiux run examples/uiux/repository_workbench.v1.json
~~~

Run the Reaper-native contract example:

~~~
python -m reaper --check examples/uiux/repository_workbench.rpr
python -m reaper examples/uiux/repository_workbench.rpr
~~~

## Manifest model

The JSON manifest is the host-facing presentation contract. The corresponding .rpr helpers validate the portable Reaper-side declaration. An approved host adapter may bind live repository data and actions; the included example deliberately labels its values as sample data.

Top-level fields:

- `schema`: fixed version identifier.
- `id`, `name`, `version`: stable application identity.
- `description`: short product context.
- `theme`: a registered Reaper palette.
- `motion`: normal, expressive, reduced or eco.
- `shell`: sidebar and topbar visibility.
- `screens`: bounded screens with nested component trees.

Interactive components require visible accessible labels. Buttons may declare a stable action key; the host must register a callback before a native button becomes active. The v1 renderer does not execute shell commands, arbitrary scripts, remote callbacks or untrusted plugin code.

## Responsive layout and C17

Include `reaper/ui_layout.h` and link `reaper_ui_layout`.

`reaper_ui_flex_plan()` accepts at most 128 items and a finite available extent. Every item declares minimum, preferred and maximum size, plus grow and shrink weights. The solver distributes free space deterministically, respects declared bounds and reports when minimum geometry cannot fit. Invalid input is rejected before output slots are written.

The function is axis-neutral: a host maps position/size to X/width for rows or Y/height for columns. It does not own widget creation, painting, event delivery, native window management or OS capabilities.

## The 233-tool catalogue

All 233 names from the supplied list are preserved in `reaper/uiux_catalog.v1.json`.

- `native-renderer`: Tkinter/ttk is the first-party renderer implemented in this increment.
- `catalog-only`: source-tool reference only; no automatic install, import, execution, licensing grant or tested adapter is implied.

OSS/free-tier notes reproduce the supplied list and are not a legal review. Confirm license, commercial use, hosted-service restrictions, account requirements and current vendor pricing before adoption. The Foundry does not download assets or start third-party services.

## Security and trust boundaries

- Duplicate JSON keys, invalid UTF-8, non-finite numbers, symlinked input files and oversized manifests are rejected.
- Unknown application, screen and component fields are rejected.
- HTML output escapes user-controlled text and contains no script runtime.
- External actions require an explicit host callback. Missing callbacks produce disabled native buttons; preview buttons are inert and disabled.
- No implicit network, filesystem mutation, process launch, credential access or package installation occurs.
- Sample metrics are not telemetry. Operational dashboards must bind real repository/CI data and display freshness and provenance.

## Verification

~~~
python -m pytest tests/test_uiux.py -q
python -m pytest tests/test_uiux_rpr.py -q
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-ui-layout-tests
ctest --test-dir build -R native-ui-flex-layout --output-on-failure
~~~

The Tk renderer requires a desktop display for visual walkthroughs. Manifest, catalogue and HTML-preview tests are display-independent. This release does not claim Qt, Flutter, React, Figma or other catalogue products as implemented adapters.

## Continuation boundary

The initial increment delivers the portable UI contract, one native renderer, one static preview backend and a bounded native flex layout primitive. Each additional framework adapter must define its target, capabilities, license basis, supported versions, interaction tests and CI evidence before its catalogue status can be promoted.
