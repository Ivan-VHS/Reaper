# 13-Repository Reaper Portfolio Gateway Implementation Plan

> **For agentic workers:** Execute the tasks in order on `feat/reaper-portfolio-federation-2027-01-01`. Every task is a reviewable vertical slice.

**Goal:** Establish Reaper as the single fail-closed ingress for all 13 currently accessible repositories and add reciprocal Reaper gateway contracts in each of the 12 peer repositories.

**Architecture:** Reaper owns a versioned portfolio gateway, capability catalogue, request admission, resource-budget checks and deterministic operation plans. Each peer owns a reciprocal local gateway profile and local conformance test; domain engines, data and privileged host adapters remain peer-owned. Plan-only and provider-required operations are never reported as executed.

**Tech Stack:** Reaper `.rpr`, JSON work-order records, each repository's existing native stack and GitHub Actions.

**Spec:** `docs/REAPER_PORTFOLIO_GATEWAY_V1.md`

## Global Constraints

- Inventory source: GitHub's live list of 13 accessible Ivan-VHS repositories, observed 2027-01-01.
- Branch: `feat/reaper-portfolio-federation-2027-01-01` in each repository; do not commit to `main`.
- Preserve one domain owner per capability and each repository's local API/ABI, language, licenses, native host and security boundaries.
- Do not copy peer implementation code into Reaper or create generic no-op adapters.
- Reaper plans are not execution receipts; native execution and provider mutations require explicit verified adapters.
- Never claim a test, build, runtime, self-host or privileged operation passed unless it was actually run.
- Update Reaper's `portfolio-work-order.json` and every peer's `.portfolio/task.json`.

## Review Focus

- Unknown repository or operation IDs must be rejected with stable errors.
- A missing capability grant must never become an implicit host permission.
- Negative, oversized or inconsistent payload/resource budgets must fail closed.
- A plan-only or provider-owned operation must not be reported as executed.
- A stale/missing peer adapter must be surfaced as unavailable rather than silently bypassed.

---

### Task 1: Reaper canonical ingress and admission

**Files:**
- Create: `backend/portfolio_gateway.v1.rpr`
- Create: `tests/portfolio_gateway.v1.rpr`
- Create: `docs/REAPER_PORTFOLIO_GATEWAY_V1.md`
- Create: `docs/superpowers/plans/2027-01-01-reaper-portfolio-gateway.md`

**Interfaces:**
- Produces `repository_catalog_v1()`, `operation_catalog_v1()`, `find_repository_v1(identifier)`, `find_operation_v1(repository_id, operation_id)`, `validate_portfolio_v1()` and `plan_operation_v1(repository_id, operation_id, granted_capabilities, payload_bytes, budget_bytes)`.
- Planning returns `[true, "plan_only", descriptor]`; it never invokes a peer.
- Stable errors: `PF-E0001` invalid portfolio, `PF-E0101` unknown repository, `PF-E0102` unknown operation, `PF-E0103` invalid budget, `PF-E0104` payload exceeds budget, `PF-E0105` capability denied.

- [ ] Add positive, negative, duplicate-ID and boundary cases in `tests/portfolio_gateway.v1.rpr` before the implementation.
- [ ] Verify the test against the supported Reaper reference runtime; record the exact command and output. If no runtime is available, leave the gate pending.
- [ ] Implement the smallest catalogue, validator and plan function that satisfy the fixture.
- [ ] Run the focused fixture and relevant Reaper suite; do not promote a route on catalogue presence alone.

### Task 2: Reciprocal peer gateway contracts

**Files:** For each of the 12 peers, create `src/reaper/portfolio_gateway_v1.rpr` and `src/reaper/tests/portfolio_gateway_v1_tests.rpr`.

**Interfaces:**
- Each peer exports `portfolio_gateway_profile_v1()`, `portfolio_gateway_operations_v1()`, `validate_portfolio_gateway_v1()` and `operation_is_registered_v1(operation_id)`.
- The profile records the exact repository identity, Reaper ingress contract, local authority, maturity, native boundaries and domain-specific operation IDs.
- Peer tests verify repository identity, stable operation IDs, unique entries, denied effects and explicit non-claims.

- [ ] Write the peer test first.
- [ ] Add the peer-specific profile, mapping only real source/contract surfaces already present in that repository.
- [ ] Verify that a Reaper plan cannot execute a local native/provider operation without its own adapter and explicit grant.
- [ ] Record test execution evidence separately for each peer.

### Task 3: Portfolio work order and CI reconciliation

**Files:**
- Update: Reaper `portfolio-work-order.json` and `.portfolio/task.json`.
- Create/update: `.portfolio/task.json` in all 12 peer repositories.
- Add or update: a Reaper portfolio CI check that validates the 13-row work order and the reciprocal peer contract records.

**Interfaces:**
- All 13 rows contain role, concrete deliverables, branch, verification state and evidence.
- No row may be omitted or labelled not applicable.
- A pending runtime/build result remains pending, not passed.

- [ ] Verify every repository branch exists.
- [ ] Validate JSON syntax and required 13-repository membership.
- [ ] Create focused draft PRs; let required CI execute and preserve its result.
- [ ] Keep all PRs unmerged until their local checks, cross-repo checks and required reviews pass.

### Task 4: Native execution promotion backlog

**Deliverable:** Per-operation promotion ledger in Reaper, ordered by dependency and risk.

- [ ] Mark each operation as reference contract, native-adapter-required, provider-owned, contract-only or documentation-only.
- [ ] Promote only the operations with verified process/IPC/ABI adapters, resource limits, cancellation and receipts.
- [ ] Keep provider-owned GitHub, OS/device, DSP, rendering and game-engine execution behind peer-authorized adapters.

## Completion Contract

The v1 contract slice is complete only when all 13 repositories contain their contribution and task record, focused Reaper and peer tests pass, the portfolio work order validates, and CI evidence is attached. Full runtime federation remains incomplete until each native/provider operation is separately promoted with integration evidence.
