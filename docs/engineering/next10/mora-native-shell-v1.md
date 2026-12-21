# NEXT-10 — Mora Native Shell / Reaper

**Task:** Make Reaper Studio the reference three-zone native shell and publish the shared layout contract.

## Known / Inferred / Unknown

- **Known:** Reaper Studio is Tkinter-based; the existing editor, project tree, output notebook and status bar already work.
- **Known:** Reaper owns general application policy and orchestration; native system mechanisms remain with Pytyliki.
- **Inferred:** Navigation, workspace and inspector can be composed without changing language/runtime semantics.
- **Unknown:** Visual behavior on all DPI/font combinations until a Windows/Linux/macOS desktop run is captured.

## Rolling NEXT-10

| # | Outcome / gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect current UI, app entrypoint, workstream map and tests | Preserve existing controls and editor behavior | High | Verified |
| 2 | Add versioned Mora shell layout contract | Keep local-only / explicit-action policy | High | Verified |
| 3 | Add strict layout loader and validation tests | Fail closed on malformed dimensions or policy | High | Verified |
| 4 | Compose navigation, workspace and inspector in Tk | Existing panes and keyboard actions must remain available | High | In progress |
| 5 | Bind inspector values to active file, project and cursor | Keep values derived from live UI state | High | Ready |
| 6 | Align the brand strip with shared black/gold/white shell tokens | Keep syntax and status hues independent | High | Ready |
| 7 | Run focused Python tests and style checks | GUI screenshot requires an actual desktop session | Medium | Ready |
| 8 | Check existing editor, debugger, project and menu tests | Fix regressions without broad refactor | Medium | Ready |
| 9 | Review manifest/theme integration and document native/host boundary | Do not imply manifest auto-launch | High | Ready |
| 10 | Review diff and open PR | Do not merge before CI / review | High | Ready |

## Implementation evidence

Initial inspection confirmed the live editor entrypoint is `reaper/desktop.py`. The implementation keeps its Tk widgets, parser/runtime calls and debugger workflow intact while adding the right-side inspector and navigation quick actions.
