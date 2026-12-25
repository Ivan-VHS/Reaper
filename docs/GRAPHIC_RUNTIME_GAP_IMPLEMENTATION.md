# Graphic Runtime Gap Implementation — Reaper

## Scope
Reaper is a language/IDE and developer-workspace product. Mobile visual architecture applies only to a separately scoped companion or preview, never as a replacement for the Tk/Win32 desktop IDE or compiler/runtime.

## Read-before-write findings
- Canonical semantic tokens: `assets/identity/tokens.css`.
- Existing design identity: `assets/identity/design-map.svg`.
- Native adapter in `docs/visual-system.v1.json`: Tk / Win32.

## Missing implementation targets
1. Make token roles explicit across the web workspace and native shell; eliminate remaining component-local color/spacing values where they conflict with the registry.
2. Add a component contract for editor/command surfaces, diagnostics, document outline, search, context actions, progress, empty/error states and status badges.
3. Define navigation graph and state ownership for the web workspace; avoid view-specific competing state.
4. Validate narrow widths and 320–430 px only for mobile-capable companion surfaces; desktop IDE remains adaptive desktop.
5. Add keyboard-first focus, command navigation, reduced motion and 44 px touch targets for touch contexts.
6. Preserve compiler and project execution semantics; visual changes may not fake build/test success.

## Acceptance evidence
- Web assets have no broken references and interaction tests cover all visible controls.
- Desktop build and relevant frontend checks pass.
- Native/mobile boundary and any browser-demo simulation are documented.

## Renderer v1 — implementation status

The first pixel-writing backend now exists as a separate C17 library:
- source: src/graphics_renderer.c;
- public API: include/reaper/graphics_renderer.h;
- Reaper contract: frameworks/graphics_renderer.rpr;
- native and language-level conformance: tests/test_graphics_renderer.c and tests/graphics_renderer_conformance.rpr.

It writes premultiplied RGBA8/BGRA8 pixels using caller-owned surfaces and scratch buffers. The v1 slice includes vector path rasterization, gradients, affine transforms, clipping, image sampling and host-shaped glyph-mask compositing.

This closes the missing CPU pixel-raster primitive, but does not yet connect Graphics Minimums scene packets directly to draw commands. A scene-to-render adapter is still required. It also does not create native windows, present swap chains, shape text, decode assets, parse SVG/CSS/HTML or provide GPU acceleration and advanced filters. Keep the existing not_rendered scene-packet state until an actual adapter consumes a scene and reports verified output.
