# NEXT-10 — Reaper UI/UX Foundry

**Task:** `uiux-application-foundry-v1`  
**Outcome:** ship a Reaper-manifest-driven UI system with a native Tk/ttk renderer, safe preview export, a 233-entry catalogue and a C17 flex-layout primitive.

## Known / Inferred / Unknown

- **Known:** Reaper already owns theme palettes, contrast checks, motion preferences, C17 extent geometry, the Studio Tk host and Reaper-language contracts.
- **Inferred:** Tk/ttk is the lowest-risk first native renderer because it is already used by Reaper Studio and adds no mandatory third-party runtime.
- **Unknown:** which further frameworks should receive first-party adapters, their current licenses/versions and which downstream repositories should migrate first. Those are not assumed by this increment.

## Ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect theme, motion, extent and application-forge contracts | Read existing modules and tests; reuse their ownership boundaries | Broad repository; focus on UI paths | High | Verified |
| 2 | Define versioned application and component manifest | Stable schema and validation codes; malformed trees and unknown fields fail | Avoid coupling presentation to runtime effects | High | Verified |
| 3 | Add Reaper-native screen/component contract helpers | .rpr smoke fixture passes --check and reference execution | Language subset may reject a construct; keep helpers conservative | Medium | Implemented; runtime check pending |
| 4 | Add C17 flex layout solver | Tests cover grow, shrink, overflow, invalid inputs and unchanged outputs on invalid input | Floating-point boundary behavior; bounded fixed-size arrays | High | Implemented; native build pending |
| 5 | Build and verify the 233-entry tool registry | Unique IDs 1..233, 11 groups, correct maturity labels | Source terms can change; retain provenance and avoid licensing claims | High | Verified during generation |
| 6 | Add Tk/ttk renderer and inert HTML preview | Native controls use explicit callbacks; HTML escapes text and contains no script runtime | Headless CI cannot visually inspect Tk; keep preview tests display-independent | Medium | Implemented; UI walkthrough pending |
| 7 | Integrate CLI and package metadata | catalog/validate/preview/run commands; package data includes registry | Explicit setuptools metadata; validate installed package wheel | High | Implemented; packaging test pending |
| 8 | Integrate CMake and regression tests | CMake registers native-ui-flex-layout and links the C17 leaf library | Existing build options; preserve project compiler flags | High | Implemented; native build pending |
| 9 | Document manifest, maturity and downstream adoption | Quick-start instructions, adapter gates and honest sample-data labels | Avoid automatic mass migration of repositories | High | Implemented |
| 10 | Review branch, CI and next backend selection | Inspect diff and fresh CI; PR remains unmerged until required checks/review | Existing protected branch rules may require owner review | Medium | Pending |

## Execution boundary

This increment does not implement 233 third-party products. It implements the Foundry contract and one native renderer, while registering all supplied tools with explicit maturity. Framework-specific adapters require target selection, capability review, licensing verification and independent tests.
