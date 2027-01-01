# Repository audit baseline — Reaper

- Snapshot: 2026-12-13 (UTC)
- Base branch: `main`
- Git tree SHA: `652bd04023c02c685c9e96b8d858abae961e4d75`
- Inventory: `2536` tracked files, 297 directories, 2833 total tree entries.
- Project profile: Reaper language/compiler: grammar, parser/AST, semantics/types, IR, backend/runtime, CLI, LSP and Studio.

## Scope and interpretation

This change records the first evidence-backed inventory pass. The CSV lists every tracked file in the captured `main` tree. Owner area and file role are provisional, inferred from path and extension; they are not confirmed code ownership. Lifecycle status deliberately remains `REVIEW_REQUIRED`, component relationships `UNMAPPED`, and risk `UNASSESSED` until code, imports, build graph, workflows, references and runtime use are inspected. A tracked file is not automatically an active implementation.

## Governance and release gate

- Existing repository-order playbook PR: [#837](https://github.com/Ivan-VHS/Reaper/pull/837).
- Main ruleset: Active main ruleset only blocks deletion; stricter PR/status-check ruleset exists but is disabled.
- Checks snapshot: The playbook PR currently has no check runs reported by the API; the latest main Merge Conveyor run was observed failing in the prior snapshot.
- Do not merge or tag a release while required checks are missing, failing, or not mapped to the repository's actual critical paths.

## Ten-stage execution ledger

| Stage | Initial state | Evidence needed to close |
|---|---|---|
| I. Protect main | PARTIAL / BLOCKED | Active PR requirement, required checks, bypass policy and admin-enforced rules verified |
| II. Inventory | STRUCTURAL PASS; SEMANTIC REVIEW OPEN | Confirm owner, purpose, lifecycle and dependency references for every file |
| III. Canonical docs | OPEN | Approved source-of-truth map with superseded links |
| IV. Implementation consolidation | OPEN | Call/import/build graph review; duplicate-equivalence tests; migration receipts |
| V. Architecture | OPEN | Reviewed subsystem boundaries, public contracts and dependency directions |
| VI. Documentation | OPEN | README/spec/build/security/release/translation parity checks |
| VII. CI | BLOCKED BY FAILURES OR MISSING EVIDENCE | All critical build, test, static-analysis and packaging gates green |
| VIII. Security/IP | OPEN | Dependency, license, secret-history, input-boundary and third-party review evidence |
| IX. Technical debt | OPEN | Evidence-backed P0–P3 register, owners and acceptance criteria |
| X. Release | BLOCKED | Independent review, required checks, clean merge, tag and reproducible artifact verification |

## Required next actions

1. Replace inferred owner areas with named subsystem owners; map imports, API/ABI, data formats, workflows and documentation references.
2. Select one canonical document for each subsystem; mark older material as superseded only after verifying inbound references.
3. Record each duplicate or conflict with exact file paths and proof; no file deletion or implementation merge based only on similar names.
4. Create focused remediation PRs for confirmed defects. Keep this inventory as a dated snapshot and regenerate it when the tree changes.
5. Close the release gate only after the evidence above is attached to the PR or issue.


## Remediation tickets (deep CI inspection)

- P1: [#840 — verified mainline merge automation shell syntax](https://github.com/Ivan-VHS/Reaper/issues/840). The current main Merge Conveyor run stopped at `.github/auto-merge-omega.sh:150` with a Bash syntax error near `}`. Add a syntax gate and rerun the workflow before treating the merge automation as healthy.


## Main-branch protection remediation

- P1: [#842 — enforce default-branch review and required CI protection](https://github.com/Ivan-VHS/Reaper/issues/842). This issue is an administrator action; branch protection/ruleset writes are not available through the connected GitHub integration in this session.


## Security disclosure

The existing `SECURITY.md` defines the Beelzebul scanner. This branch adds a distinct private vulnerability reporting and coordinated-disclosure section while preserving the scanner policy. It does not invent a contact address or response-time SLA.


## Technical debt register

See [`DEBT_REGISTER.md`](DEBT_REGISTER.md) for confirmed P1 blockers, P2 follow-up work and the evidence boundary for P0/P3 classification.
