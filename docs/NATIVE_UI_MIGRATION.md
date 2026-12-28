# Native UI migration — Reaper

**Branch:** `native-ui/migration-20261228`  
**Inventory:** 10 HTML, 24 CSS, 34 JavaScript files.

## HTML entry points

- `PROJECT_ATLAS.html`
- `applications/memento/index.html`
- `control-center/index.html`
- `design-system/ghost-cable/preview.html`
- `design-system/mora/preview.html`
- `docs/reaper2-launcher/index.html`
- `docs/resource-allocation-500-uah.html`
- `kontexa/web/index.html`
- `mini-apps/index.html`
- `site/index.html`

## Native destination

- **C17 / Win32:** extend the existing `studio/native/` application and `reaper_studio_native` shell contract.
- **Reaper language:** keep language/compiler/runtime semantics in the Reaper toolchain; do not represent an HTML page as a Reaper implementation merely by renaming it.
- **Memento and Kontexa:** these are separate functional products, not just Studio screens. They need native application modules with explicit data models, file access, persistence, undo/redo and provider boundaries before their HTML can be retired.
- **Design previews and atlas:** migrate descriptive content to Markdown and visual references to SVG/PNG; retain source assets and design tokens.

## Acceptance criteria

Native screens must be keyboard-operable, high-DPI aware, accessible, testable without network access, and must use existing Reaper services rather than duplicate business logic. No embedded browser is an acceptable final replacement.

**Status:** native Studio target verified in source; Memento/Kontexa and generated/documentation surfaces remain migration work.
