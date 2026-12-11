# NEXT-10 — Repository GUI Shell Federation v1

## Known / Inferred / Unknown

**Known**
- Nine repositories are accessible: Reaper, Pytyliki, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO and SAM.
- Reaper already owns Studio semantic design contracts and C17 UI geometry.
- DAK owns its desktop and kernel integration; Pytyliki owns bounded native workstation mechanisms.
- OPlague is read-only device/package inspection; VentuSample is offline audio/DSP; Kaskad is mathematics-first; Ynifed owns decision context; MEMENTO owns local-first state; SAM owns merge governance.
- A semantic Reaper model is not a native pixel renderer. Product hosts still own presentation and effects.

**Inferred**
- The nine products can share semantic component, navigation, accessibility, keyboard and capability-admission contracts while retaining product-specific view models.
- A responsive pane solver in the existing C17 UI geometry leaf is a useful native-host primitive.

**Unknown**
- Which GUI toolkit/version is built and exercised in each repository's target release.
- Which desktop, input, accessibility and file-dialog services are available on every deployment target.
- Native pixel rendering and host event dispatch are not verified by this task.

## Ten-stage rolling forecast

| # | Outcome | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inventory all nine product owners, current shells and host boundaries | Required before shared API design | Repository trees and AGENTS/workstream contracts inspected | Missing owner policy; preserve local contracts | High | Verified |
| 2 | Define nine product profiles and shared component/shell vocabulary | Depends on stage 1 | Reaper source contains nine profiles, 28 controls and synchronized screen allow-lists | Avoid generic screens where product forbids them | High | Implemented; validation pending |
| 3 | Add semantic node tree and accessible-control contract | Depends on stage 2 | Positive/negative Reaper-native fixtures, including focus and allow-list parity | Model is not a renderer | High | Implemented; validation pending |
| 4 | Add fail-closed host action admission contract | Depends on stage 2 | Capability mismatch, forbidden effect and confirmation tests | Keep privileged effects outside Reaper policy | High | Implemented; validation pending |
| 5 | Add bounded responsive pane geometry to C17 leaf | Depends on shared shell regions | C17 fixtures cover wide/medium/narrow and invalid inputs | Collapse panes rather than clip primary content | High | Implemented; native test pending |
| 6 | Add product-specific view-model adapters in specialist repositories | Depends on stable shell vocabulary | Each adapter exports its product pages, view regions and action boundary | Preserve each repository's language/domain ownership | Medium | Predicted |
| 7 | Validate design tokens, responsive and keyboard parity | Depends on stages 3–6 | Contrast, hit target, focus-order and breakpoint checks | Host-specific metrics may differ | Medium | Predicted |
| 8 | Connect native renderers and accessibility trees | Requires each toolkit/host adapter | Host builds plus interactive event and accessibility tests | Toolkit/service availability unknown | Low | Predicted |
| 9 | Run cross-repository contract and security regression matrix | Requires adapters and host evidence | All nine local Reaper checks plus host tests | Repository-specific CI may be unavailable | Medium | Predicted |
| 10 | Publish integration notes and close host-specific gaps | Requires reviewed PRs and fresh evidence | Reproducible test records, host maturity table and rollback notes | Do not claim untested pixels or system services | Medium | Predicted |

## Executed stage

Stage 1 is verified. Stage 2 begins with the repository_gui_shell.rpr module. Stages 3–5 are the first implementation/verification gates. The ten-stage plan is a forecast, not evidence of future completion.
