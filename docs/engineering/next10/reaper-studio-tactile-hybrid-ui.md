# NEXT-10 — Clo Reaper Studio tactile instrument UI

**Task:** `reaper-studio-tactile-hybrid-ui-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Branch:** `feat/reaper-tactile-instrument-ui`  
**Primary workstream:** Domain & Integration Engineering (Studio desktop host)  
**Status:** PR #977 open as draft; automated CI pending; native 4K visual sign-off pending

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and reason | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository guidance, visual contracts, Tk host and C17 geometry layer. | First step; establishes ownership and constraints. | Read `AGENTS.md`, Continuity Doctrine, workstream map, existing Studio theme and UI tests. | Existing visual contract may conflict with user direction; retain its capability/accessibility gates. | High | Verified |
| 2 | Define the combined visual hierarchy and explicit limits for all ten styles. | Required before changing individual widgets. | New visual contract maps each style to a concrete role and a guardrail. | Too many simultaneous metaphors could make the IDE noisy; industrial/tactile remains dominant. | High | Verified |
| 3 | Add material tokens, compact typography and shallow tactile ttk styles. | Core visual foundation for the desktop shell. | Every palette has surface/edge/glass tokens; palette contrast tests pass. | Platform ttk engines differ; keep the style API native and use fallback tokens. | High | In progress |
| 4 | Apply material hierarchy to toolbar, project/editor/output panes and status strip. | Depends on stage 3 tokens. | Existing commands and widgets keep their callbacks; no new fake capability appears. | A platform may render relief subtly; preserve explicit borders and focus states. | High | In progress |
| 5 | Align the initial desktop frame to exact 16:9 and add the native aspect-fit primitive. | Same display contract must be represented in Python and C17. | Python tests cover 4K, 1080p and intermediate resolutions; C tests cover wide/tall/failure paths. | Native host may apply scaling differently; verify on a real Windows display before sign-off. | High | In progress |
| 6 | Run focused Python theme/desktop tests and the CMake native geometry target. | Validates current implementation. | `python -m pytest tests/test_desktop_ergonomics.py tests/test_ui_theme.py tests/test_ui_theme_constitution.py tests/test_visual_system.py`; `cmake --build ...`; `ctest -R native-ui-extent-geometry`. | Toolchain or baseline test drift may block; fix root causes and report skipped checks. | Medium | Ready |
| 7 | Review keyboard/focus, text contrast, tree density and reduced-motion behavior. | Required before visual acceptance. | Palette contrast tests pass; manual keyboard/focus pass recorded; source/log remain opaque. | GUI test environment may lack a desktop; use automated checks and mark manual review pending. | Medium | Predicted |
| 8 | Capture a native Windows 4K screenshot and compare the actual rendered window with the visual contract. | Requires a Windows desktop at 4K and real fonts. | Screenshot from running Clo Reaper Studio, with the 16:9 frame and pane layout visible. | No Windows desktop is available in the current execution environment; do not substitute a mock screenshot. | Low | Predicted |
| 9 | Publish the visual contract, task manifest and developer entry-point link. | Records implementation limits and future compositor boundary. | New visual contract, NEXT-10 record, task manifest and README link are committed to the feature branch. | Keep claims matched to implemented Tk/native behavior. | High | Verified |
| 10 | Review the branch diff, open a focused PR and inspect CI results. | Final delivery gate. | Draft PR #977 is open; Windows live capture passed; Python/C17 and repository workflows remain pending in GitHub Actions. | Protected main and required checks remain authoritative; do not bypass them. | Medium | In progress |

## Known / Inferred / Unknown

### Known
- Clo Reaper Studio currently uses a Tk desktop host and the existing `reaper/ui_theme.py` theme boundary.
- `src/ui_extent.c` is compiled as C17 and has an established native test target.
- The theme already has a contrast validator and a Windows Mica request with opaque fallback.
- The implementation branch adds material tokens, compact ttk styles, desktop pane styling, 16:9 geometry and C17 aspect-fit regression coverage.
- The Windows 2022 live-screenshot workflow completed successfully, ran Python syntax compilation, launched Studio, and committed `assets/screenshots/reaper-studio.png` to the PR branch. The runner capture is not a physical 4K-monitor sign-off.

### Inferred
- The current black/white/yellow Mora identity is the most coherent base for the requested industrial/tactile blend.
- A native 16:9 window hint will be honored only by window managers that support the hint.
- Tk raised/sunken relief can express shallow tactile states, but rendering depth will vary by platform theme.

### Unknown
- Actual Windows 11 4K rendering on a physical UHD display, installed font availability and DPI behavior at 4K remain unverified.
- The Python suite and the dedicated C17 test workflow have not yet returned results; their runs are still queued.
- Native liquid-glass refraction and GPU blur remain outside the current Tk host's demonstrated capability.

## Delivery rule

Do not mark the task fully verified until focused Python tests, the C17 native geometry target and the branch CI have been inspected. Do not claim liquid-glass rendering or Windows 4K visual sign-off without a real native screenshot.
