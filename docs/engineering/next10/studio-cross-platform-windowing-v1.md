# Reaper Studio cross-platform windowing — NEXT-10

**Task:** studio-cross-platform-windowing-v1  
**Outcome:** Keep the existing Tkinter IDE and make popup geometry, DPI policy, focus restoration and keyboard interaction predictable on Windows, macOS and Linux.

## Known / Inferred / Unknown

- **Known:** Reaper Studio is a Python/Tkinter desktop IDE. reaper/ui_theme.py requests per-monitor DPI awareness on Windows before creating Tk. The native C17 reaper_ui_extent library already owns reusable geometry primitives.
- **Inferred:** Tk's virtual-root coordinates are the least invasive shared desktop coordinate contract for this stage.
- **Unknown:** Native behavior of virtual-root bounds and DPI reporting varies by Tk build/window manager; verify on real Windows, macOS and Linux hosts before claiming platform qualification.

## Rolling stages

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect Studio windowing, theme/DPI and C extent contracts | Required before edits | Source and tests inspected | None | High | Verified |
| 2 | Add C17 popup placement primitive | Existing C extent library | Native tests cover flip, clamp, negative origins and invalid inputs | Preserve output on failure | High | Implemented; CI pending |
| 3 | Add pure Python geometry and Tk placement helpers | Existing Tk desktop | Unit tests cover same boundaries | Tk coordinate variation | High | Implemented; CI pending |
| 4 | Integrate popup placement and focus cleanup into command palette; add keyboard-first Ctrl+Space completion | Existing Toplevel and LanguageService | Popup geometry, arrow/Enter/Tab/Escape routing, editor focus restoration and fresh document snapshots | Tk WM-specific focus behavior; no headless UI smoke test | High | Implemented; CI pending |
| 5 | Add regression tests for lifecycle/placement contracts and stale completion snapshots | Geometry and LanguageService | Python and C regression suites pass | Display server absent in CI | High | Implemented; CI pending |
| 6 | Verify CMake native UI extent target | Existing target | reaper-ui-extent-tests passes | Compiler/toolchain availability | Medium | Predicted |
| 7 | Verify Python desktop tests and package import | Existing pytest suite | Targeted tests pass | Optional desktop dependencies | High | Predicted |
| 8 | Document platform boundary and DPI ownership | Implementation evidence | IDE guide matches code | No real-device claims | High | Implemented |
| 9 | Review diff and task manifest | Repository policy | Focused diff, schema-valid manifest | Branch protections | High | Implemented |
| 10 | Open reviewable PR and record CI boundary | All prior gates | PR #765 exists; CI and review remain pending | CI/permission limits | Medium | In progress |

## Scope boundary

This stage does not replace Tkinter with Win32/SWELL, does not introduce a second UI toolkit, and does not claim physical-monitor work-area/DPI qualification beyond what Tk exposes. Compiler/runtime semantics, LSP/DAP protocols and execution threading remain unchanged.
