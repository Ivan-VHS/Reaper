# Cross-repository UI layout audit — 16:9 / 8K

**Audit date:** 2026-12-25  
**Status:** source-level audit and geometry changes committed to the review branch; runtime visual verification remains open.  
**Canonical control plane:** Reaper.  
**Display target:** 7680 × 4320 px (8K UHD, 16:9).  
**Runtime reference:** 1600 × 900 logical px; maximum logical workspace 2560 × 1440 px.

## 1. Scope and method

Repository-tree discovery covered all nine connected repositories and 17,385 tracked files. Focused source inspection covered the primary UI entrypoints and the shared design-system, native-window, and responsive-layout files listed below. The goal of this phase was to align the 8K contract, fix verified frame-size mismatches, and introduce repeatable contract checks without forcing long-form documents, mobile layouts, or non-visual tools into a fixed frame.

This is a source-level audit, not a claim that every individual dialog, settings page, hover state, and screen has already been rendered and manually inspected on an 8K monitor. The runtime capture and interaction matrix remains a release gate.

## 2. Portfolio inventory and observed layout state

| Repository | Main UI surfaces inspected | Source-level finding | Change in this branch |
|---|---|---|---|
| Reaper | Control Center, product surface, embedded workbench, native UI scene contract | Control Center is a long page; its embedded app frame used a viewport-height range instead of a guaranteed 16:9 viewport. The shared layout JSON still named 4K as the canonical regression image. | Embedded app frame now uses 16:9; adds the Reaper-native geometry policy and deterministic contract checks. |
| Duck (DAK repository) | Qt Blackline desktop shell, window/page stack, sidebar, system tray and common desktop surfaces | Initial native window was 1600 × 960 (5:3), with a fixed 1080 × 720 minimum. | Starts from 1600 × 900, fits and centers within the active screen work area, keeps 16:9 during initial fit, and uses Duck product naming in the shell. |
| Pytyliki | Tk workbench, seven work areas, notebook and scrollable report/log panels; native Win32 UI | Tk launch path already uses 16:9 and Windows Per-Monitor-V2 DPI awareness. Several reports are intentionally scrollable. | Shared 8K layout contract and opt-in workspace/scroll/modal geometry helpers; source contract tests. |
| OPlague | Tk device-management UI and web example | Device-management panels use fill/expand layout rather than a fixed-size canvas. The web example is a content page and should retain document flow. | Shared contract and UI stylesheet integration; no unnecessary 16:9 lock added to the device-management page. |
| VentuSample | Qt workstation, generator tab, inspector, output/log views, dialogs, splitters and scroll areas | Main window already fits a preferred 1600 × 900 window to available screen geometry with Qt::KeepAspectRatio; multiple dense surfaces use QScrollArea. | Shared 8K layout contract and source-level checks; existing Qt sizing strategy is preserved. |
| Kaskad | Tk research workbench, two-column calculator/inspector, scrollable detail view | Startup sizing already follows a 16:9 work-area fit and applies 16:9 aspect hints where supported. | Shared geometry helpers and contract tests; existing native layout remains intact. |
| SAM | Merge Control Room dashboard, sidebar, metrics, PR table, eligibility cards and audit area | The dashboard already had independent page/sidebar scroll regions and a desktop 16:9 frame, but capped it at 1706 × 960 logical px. | Frame cap raised to 2560 × 1440 logical px while retaining 16:9 and the tablet/mobile reflow fallback. |
| Kungen | Long-form product/site surface and documentation-oriented content | Content pages are not desktop workspaces; they should not be clipped to a fixed 16:9 document height. | Shared layout contract is available to interactive surfaces; document flow remains intrinsic-height. |
| Potreby | Combo Arena browser game; earlier X11 renderer in the v0.4.0 source tree | Browser game already used a 16:9 frame and internal scrolling, but stopped at 1600 × 900. The separate X11 renderer has 1280 × 720 logical draw coordinates. | Browser game frame now supports up to 2560 × 1440 logical px and loads the shared geometry stylesheet. The X11 renderer is explicitly not represented as 8K-native. |

## 3. Shared acceptance contract

The shared design-system/ui-resolution-layout-v2.json now distinguishes the 8K master from supporting test sizes:

- Canonical capture/regression: **7680 × 4320**, 16:9.
- Supporting wide/desktop captures: 3840 × 2160, 1920 × 1080, and 1366 × 768.
- Reflow checks: 768 × 1024 and 390 × 844.
- Runtime geometry remains in logical pixels. The 8K screen is not treated as 7680 logical CSS pixels; at high DPI, a 2560 × 1440 logical workspace can map to an 8K physical canvas.
- The 16:9 ratio is preferred for desktop workspaces, not forced on document pages, portrait/small screens, or layouts that would clip content.
- Dense data regions, tables, inspectors and dialogs must have bounded internal scroll areas. Primary page/document content must remain reachable.
- Interactive targets must remain at least 44 logical px; visual density must not shrink the hit target.
- Vector-first assets and real high-resolution masters are required. Upscaling a low-resolution bitmap is not accepted as added 8K detail.

The shared geometry CSS is opt-in for workspace frames and scroll/modal regions. It deliberately does not introduce a new product palette or apply overflow:hidden to every page.

## 4. Files changed

Every repository now carries the aligned 8K regression contract, an adaptive layout stylesheet, and tests/test_ui_layout_16x9_8k.py. The stylesheet is linked from each available Control Center entrypoint; Potreby uses its root Combo Arena entrypoint.

Additional targeted changes:

- Reaper/control-center/index.html: embedded application viewport is now explicitly 16:9.
- Reaper/frameworks/ui_layout_16x9_8k_v1.rpr: native Reaper contract for 16:9 geometry, maximum logical bounds, reflow, modal bounds, DPI scales, and hit-target size.
- Reaper/tests/ui_layout_16x9_8k_v1.rpr: deterministic Reaper contract tests.
- DAK/desktop-native/src/blackline_shell.cpp: initial window fit and Duck product-facing name.
- SAM/ui/index.html: 8K logical workspace cap, preserving scroll regions and mobile fallback.
- Potreby/Potreby_Combo_Arena.html: 8K logical workspace cap with internal overflow scrolling.

## 5. Required runtime review before claiming full completion

The following remain explicitly **NOT VERIFIED** in this source-only pass:

1. Pixel-level 7680 × 4320 screenshots of every primary/secondary window, settings screen, dialog, menu, tooltip, toast, notification, empty/error/loading state and inspector.
2. Per-monitor DPI transitions at 100%, 150%, 200% and 300%, including moving windows between displays.
3. Keyboard order, focus traps, screen-reader naming, 200% text zoom and all touch targets in the running applications.
4. Long-content and extreme-data tests in every table, file browser, log, editor, catalog, chart, canvas and inspector.
5. All application-specific UI frameworks and dependencies at runtime; adding a shared layout contract does not prove every surface has adopted it.
6. The Potreby X11 renderer's conversion from its 1280 × 720 logical coordinate system to high-resolution rendering. Its existing browser surface is now 8K-aware at the logical-layout level; the X11 renderer still requires a true scaled/vector render path and high-resolution asset review.

## 6. Release gate

Do not mark the portfolio as fully 8K verified until runtime captures and interaction checks exist for the canonical 8K canvas and each supporting viewport. A successful static contract test proves that the shared geometry contract is present and internally consistent; it does not replace human visual review or runtime evidence.

## 7. Physical 8K browser regression

All nine repositories now expose a Playwright-based Browser Visual Regression workflow: Reaper, Pytyliki, OPlague, VentuSample, Duck, Kaskad, SAM, Kungen and Potreby. Their scripts now include these viewport profiles:

- 1440×1000 desktop compatibility.
- 1920×1080 full-HD 16:9.
- 1366×768 compact 16:9.
- 768×1024 tablet reflow.
- 390×844 mobile.
- A dedicated physical 8K capture: **2560×1440 CSS viewport × deviceScaleFactor 3 = 7680×4320 PNG**.

The physical 8K capture is limited to the primary workspace route in each application to keep CI cost bounded. The script reads the saved PNG IHDR dimensions and fails unless the actual file is exactly 7680×4320. It records physical screenshot dimensions in the JSON report and compares baseline/candidate captures; the browser visual workflow timeout was raised to 45 minutes for this expanded matrix.

Potreby's new Browser Visual Regression workflow targets `/Potreby_Combo_Arena.html` directly and runs the same viewport matrix and exact PNG-dimension assertions. Its separate X11 renderer remains a distinct native-rendering task.

## 8. CI evidence and current verification boundary

All nine pull requests were opened as drafts and no branch was merged into `main`. The dedicated layout-contract workflows were added to all projects, and the test modules have `unittest.TestCase` adapters so repository CI can discover them through `python -m unittest`.

Two real checkout problems were found in available job logs:

- **Kungen:** the first layout-contract workflow tried to fetch GitHub's synthetic PR merge SHA as a remote ref and failed with `couldn't find remote ref`. The layout-contract and design-review workflows in the eight SHA-1 repositories were changed to check out `github.event.pull_request.head.sha` directly.
- **Potreby:** this repository uses SHA-256 Git object IDs. Its 64-character PR head SHA was interpreted by `actions/checkout` as a branch name, which produced a fetch of `refs/heads/<64-character-sha>` and failed. Its layout-contract and browser visual workflows were changed to use the actual PR branch names (`head.ref` and `base.ref`) instead.

After those changes, the latest Actions summaries still show failures. For most runs, GitHub's run API returned zero job records and no downloadable logs or artifacts. The latest Potreby runs likewise returned no job records after the branch-ref correction. Therefore, the checkout fixes are committed but their success is **not yet verified**, and the layout test suite itself cannot be reported as passed. Several Browser Visual Regression runs also show a run-level failure without accessible job details; no 8K screenshot artifact has been validated in this session.

The source, contracts, and workflow definitions are present on the review branches. The remaining gates are: obtain job-level logs for the latest runs, get the new `UI Layout Contract` jobs to execute and pass, generate the saved 7680×4320 PNG artifacts, review the image diffs, and complete the human inspection matrix before any PR is marked ready for review.
