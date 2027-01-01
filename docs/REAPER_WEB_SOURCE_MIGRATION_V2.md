# Reaper Web Source Migration v2

**Canonical application source:** Reaper `.rpr`  
**Browser output:** generated HTML/CSS/JavaScript only  
**Native host boundary:** versioned host adapters; repository-owned domain APIs remain authoritative

## Outcome

HTML, CSS and browser JavaScript are migration inputs, not permanent application source. Their behavior must be re-authored in Reaper and lowered into generated host artifacts. Generated HTML/CSS/JavaScript are allowed because browsers still require a DOM host; they must be reproducible from the Reaper source and pinned host toolchain.

This migration covers every repository and every matching source extension, including `.mjs`. The inventory deliberately includes tests, tools, demos, archived/recovered files and vendored integrations. These categories are not all product screens and must be migrated according to their role rather than mechanically converted into UI trees.

## Per-file workflow

1. Inventory the exact path, Git blob SHA, source kind, owner, role and dependency links.
2. Parse the source and identify routes, DOM structure, selectors, state, event handlers, storage, network/media APIs, keyboard behavior, accessibility names, responsive rules and error/loading/empty states.
3. Author the equivalent Reaper module. HTML becomes a semantic component tree; CSS becomes semantic theme/layout tokens or a typed renderer contract; JavaScript behavior becomes Reaper functions and explicit host calls.
4. Extend Reaper where a required construct is missing. New syntax is not introduced when an existing function/module API can express the feature.
5. Lower the source to a versioned typed UI plan and host package. Every action must call the receiving repository's real domain API with its existing authorization, validation and failure semantics.
6. Run source-vs-Reaper differential tests, interaction tests, browser/native render tests, keyboard/accessibility checks, responsive checks and target builds.
7. Switch the receiving surface behind a reversible feature flag and exercise rollback.

## Reaper-owned retirement gate

`domains/web_migration/contract.v1.rpr` is the executable evidence contract. A source cannot be marked `parity_verified` or `retired` until all eleven evidence items exist:

- source inventory and parser result;
- typed UI IR;
- behavior and renderer parity;
- interaction and accessibility parity;
- capability audit;
- differential tests;
- target build;
- exercised rollback.

An inventory record is not a conversion. A converted Reaper descriptor is not proof of browser/native behavior. A passing render-plan test is not proof that a named action executed. No source may be deleted merely because a sidecar `.rpr` file exists.

## Repository ownership

- **Reaper:** canonical language, typed frontend contracts, compiler/toolchain and generated web host.
- **Pytyliki:** bounded native window, input, drawing, layout, DPI and accessibility mechanisms.
- **DAK:** operating-system, Mora desktop and system-service behavior.
- **Kaskad:** mathematical/research interface; matrix and solver semantics remain in Kaskad.
- **OPlague:** device/driver evidence UI; Reaper descriptors never grant device authority.
- **VentuSample:** creative UI; audio generation, DSP and real-time work remain in VentuSample.
- **Potreby:** game-facing menus/tools; deterministic native gameplay and renderer remain in Potreby/HopeYouRise where configured.
- **SAM:** repository delivery UI; merge policy and GitHub operations remain in SAM.
- **Kungen:** handbook, curriculum and editorial reading surfaces.
- **DIND:** video/animation production planning UI; media/render providers remain host-owned.
- **Noi:** offline media review/look-development UI; playback and frame processing remain in the native media host.
- **Builder-UPT:** build/release workbench UI; command admission, execution and receipts remain in its guarded domain core.
- **HopeYouRise:** engine tooling and frame inspector; simulation, renderer and editor ABI remain in HYR.

## Current Reaper Web Frontend boundary

The current frontend already provides semantic nodes, typed properties/styles, named event descriptors, signals, bindings, routes and a render-plan format. The browser host can render the validated semantic subset and forward named events. Browser-side execution of arbitrary Reaper handlers, complete CSS cascade compatibility and a complete native renderer are not claimed by this migration increment. Unsupported semantics remain explicitly blocked and the source remains intact until the missing runtime capability is implemented.

## Verification

Run the contract fixture with:

```sh
python -m reaper --check domains/web_migration/contract.v1.rpr
python -m reaper examples/web_migration_contract_smoke.rpr
```

The per-repository source inventories under `reaper/migration/` record every source path and Git blob SHA discovered on the default branch. Re-run the inventory after each source change; do not infer completion from file counts alone.


## Audit snapshot — January 1, 2027

The current default-branch inventory covers **13 repositories and 1,331 source files**. It includes `.html`, `.htm`, `.css`, `.js`, `.mjs` and `.webmanifest` files.

| Repository | HTML/HTM | CSS | JS | MJS | Web manifests | Total |
|---|---:|---:|---:|---:|---:|---:|
| Pytyliki | 9 | 22 | 0 | 12 | 0 | 43 |
| Reaper | 21 | 45 | 11 | 27 | 1 | 105 |
| OPlague | 6 | 1 | 0 | 9 | 0 | 16 |
| VentuSample | 6 | 2 | 0 | 10 | 0 | 18 |
| DAK | 102 | 212 | 96 | 221 | 7 | 638 |
| Kaskad | 10 | 31 | 1 | 24 | 0 | 66 |
| SAM | 12 | 35 | 6 | 13 | 0 | 66 |
| Kungen | 8 | 33 | 1 | 2 | 0 | 44 |
| Potreby | 47 | 75 | 55 | 128 | 5 | 310 |
| DIND | 4 | 6 | 1 | 0 | 0 | 11 |
| Noi | 4 | 1 | 0 | 0 | 0 | 5 |
| Builder-UPT | 4 | 1 | 0 | 0 | 0 | 5 |
| HopeYouRise | 1 | 1 | 0 | 2 | 0 | 4 |
| **Total** | **234** | **465** | **171** | **448** | **13** | **1,331** |

These are source-file counts, not a count of active product screens. They include tests, tooling, design tokens, examples, archived/recovered paths and vendored integrations. The detailed source paths, Git blob SHAs, reserved Reaper target paths and scope classifications are recorded in each repository at `.vhs/reaper-web-source-inventory.v1.json`; the corresponding Reaper-readable inventory is `reaper-migration/web_source_inventory.v1.rpr`.

**Migration status at this snapshot: inventory registered; source conversion and parity are not claimed.** The target paths in the inventories are reserved destinations, not files already materialized. All legacy sources remain in place. This is deliberate: current Reaper Web Frontend limitations around browser-side handler execution and full CSS compatibility make early deletion unsafe.


## Implemented conversion batch 1 — January 1, 2027

The following Reaper sources are now materialized in this branch rather than reserved as inventory targets:

- The shared `stdlib/ivhs_control_center.rpr` builder now emits a search input, a JennyFlash signal and a typed binding; action buttons carry stable action IDs, a declared product dispatch capability and an explicit confirmation requirement. The missing primary style declaration was repaired.
- Product control-center sources now include DIND, Noi, Builder-UPT and HopeYouRise in addition to the existing DAK, Pytyliki, OPlague, VentuSample, Kaskad, Potreby, SAM, Kungen and Reaper sources.
- `applications/hopeyou_rise/frame_inspector.rpr` re-authors the frame-inspector view and its reusable behavior functions: bounded zoom, pointer-to-image coordinate mapping, byte-size formatting, RGBA/HEX conversion, dimension/memory admission and typed local-file/export/clipboard host-action requests.
- The Reaper Web Frontend accepts semantic range inputs and a `pointer_move` event. The browser host maps that event to `pointermove`; the C17 event queue has a matching append-only event-kind value and native test coverage.
- The smoke fixtures `examples/web_migration_product_smoke.rpr` and `examples/hyr_frame_inspector_smoke.rpr` compile the product surfaces and test the frame utility functions.

This is a first executable conversion batch, not completion of the 1,331-file inventory. In particular, the current browser host still forwards named events to a host adapter; it does not yet resolve and execute arbitrary Reaper handler functions inside the browser. File decoding, canvas drawing, clipboard access and PNG encoding remain explicit host services. Legacy HTML/CSS/JS stays in place until each exact source has differential behavior, interaction, visual, accessibility, capability, target-build and rollback evidence.


### Product-site conversion extension

A shared semantic builder `stdlib/ivhs_product_site.rpr` and twelve product-specific sources under `applications/*/product_site.rpr` now re-author the main product-site content for Pytyliki, OPlague, VentuSample, DAK, Kaskad, SAM, Kungen, Potreby, DIND, Noi, Builder-UPT and Reaper. These sources preserve the first-release hero statement, capability cards, workflow stages, explicit scope boundaries, repository and README links. Layout is expressed through Reaper semantic layout, spacing, surface, type and responsive grid tokens rather than copied CSS selectors.

The exact original HTML/CSS files remain present. This first product-site source pass preserves the primary information architecture, not every decorative detail, embedded style declaration, animation, or external link in each legacy page. Visual comparison and per-surface refinement are still required. The corresponding `examples/web_migration_product_site_smoke.rpr` fixture is included in the Reaper CI gate.


### DAK / Mora behavior conversion batch

The Reaper branch now contains two DAK-owned semantic modules:

- `applications/duck/mora/experience_shell.rpr` re-authors bounded UI-state normalization, privacy-scoped semantic snapshots, owner/workspace validation, a value-based 64-entry undo/redo journal, preview-first intent planning, stale-preview/session/approval admission and adaptive-render policy.
- `applications/duck/mora/preferences.rpr` re-authors the version-2 presentation preference contract, time validation, day/night and overnight theme scheduling, bounded zoom, reduced-motion/high-contrast/dock preferences, 24-item pinned list normalization and profile presets.

The Reaper Mora desktop descriptor now contains signals and bindings for theme, reduced motion, high contrast, dock auto-hide, zoom and economy mode, plus explicit snapshot/undo/redo controls. The `examples/dak_mora_behavior_smoke.rpr` and `examples/dak_mora_ui_smoke.rpr` fixtures exercise these rules and compile the desktop descriptor.

The DAK browser JavaScript still contains additional behavior such as modal focus trapping, file-backed settings import/export, dynamic application registry rendering and actual host session integration. Those remain separately inventoried migration units; the Reaper behavior module does not claim to replace those host services yet.


### Reaper-owned DAK visual theme conversion

The DAK Mora source now imports `applications/duck/mora/theme.rpr`, which resolves dark/light semantic roles from the shared `stdlib/ecosystem_ui_tokens.rpr` contract. The desktop root carries a validated `theme` property bound to its Reaper signal; the host applies it as `data-rpr-theme`. The browser theme contract now permits only `dark` and `light` values.

The generated Reaper web-host stylesheet has been aligned to the shared matte black / white / signal-yellow palette, with separate light-mode surfaces, text, borders and focus colors. Existing responsive layout, compact/medium viewport behavior, focus-visible rules and reduced-motion handling remain in the generated host stylesheet. This replaces the previous generic blue/steel default palette for Reaper-generated surfaces.

This is a semantic token and renderer-default conversion, not a declaration that every selector, wallpaper, shadow, animation, icon, or per-widget CSS rule from the full DAK stylesheet stack has been reproduced. Those rules remain inventoried and must be mapped into typed Reaper component/theme contracts or host-only rendering primitives before the legacy styles are retired.


### Potreby visual-showcase conversion

`applications/potreby/visual_showcase.rpr` re-authors the visible structure of the integrated DAK/Potreby arcade showcase: branded header, introduction and design directive, Afterlight Dojo stage, AXIS-7 and LOOM-3 identity cards, 60 Hz / 480×270 / 3× render specifications, mode switch, status text and preview-impact control. Its visual style uses the expanded semantic `text.warning` and `text.identity` ink roles rather than raw CSS colors.

The old `preview.js` behavior is represented by Reaper functions `mode_descriptor`, `select_arcade`, `select_versus`, `select_dojo` and `preview_impact`. The impact request is explicitly presentation-only and must not change fighter health, match state or combat simulation. The source states the original visual-only boundary; real combat planning, input timing and deterministic 60 Hz resolution remain owned by Potreby's native runtime.

The original inline SVG artwork and the complete CSS selector/animation system are not yet renderer-parity verified. The two canvas components are named host components for the fighter art; the eventual Potreby/Pytyliki drawing adapter must render their declared art contracts before the legacy preview assets can be retired.


### DAK Mora system application registry and catalogue conversion

The central Reaper branch now includes `applications/duck/mora/system_app_contract.rpr`, a clean Reaper implementation of the stable ten-app registry and its trust-boundary checks:

- validates stable application IDs, aliases and exact local panel references;
- accepts exactly the ten declared application entries and rejects duplicates, missing IDs and external routes;
- parses only the fixed command vocabulary `help`, `status`, `apps`, `clear` and `open <known-app-id>`; shell commands, unknown IDs and extra arguments are rejected;
- validates local workspace count/IDs/active selection and bounded UTC timestamp fields;
- validates backup snapshot schema, preference booleans/scale and a deduplicated bounded request queue.

`applications/duck/mora/system_apps.rpr` turns that registry into a ten-entry Reaper semantic screen with search state, categories, descriptions and one stable, capability-labelled host request per application. `examples/dak_mora_system_app_smoke.rpr` tests the command and data contracts; `examples/dak_mora_system_apps_ui_smoke.rpr` verifies the compiled UI contains ten action controls. Neither the descriptor nor its manifest grants kernel/device authority or performs the native app launch; DAK's host must validate the request again when dispatching it.


### DAK Mora accessibility and modal-focus conversion

`applications/duck/mora/accessibility.rpr` re-authors the pure policy behind the legacy focus helper: visible/focusable element filtering, `aria-hidden`/`aria-disabled`/disabled/tabindex exclusion, cyclic Tab and Shift+Tab behavior, initial fallback to the dialog container when no controls exist, Escape dismissal, backdrop-only dismissal and safe restoration of the previously focused element. It also emits a versioned labelled-modal contract with a stable label and initial-focus target.

`examples/dak_mora_accessibility_smoke.rpr` covers the keyboard and focus boundary cases. The native/browser host still owns actual DOM/native focus calls, focus visibility and screen-reader integration; the Reaper module supplies the deterministic policy and validated target IDs.


### DAK Mora command-palette conversion

`applications/duck/mora/command_palette.rpr` re-authors the legacy quick-command catalogue as structured Reaper data and a semantic UI tree. The catalogue combines navigation, theme, reduced-motion, contrast, dock, focus, settings export/import and the ten registered system-app panels. Search is case-normalized, matches declared keywords/aliases, and is bounded to twenty results. Navigation wraps across the filtered results, selection is resolved again against the current action registry, and host requests carry a stable action ID, target, capability and revision/session context.

Settings import/export are marked confirmation-required. Unknown command IDs, arbitrary shell text, stale or cross-session requests are rejected. The command-palette host still needs to connect the named Reaper events to the Reaper handler runtime and to the DAK preference/settings adapters; a render-plan descriptor by itself does not execute those operations. `examples/dak_mora_command_palette_smoke.rpr` is included in migration CI.


### DAK Mora backup import/export conversion

`applications/duck/mora/backup_workflow.rpr` adds a separate host-operation policy around the versioned local backup validator. Export accepts only a validated snapshot in the current local session. Import requires a validated candidate, explicit user approval, a matching local session and a fresh preview revision; the host receives a typed request that validates the file before restoring and preserves the current state until that validation completes. Invalid backups are rejected without dispatch. The behavior is covered by `examples/dak_mora_backup_smoke.rpr`.


### Full DAK Mora desktop catalogue conversion

The legacy `desktop/mora-catalog.js` data has been moved into `applications/duck/mora/desktop_catalog.rpr`: all **33 applications, 5 native services and 5 ecosystem workbenches** are represented as typed Reaper records, including their descriptions, categories, icons and page IDs. `desktop_catalog_ui.rpr` builds the Reaper semantic catalogue UI with search state, type filters and one stable host action per entry.

Routing preserves the original trust distinction: application entries map to an internal Mora panel; native service entries map to read-only inspection; ecosystem workbenches require an allowlisted native host and explicit approval. Page IDs are checked against each entry's declared page list. The `examples/dak_mora_desktop_catalog_smoke.rpr` fixture checks all 43 records, search filters, route policies and action count. The original JS/CSS/HTML remain in place until the real host adapter renders the cards and handles actions.
