# Native Shell UX 2027 — NEXT-10

## Outcome
Make the existing Reaper Studio editor shell faster to scan and operate without changing Reaper language semantics, compiler/runtime dispatch, public commands, or debugger behavior.

## Known / Inferred / Unknown
- **Known:** The active editor is the existing Tk workbench in `reaper/desktop.py`; the toolbar contained a large set of peers; command palette already existed; its ergonomics tests are Python-based.
- **Inferred:** A small primary toolbar plus a keyboard-accessible secondary command menu reduces visual competition while preserving expert access.
- **Unknown:** Actual menu layout varies with platform theme/font metrics; GUI rendering and keyboard interaction still need runtime verification on supported desktop hosts.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm active shell and command handlers | Prevent changes to superseded UI or language service | Source and handler inventory | Existing commands must remain reachable | High | Complete |
| 2 | Define primary vs secondary command groups | Toolbar density was the concrete usability defect | Two disjoint command groups cover all original commands | No command may be silently removed | High | Complete |
| 3 | Implement compact toolbar and More menu | Depends on stable command dispatch | Six primary actions; all other commands in More menu | Native menu rendering needs runtime check | High | Implemented |
| 4 | Improve keyboard entry to command palette | Existing Ctrl+K flow is authoritative | Ctrl+Shift+P aliases existing command palette | Avoid duplicate event handling | High | Implemented |
| 5 | Improve visible focus affordance | Supports keyboard navigation | Focus border/color configured in ttk styles | Platform theme may partially override styles | Medium | Implemented |
| 6 | Test toolbar groups and native target-size geometry | Prove all UI actions remain reachable and the shared C geometry API honors minimum hit targets | Python tests assert all 15 commands; C tests assert minimum edge and invalid-input behavior | GUI tests may need a display backend; C host dimensions are logical units | High | Added; execution pending |
| 7 | Run editor ergonomics tests | Verify Python changes | CI test result | Environment dependency / Tk display | Medium | Ready for CI |
| 8 | Launch on supported desktop hosts | Validate rendering, menu and keyboard paths | Manual smoke test with menu traversal and focus | Requires interactive desktop runner | Medium | Pending |
| 9 | Review editor workflow and localization | Ensure labels fit and remain comprehensible | No clipped controls or lost actions | Platform label widths may vary | Medium | Pending |
| 10 | Resolve review/CI findings and close task | Delivery gate | Green CI and resolved review | Keep changes scoped to UI | Medium | Pending |
