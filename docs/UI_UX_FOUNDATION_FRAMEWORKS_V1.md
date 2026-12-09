# Reaper UI/UX Foundation Frameworks v1

**Schema:** `reaper.ui-ux-foundation.v1`  
**Executable Reaper modules:** `frameworks/ui_ux/`  
**Native primitives:** `include/reaper/ui_extent.h`, `src/ui_extent.c`  
**Conformance:** `tests/ui_ux_foundation_conformance.rpr`, `tests/test_ui_ux_foundation.py`  
**Maturity:** executable policy and validation layer. Rendering, physical input, durable persistence, transport and release publication remain host/provider responsibilities.

## Architecture

The UI/UX surface is organized as five cooperating Reaper frameworks. `foundation.rpr` provides a stable catalogue and validates the module contracts. Existing Studio theme, motion and dimension-constructor code remains supported; this increment does not replace the Tk-native Studio shell or introduce a second runtime.

| Framework | Owns | Main contracts |
|---|---|---|
| ReaperCanvas Engine | Artboards, bounded geometry, layers, connections and grid policy | Layer/connection validation, scene validation, grid plans and native snap policy |
| ReaperDesignSystem | Semantic tokens, light/dark/system themes and component recipes | Token-role validation, theme resolution, token lookup and minimum interactive target policy |
| ReaperUXFlow | Screen states, transition graph, focusable controls and routes | Graph integrity, duplicate-edge rejection, reachability and path validation |
| ReaperDataUI | Field schemas, forms, cache freshness and offline operation admission | Type/required/choice validation, stale-cache checks and bounded idempotent queue policy |
| ReaperQualityForge | Accessibility, performance, localization and release evidence | Accessible-name/focus/target/contrast audit, budget checks, locale completeness and review gate |

## Shared rules and boundaries

- Identifiers are stable non-empty text. Collections have explicit limits and reject duplicate identity keys.
- Numeric inputs are checked for type, range and finite behavior where the runtime exposes it.
- Framework functions are deterministic. They do not acquire an implicit clock, filesystem, network, clipboard, GPU, sensor or process capability.
- A valid semantic scene is not a rendered canvas. A valid route is not an executed navigation event. A valid offline queue entry is not a persisted or transmitted operation.
- Reaper owns language semantics, UI policy and orchestration. The native host owns pixels, input delivery, physical layout, platform accessibility-tree publication and action dispatch.
- Data providers own network requests, cache persistence/invalidation and offline replay; this layer only validates explicit data and operation references.
- Release readiness means eligible for human review. It never authorizes signing, publication, deployment or merge.

## C17 host primitives

The existing `reaper_ui_extent` C17 leaf is extended with three functions shared by host adapters:

- `reaper_ui_snap_coordinate`: bounded nearest-grid snapping with half-step ties directed toward positive infinity.
- `reaper_ui_contrast_ratio` / `reaper_ui_contrast_meets`: WCAG relative-luminance contrast ratio for strict `#RRGGBB` sRGB colors.
- `reaper_ui_target_size_meets_minimum`: explicit target width/height comparison.

These complement existing rectangle, interval, grid-layout, responsive-breakpoint, overflow and reduced-motion calculations. C APIs reject invalid pointers, NaN/infinity, malformed colors and unsupported bounds; output parameters are written only on success.

## Verification

Run the focused checks:

```sh
python -m unittest tests.test_ui_ux_foundation
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_extent
ctest --test-dir build -R "native-ui-extent-geometry|python-ui-ux-foundation" --output-on-failure
```

The Reaper-native fixture exercises positive and negative cases across all five frameworks. The C17 test exercises snapping tie behavior, malformed RGB input, known contrast thresholds and target-size boundaries. These tests do not prove native widget rendering, screen-reader integration, 200% DPI behavior, real frame-time performance or persistence/network adapter operation; those remain host-level acceptance work.
