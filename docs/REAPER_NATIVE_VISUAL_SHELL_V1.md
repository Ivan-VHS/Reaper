# Reaper Native Visual Shell v1

**Status:** implementation slice added; native host integration and external conformance remain gated.

## Scope

This module turns the visual-shell brief into versioned Reaper contracts and a small C17 calculation layer. It deliberately does not replace the existing IVHS Triad 22 palette, reaper_ui_extent, Studio theme API, or host toolkit. The canonical palette remains design-system/ivhs-color-system-v1.json; studio/visual_shell_v1.rpr carries semantic rules and renderer descriptors; include/reaper/visual_shell.h and src/visual_shell.c provide bounded native calculations.

## Architecture

The intended data flow is:

AppState → semantic palette and layout validation → visual descriptors → host capability adjudication → native renderer

The Reaper source module validates semantic inputs, typographic roles, contrast gates, motion policy, layout constraints and render fallback decisions. The C17 library handles numerical operations that are better isolated in a native leaf: OKLCH gamut mapping, signed APCA-like contrast measurement, simulated CVD color distance, glass/button profile generation, one bounded spring step and frame-time policy.

No DOM or retained widget tree is mutated by the contract layer. The host consumes immutable descriptor values and decides which platform operations it can safely provide.

## Canonical color contract

- The existing 22-token Triad file remains the single source of truth. This feature does not duplicate its HEX values or create a parallel token catalog.
- The Reaper validator consumes a small parsed projection of each palette entry in the source order: `[number, name, hex, group, role]`. It checks all 22 sequential IDs and field shapes; the JSON file remains the actual source of values, and no derived HEX palette is stored in the `.rpr` module.
- Color calculations use OKLCH/OKLab as their perceptual working representation. sRGB conversion exists only at the display boundary.
- The C17 converter preserves lightness and hue while reducing chroma by a deterministic 28-step binary search when the requested color is outside the sRGB gamut.
- The Reaper module accepts only the normalized OKLCH domain L in [0,1], C in [0,0.4], and hue in [0,360].
- The canonical lightness transform is f(L)=L²/(L²+(1-L)²). Chroma coupling is C'=C(1-(2L-1)²). These are explicit project design curves, not a claim that human color perception is fully described by one equation.
- Hue torsion uses angular offsets with wraparound in a 360-degree circle.

## Contrast and color-vision checks

The Reaper contract exposes the brief's local contrast floors: body 75 Lc, large type 60 Lc, decorative content 45 Lc. Signed polarity is retained; the gate compares absolute Lc. This threshold table is a project policy, not a claim of formal WCAG/APCA compliance.

The C implementation is an independently written, bounded base-equation measurement adapter based on SAPC/APCA 0.0.98G-4g constants. It is explicitly **not** the official apca-w3 package and does not certify APCA conformance. APCA's maintainers identify apca-w3 as the official implementation to use for production development; a production accessibility gate should replace or cross-check this local adapter against the official library and its current licensing / usage terms ([official APCA implementation](https://github.com/Myndex/apca-w3), [compliance requirements](https://github.com/Myndex/SAPC-APCA/blob/master/documentation/minimum_compliance.md), [APCA math and constants](https://github.com/Myndex/SAPC-APCA/blob/master/documentation/README.md)).

CVD simulation uses the severity-1.0 dichromacy matrices from Machado, Oliveira and Fernandes (2009). Inputs are decoded from sRGB into linear RGB before the matrix operation. The resulting colors are converted to CIELAB D65 and measured with CIE76 ΔEab*. The policy gate requires all three protanopia, deuteranopia and tritanopia distances to be greater than 3.0. This is a screening gate for pairwise separation, not a complete accessibility evaluation. See [Machado et al., IEEE TVCG 15(6), 2009](https://doi.org/10.1109/TVCG.2009.113).

## Material and motion profiles

Glass profile inputs are normalized to [0,1]. The descriptor computes IOR from 1.0 to 1.45, blur up to 18 px from background luminance and normalized motion, a focused/unfocused edge-highlight intensity, and a density-linked emission value. These values are renderer inputs; no shader, optical transport or Fresnel calculation is executed by this library.

Button states expose idle, hover, pressed and disabled parameters. Reduced-motion mode removes Z lift and scale deformation while preserving focus indication and input feedback. The spring helper performs one semi-implicit Euler integration step and rejects a timestep larger than 1/60 second. Scheduling, timestamp acquisition, pointer capture and haptics stay in the host adapter.

The frame policy supports only the contract's 60 Hz (16,666 μs) and 120 Hz (8,333 μs) budgets. When a frame misses its target, the Reaper contract requests a lower level of detail rather than allowing optional effects to starve interaction.

## Typography and layout

The Reaper contract restricts the modular type ratio to 1.25 or approximately 1.333 and binds display / heading / body / caption roles to explicit weights. Layout snapshots are validated against positive extents and a recommended 44 px interactive target. The host remains responsible for DPI scaling, keyboard traversal, text scaling, focus rendering and responsive constraint solving.

## Host capability boundary

The current project profile identifies Tk / Win32 as the Reaper Studio host. The current feature therefore returns an opaque native fallback unless a host explicitly confirms the volumetric rendering capability and its frame budget. The code does not claim to deliver GPU blur, true refraction, Fresnel lighting, subsurface scattering, haptic hardware support, or a complete native window shell.

## Build and tests

- C17 leaf: reaper_visual_shell
- Public header: include/reaper/visual_shell.h
- Native test: reaper-visual-shell-tests
- CTest name: native-visual-shell-math
- Reaper source contract: studio/visual_shell_v1.rpr
- Reaper contract test: tests/studio_visual_shell_v1.rpr

Build with the repository's standard CMake test configuration and run CTest. Run the Reaper source and conformance files with the repository's configured Reaper test runner. CI results, not file presence, determine whether the branch is accepted.
