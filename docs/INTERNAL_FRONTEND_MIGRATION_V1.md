# Internal Frontend Migration v1

**Repository:** Reaper  
**Canonical application language:** Reaper (.rpr)  
**Native host/rendering owner:** Pytyliki  
**Status:** source inventory, C17 retirement-evidence API and PR-diff CI gate implemented; the Reaper UI compiler/typed IR and native renderer are not implemented.

## Objective

Make Reaper source the only authored language for application-facing view semantics: screen structure, state, interaction rules, navigation, accessibility intent, design tokens and workflow policy. Pytyliki supplies bounded native host mechanisms and the eventual native renderer. A generated platform artifact is allowed; handwritten HTML, CSS, JavaScript, TypeScript, JSX or foreign UI-framework source is not a long-term source of truth.

This does **not** merge the other language grammars in the ecosystem. Reaper owns product/UI semantics; Pytyliki owns native host mechanisms. The internal UI representation is a versioned contract, not a claim that a renderer already exists.

## Audited surfaces

The machine-readable inventory is `.vhs/frontend-migration.v1.json`. It records four current groups:

| Surface | Current implementation | Intended owner | State |
|---|---|---|---|
| Control Center | HTML, JavaScript, CSS, browser DOM | Reaper | Legacy compatibility |
| Kontexa web | HTML, JavaScript, CSS, browser DOM | Reaper | Legacy compatibility |
| Reaper Studio | Python, Tkinter/ttk | Reaper semantics; Pytyliki host | Legacy compatibility |
| Design tokens | CSS custom properties | Reaper UI token contract | Extraction pending |

The current C17 `reaper_ui_extent` library supplies geometry, range, breakpoint, grid and motion primitives. It is not a widget system, a window server or a renderer.

## Contract boundary

The target `ivhs-ui-ir-v1` must represent, with explicit types and provenance:

- screens, component trees, stable identities and layout constraints;
- state, events, actions, navigation and asynchronous outcomes;
- typography, color, spacing, responsive constraints and reduced-motion preferences;
- accessibility names, roles, focus order, keyboard operation and contrast intent;
- declared host effects, capabilities, input/resource budgets and failure states;
- source maps from compiled host artifacts back to `.rpr` source.

The target must not evaluate arbitrary foreign source, load an untrusted UI plugin, or bypass Reaper capability/effect policy. Unsupported UI nodes fail closed.

## Migration sequence

1. Inventory and track the existing frontends; keep each legacy surface until its replacement and parity evidence are available.
2. Specify the Reaper UI syntax and typed UI IR, including stable node IDs, source maps and semantic versioning.
3. Add parser, type/effect validation and positive/negative/boundary conformance fixtures.
4. Implement deterministic lowering from verified UI IR to a renderer-neutral host plan.
5. Implement the Pytyliki native host adapter and renderer with explicit ownership, event, resource and capability contracts.
6. Port design tokens and geometry into typed internal tokens; generate host artifacts instead of hand-maintaining CSS.
7. Port Control Center and Kontexa web surfaces, then Reaper Studio, preserving every interaction and keyboard/accessibility path.
8. Run old/new differential interaction tests and cross-platform target builds.
9. Switch each application behind a reversible feature flag; keep the legacy adapter available during validation.
10. Retire each old frontend only when the C17 evidence gate reports no missing criteria.

## C17 retirement-evidence API

`include/reaper/ui_migration.h` exposes an unsigned 64-bit evidence mask. `reaper_ui_migration_can_retire_legacy` accepts only known evidence bits and returns true only when all eleven requirements are present. Unknown bits and null output pointers fail closed. The C17 test covers the empty, one-missing, complete and unknown-bit cases.

The C17 API is paired with `.github/workflows/internal-ui-source-gate.yml`, which inspects changed paths against the base-branch inventory. It blocks new browser/native GUI source and refuses legacy-source deletion until a complete retirement receipt records all eleven evidence items. Repository branch protection must still require this workflow as a status check for the rule to be mandatory. No legacy files are deleted by this migration increment.

## Known implementation boundary

The current Reaper language does not yet have a complete UI declaration grammar, UI typed IR, native event loop or production renderer. The Python runtime and Tk Studio host remain active compatibility implementations. The OPlague/other repositories must not infer renderer support merely from this specification or from a registry entry.

## Verification

Run the focused native contract test through the normal CMake test suite:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-ui-migration-tests
ctest --test-dir build -R native-ui-migration-evidence --output-on-failure
```
