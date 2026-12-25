# Reaper Frontend Fleet Migration v1

**Snapshot date:** 2026-12-25
**Canonical application authoring language:** Reaper (.rpr)
**Repositories:** nine Ivan-VHS repositories
**Status:** route descriptors indexed; full runtime replacement is not complete.

## Fleet inventory

| Repository | HTML routes | Reaper manifest routes | CSS files retained | JS files retained |
|---|---:|---:|---:|---:|
| Pytyliki | 4 | 4 | 14 | 1 |
| Reaper | 9 | 9 | 24 | 9 |
| OPlague | 5 | 5 | 13 | 2 |
| VentuSample | 4 | 4 | 13 | 1 |
| DAK | 34 | 34 | 50 | 46 |
| Kaskad | 3 | 3 | 16 | 1 |
| SAM | 4 | 4 | 14 | 2 |
| Kungen | 3 | 3 | 14 | 1 |
| Potreby | 3 | 3 | 2 | 7 |
| **Total** | **69** | **69** | **160** | **70** |

Every HTML route is now represented in a repository-local Reaper surface manifest. The five previously unregistered routes are covered by new semantic scene descriptors in DAK, Kungen and Potreby. This is route inventory coverage, not proof that every page behavior has been ported.

## Architecture boundary

Application UI and interaction policy are authored in Reaper. The existing semantic frontend contract describes nodes, typed properties, semantic style tokens, state bindings, routes and named Reaper handler symbols. Native UI scene contracts describe accessible components, actions, responsive layout and capability checks.

Generated browser-host JavaScript and semantic host CSS are compatibility/runtime outputs, not the intended application source language. They must remain available while the browser renderer is still required. A generated host bridge is not equivalent to executing Reaper handlers inside a fully qualified native or WASM runtime.

Current Reaper documentation marks the end-to-end frontend as partial. In particular, native .rpr AOT/WASM lowering and in-browser Reaper handler execution remain open. Native windowing and input also require a trusted host adapter; a valid semantic scene does not itself create an OS window.

## Decommission gates

The legacy HTML/CSS/JS files are not deleted by this migration step. They can be retired only after all of the following are proven in CI/release evidence:

1. Reaper handlers execute through the selected WASM or native runtime, including state updates and event dispatch.
2. Native window, display, keyboard, pointer, accessibility and DPI host adapters are qualified on supported platforms.
3. Each migrated product passes behavior-parity tests for its existing workflows, persistence and integrations.
4. Visual, responsive, accessibility and input regression suites pass on supported targets.
5. Production builds and release artifacts use the Reaper source and generated runtime, with rollback evidence.
6. All deployed entry points route to the Reaper runtime; no live page still depends on legacy application-authored assets.

The executable gate is in frameworks/repository_frontend_fleet_v1.rpr. It intentionally reports BLOCKED until these conditions are actually satisfied.

## Verification

Run:

```sh
python -m reaper applications/web_surface_migration/fleet_checks.rpr
python -m reaper applications/web_surface_migration/checks.rpr
```

A passing fleet check proves the recorded repository inventory and route-manifest totals. It does not claim that all 230 CSS/JS files are obsolete, that every app is behavior-equivalent, or that the native/WASM runtime is ready for production.