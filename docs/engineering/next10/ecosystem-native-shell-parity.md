# Ecosystem native-shell parity v1

**Owner:** Reaper cross-repository orchestration  
**Scope:** move interactive web UI behavior to real native application surfaces; reconcile all declared application capabilities with their owning native services.

## Scope and evidence

The current authenticated repository inventory contains eight Ivan-VHS repositories: Pytyliki, Reaper, OPlague, VentuSample, DAK, Kaskad, Ynifed and MEMENTO. The executable HTML/JavaScript application surfaces are concentrated in DAK Desktop/Mora/Mobile and Reaper Kontexa. The HTML files in Pytyliki and VentuSample are documentation pages; Kaskad's `site/index.html` is its publication site. They are not application runtimes to be wrapped.

## Repository routing matrix

| Repository | Existing native surface | Interactive HTML surface | Required parity work |
|---|---|---|---|
| DAK | Qt 6 Widgets `desktop-native`; Kotlin/JNI plus C/C++ for `mobile-dak` | `desktop/`, `ecosystem/mora/`, `mobile-dak/` | Port actual desktop preferences, command palette, app/context actions, workspace/focus profiles, quick actions, newsroom/feed view, security/settings state and mobile interactions. Preserve allowlisted launch and OS-capability boundaries. First slice: native SetupUP preference import/export in DAK PR #465. |
| Reaper | Reaper Studio shell policy in `studio/experience_shell.rpr`; existing native compiler/runtime and host contracts | `kontexa/web/` | Create a browserless native Kontexa shell over the existing loopback service. Cover translation jobs/progress/cancel; language/style/domain controls; document import/export; glossary; history; cognition/insights; quality report; editorial decisions/undo; counterfactual branches and alternatives; provider config/test; cache status/clear; help/new-document flows. The Python engine and HTTP contracts remain the current source of behavior until an independently verified Reaper-native replacement exists. |
| Pytyliki | Tk desktop `desktop/pytyliki_desktop.py`; C11 and language/toolchain native mechanisms | No interactive app HTML found; one documentation HTML page | Reconcile the desktop's visible diagnostics, CPU/memory/processor profiles, evidence and reports against implemented APIs and tests. Do not create a browser port for documentation HTML. Keep hardware discovery read-only. |
| OPlague | Slint desktop `apps/desktop/ui/app.slint` with Rust host in `apps/desktop/src/main.rs` | No interactive app HTML found | Surface only implemented read-only inventory and inspection operations. Add native views only when the Rust core exposes the operation and tests; never turn install/enable/unload or payload execution into actions. |
| VentuSample | Qt Widgets desktop `src/mainwindow.cpp` and native audio/DSP dialogs | No interactive app HTML found; one documentation HTML page | Reconcile every DAW/workspace/audio-suite/CineForge action with its native service, job state and tests. Preserve offline DSP and source-file safety; do not claim real-time device, VST or driver support without an actual engine. |
| Kaskad | Native Win32/C11 research workbench `native/research_workbench/src/win32_main.c` plus bounded search/action libraries | `site/index.html` is a publication site, not an app shell | Keep publication/navigation distinct from the native read-only research workbench. Expand native operations only when the catalog, C action registry and evidence contracts support them; never present computation as proof. |
| Ynifed | Native Win32 function-access shell and C11 YNI/decision services | No HTML app found | Ensure every visible action resolves through the native C registry, displays route/maturity/boundary, and disables unavailable actions. Preserve read-only federation and decision provenance. |
| MEMENTO | Qt Widgets desktop `apps/desktop/src/main.cpp`; C11 RIFT store | No HTML app found | Ensure task/memo/alert lifecycle, tagging, persistence, archive/crystallize and export/recovery operations map to RIFT APIs and validated state transitions. |

## Cross-cutting native-shell rules

1. A button is launchable only when it dispatches to an implemented native service or a fixed, allowlisted native process target. A catalog entry, mock view or HTML label is not implementation evidence.
2. Every feature row records its owning module, public contract, capability/effect boundary, UI action, persistence model, maturity, regression test and platform support.
3. Browser-local state must be migrated deliberately. Export/import is versioned, bounded and validated before state changes. Secrets remain in the owner repository's protected credential path and must never be copied into preference exports.
4. UI code does not acquire kernel/device authority. Hardware, driver, file mutation, process launch and external provider requests go through existing permission/capability contracts and explicit user actions.
5. Existing domain ownership stays in place: Pytyliki owns bounded native mechanisms; Reaper owns general policy/orchestration; OPlague owns read-only device evidence; VentuSample owns offline audio/DSP; DAK owns OS integration; Kaskad owns research provenance; Ynifed owns decision/federation records; MEMENTO owns RIFT records.
6. A feature is closed only after positive, negative, malformed-input and boundary tests, a native build, and an honest platform/maturity note.

## NEXT-10 execution horizon

| # | Outcome | Acceptance gate | Status |
|---:|---|---|---|
| 1 | Inventory the eight repositories and distinguish interactive HTML from static publication/docs | Source tree and native entry points recorded; no static HTML treated as an app | Verified |
| 2 | Port a first DAK settings interchange slice | Native C11 contract tests pass; SetupUP import/export is bounded and requires explicit Save | In progress; PR #465 open |
| 3 | Port DAK command palette, context commands and preference application | Native actions match web semantics; no unsupported action enabled | Predicted |
| 4 | Implement browserless native Kontexa workspace over the existing local API | All web workflows above have native views or an explicit unavailable status; browser is not launched | Ready after native UI technology/build target is selected by existing repo constraints |
| 5 | Reconcile Kontexa's local-storage state with native bounded persistence | Glossary/history/editorial decisions round-trip; undo and privacy boundaries tested | Predicted |
| 6 | Reconcile OPlague, Pytyliki and VentuSample visible features with backend registries | Every visible action has a real owner and test; unavailable operations are disabled | Predicted |
| 7 | Reconcile Kaskad, Ynifed and MEMENTO action decks with their native C APIs | Registry routes, maturity and action availability agree with UI state | Predicted |
| 8 | Complete DAK Android-native parity | Mobile UI actions map to Kotlin/JNI/native services and Android tests | Predicted |
| 9 | Add cross-repository parity conformance | CI detects orphan HTML actions, missing native routes and false-ready registry entries | Predicted |
| 10 | Close all remaining capability gaps | Each claimed feature has native implementation, test evidence, platform limits and documented owner | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK and Reaper contain the broad interactive HTML/JS surfaces. Their native surfaces exist in different maturity states; DAK has a Qt host desktop, while Kontexa currently exposes a local HTTP service plus HTML/JS client.
- **Known:** OPlague, VentuSample, Kaskad, Ynifed and MEMENTO contain native desktop/host UI implementations. Pytyliki contains a Tk desktop shell. Their checked-in HTML files are absent or documentation/publication-only.
- **Inferred:** The fastest low-risk path is to keep existing native service ownership and replace only the view/dispatch layer where a browser UI currently owns user interaction.
- **Unknown:** The exact set of features that can be activated on each end-user machine depends on built binaries, SDK/runtime availability and platform-specific services. Repository declarations are not proof of runtime readiness.

## Change log

- 2026-12-09: initial inventory from current repository trees and source entry points. DAK preference import/export first slice created in PR #465; Qt build evidence is pending.
