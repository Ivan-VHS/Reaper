# Reaper-native UI cutover across the Ivan-VHS portfolio

## Inventory snapshot

The portfolio contains nine repositories and 69 tracked HTML routes. Every route
is now represented in its repository's web-surfaces/manifest.rpr and points to
a Reaper scene descriptor. Per-repository CI checks route uniqueness, source
existence, and descriptor existence.

| Repository | HTML routes | Reaper mappings | Native host status |
|---|---:|---:|---|
| Pytyliki | 4 | 4 | Native host parity not qualified |
| Reaper | 9 | 9 | C17 scene core and SVG reference renderer; native platform host pending |
| OPlague | 5 | 5 | Native host parity not qualified |
| VentuSample | 4 | 4 | Native host parity not qualified |
| DAK | 34 | 34 | Qt Widgets host and Qt Quick Foundry exist; Reaper scene adapter not qualified |
| Kaskad | 3 | 3 | Native host parity not qualified |
| SAM | 4 | 4 | Native host parity not qualified |
| Kungen | 3 | 3 | Native host parity not qualified |
| Potreby | 3 | 3 | Native game core and semantic scenes exist; Reaper scene adapter not qualified |
| **Total** | **69** | **69** | **Native parity pending** |

## What is implemented

- Reaper semantic scene descriptors cover every tracked HTML route in all nine
  repositories.
- The Kungen product site now has a dedicated scene descriptor.
- Potreby now has separate descriptors for its product site and 2027 UI shell.
- DAK now maps its Potreby visual showcase and mobile download center.
- Each repository has a standard-library Python validator and a GitHub Actions
  workflow that fails when an HTML route is unmapped, duplicated, stale, or
  references a missing scene file.
- The Reaper portfolio registry keeps the aggregate route count and migration
  status in one RPR source.

## What is not yet complete

This is not yet a complete replacement of HTML, CSS, and JavaScript.

The current Reaper UI runtime has a C17 retained scene model and an SVG
reference renderer. It does not yet provide a qualified native platform host
for all nine projects. DAK has a native Qt desktop shell and a separate Qt
Quick UI Foundry, but its Reaper scene binding is not yet a qualified renderer
for every descriptor. Potreby has a native game core, but its HTML preview and
product surfaces have not been proven equivalent in a native Reaper-driven
window.

CSS variables, layout rules, typography, responsive behavior, and inline style
blocks still need to be translated into Reaper theme/layout contracts and
native renderer primitives. JavaScript event handlers, persistence, timers,
notifications, downloads, and other user-facing logic still need to be moved
to Reaper domain modules or the existing native product cores. A route mapping
alone does not perform that port.

JavaScript used for builds, test harnesses, CI, generators, or repository
maintenance is tooling, not a browser UI, and should remain in the relevant
toolchain.

## Mandatory cutover sequence

1. Keep the Reaper scene registry authoritative for UI meaning and actions.
2. Inventory each page's linked and inline CSS/JS; assign every visual rule and
   behavior to a Reaper module, native core, or explicit external service.
3. Implement native renderers for the actual product hosts. Unsupported
   components must fail visibly rather than disappear.
4. Wire pointer, keyboard, focus traversal, text shaping, clipboard, dialogs,
   accessibility, DPI, and responsive re-layout.
5. Compare state transitions and screenshots at supported viewport/DPI sizes.
6. Build and smoke-test the actual installed native application on each
   supported OS.
7. Only after those checks pass, remove browser runtime files or generate them
   as compatibility exports. Preserve static documentation until its
   publication replacement exists.

## Commands

In Reaper:

    python -m reaper --check applications/native_ui_cutover/main.rpr
    python -m reaper applications/native_ui_cutover/checks.rpr

In each product repository:

    python tools/validate_reaper_ui_coverage.py
    python tools/validate_reaper_ui_coverage.py --json

The CI workflow reports route coverage only. CSS/JS parity and native-host
rendering parity intentionally remain marked NOT VERIFIED until tested.
