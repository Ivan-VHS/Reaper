# Reaper Application Shell v1 — NEXT-10 forecast

**Task:** shared Studio chrome plus repository-specific Reaper shell contracts  
**Coordinator:** Reaper  
**Status:** initial implementation opened for review; host rendering integration remains gated by each repository's current UI architecture.

| # | Stage / outcome | Dependency and acceptance gate | Confidence | Status |
|---|---|---|---|---|
| 1 | Inventory each repository's UI host and ownership rules | Repository agreements, language profiles, host source and CI reviewed | High | Verified |
| 2 | Define shared shell primitives and fail-closed interaction policy | studio/shell_chrome.rpr and executable fixture | High | In progress |
| 3 | Add accessible physical hit-target geometry to the C17 UI extent library | Header/source/test updated; native CTest target already owns the module | High | In progress |
| 4 | Add product-specific Reaper shell contracts for Pytyliki, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO and SAM | Each module has page, capability, action and domain-boundary rules with a companion fixture | Medium | In progress |
| 5 | Connect Reaper fixtures to the owning repositories' CI | Each host pins a known Reaper runtime; fixture executes, not only parses | Medium | Predicted |
| 6 | Add renderer adapters to existing Qt, Slint, Tk and DAK web/native hosts | Adapter consumes Reaper-approved view state without duplicating domain logic | Medium | Predicted |
| 7 | Verify accessibility and adaptive geometry on narrow, scaled and reduced-motion profiles | C unit tests plus host screenshot/layout checks | Medium | Predicted |
| 8 | Verify local-only, read-only, confirmation and least-privilege guarantees | Negative tests for each forbidden or external side effect | High | Predicted |
| 9 | Run repository-specific desktop builds and cross-repository contract checks | CI green; no claims of kernel/session support from host previews | Medium | Predicted |
| 10 | Merge reviewed changes and publish one compatibility matrix | Maintainer approval, required checks and explicit merge decision | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** repositories have different UI hosts and domains; Reaper's C17 reaper_ui_extent library already has a CTest target; MEMENTO pins a Reaper runtime in CI; DAK has a separate host desktop and experimental OS/kernel.
- **Inferred:** new .rpr contracts can serve as policy adapters for existing renderers without replacing native host frameworks.
- **Unknown:** no evidence yet shows every host currently loads Reaper shell contracts at runtime. Native UI integration and visual parity remain separate acceptance gates.

## Non-goals

- No claim that Reaper runtime itself renders Qt, Slint, Tk or browser windows.
- No driver/device mutation in OPlague or generic host tuning in Pytyliki.
- No real-time audio hosting in VentuSample.
- No equation of Kaskad computation with formal proof.
- No implicit network sync in Ynifed or MEMENTO.
- No immediate merge, force-push or review/CI bypass in SAM.
- No claim that DAK host desktop is its kernel compositor.
