# NEXT-10 — Per-application Folder Command Deck contracts

**Task:** give each Reaper application folder a consistent, app-specific operator workbench contract without pretending that the current foundation sources are native desktop applications.

## Known / Inferred / Unknown

- **Known:** six application folders are documented as foundations; Studio Experience and VHS Foundry have separate contracts. Each folder owns domain, entry-point and source-level check files.
- **Known:** the README explicitly says the Reaper parser/runtime has not yet executed the current smoke scenarios and that native DAK GUI, persistence and host adapters remain pending.
- **Inferred:** a common three-region command deck can unify future native UI delivery while preserving each app's domain boundaries.
- **Unknown:** final native widget toolkit, persisted state adapter and runtime event transport; these remain host-contract decisions.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inventory every application folder and contract | Avoid applying docs to non-app packages | Eight owned application folders and current source files listed | Older legacy folder lacks a current contract | High | Verified |
| 2 | Define shared three-region layout and state vocabulary | Establish consistent operator navigation | Capability Index, Context Workbench, Live State/Schema/Log | Keep as specification, not UI claim | High | Ready |
| 3 | Write app-specific capability decks for six product foundations | Reflect actual exported domain functions | Exact current functions and explicit non-capabilities | Source smoke files are not executed | High | Predicted |
| 4 | Write Studio Experience deck | Reflect semantic UI constructor catalog | Constructor catalogue and evidence gates linked | No native render claim | High | Predicted |
| 5 | Write VHS Foundry deck | Reflect inspect/admission workflows | Adapter/provenance/runtime capability status shown | Sandbox qualification is pending | High | Predicted |
| 6 | Add navigation from applications catalogue | Discover decks without searching | README table links all eight docs | Preserve existing six-product table semantics | High | Predicted |
| 7 | Specify fail-closed operator actions and evidence states | Prevent UI from implying host rights | No ambient I/O; explicit request preview and user consent | Avoid undocumented capabilities | High | Predicted |
| 8 | Check all links and app identifiers | Prevent stale navigation | Every link resolves to one folder document | None | High | Predicted |
| 9 | Review wording against each app contract | Prevent maturity overclaims | Foundation/specification-only labels remain exact | None | High | Predicted |
| 10 | Review PR diff and docs checks | Delivery gate | Docs-only focused diff; no runtime/API edits | Existing Reaper CI queue may delay result | High | Predicted |

## Invariants

- Each app gets a three-region command deck: left Capability Index, center Context Workbench, right Live State / Schema / Execution Log.
- The deck is a UI/interaction specification; no native rendering, persistence or runtime execution is claimed.
- Every capability is marked as implemented in the current deterministic domain, source-level check only, pending host adapter, or unavailable.
- No ambient filesystem, network, process, driver, hardware or privilege access is introduced.
- Keep existing application source, APIs, maturity labels and safety contracts unchanged.
