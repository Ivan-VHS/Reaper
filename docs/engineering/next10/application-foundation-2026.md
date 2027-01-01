# Application Foundation 2026 — NEXT-10 forecast

**Task:** Apply the 2026 application baseline across the nine accessible Ivan-VHS repositories without breaking product ownership or offline/safety boundaries.  
**Coordinator:** Reaper  
**Branch:** `feat/application-foundation-2026-12-10`  
**Snapshot date:** 2026-12-10

## Known / Inferred / Unknown

- **Known:** Nine target repositories are accessible; Reaper owns cross-project policy; Pytyliki owns native mechanisms; DAK owns OS integration; specialist repositories retain their declared domain boundaries. Reaper already has strict records, audit, a bounded backend and local execution trace.
- **Inferred:** Common policy contracts should be authored once and adapted by owners rather than copying a generic server stack into each repository.
- **Unknown:** Which GitHub Actions runs will pass; which target-specific secure credential, TEE, sandbox, accelerator, and telemetry providers are available on supported hosts; whether every profile path already exists on each branch.

## Ten-stage horizon

| # | Stage / outcome | Reason and dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define portfolio contract, profile schema and ownership map | Required before per-repository changes | Versioned JSON contract and profile schema; nine owners mapped | Avoid implying every app needs cloud infrastructure; keep not-applicable state | High | Verified — Reaper docs/schema/catalog authored |
| 2 | Implement native identity/admission and safety primitives | First executable vertical in Reaper | C17 ABI for user/agent/service, owner binding, ABAC/ReBAC/JIT, trusted-region condition, verified human approval, resource budgets, rate limiter and circuit breaker; positive/negative/boundary tests | Host-verification flags are not cryptographic verification; state the boundary | High | Implemented on branch; CI pending |
| 3 | Integrate native build/test/install and docs | New source must be built and tested | CMake target, CTest, installed header/library, docs index | Existing build layout is large; make narrow insertions only | High | Implemented on branch; CI pending |
| 4 | Publish owner-specific adoption profiles across nine repositories | “Everywhere” must be precise and scope-aware | Every profile conforms to schema and lists implemented/partial/pending/host-required/planned/not-applicable | Missing repository evidence; prefer planned or host-required to inflated claims | High | Ready |
| 5 | Add durable idempotency and single-use approval transactions | Required before side-effecting agent/payment/webhook actions | Duplicate/replay tests, transaction atomicity, key binding to request digest | No shared DB backend; owner repositories implement local transaction semantics | Medium | Predicted |
| 6 | Add MCP tool manifests, context provenance and prompt-injection policy | Agent access needs explicit tool and data boundaries | Deny-by-default tool scopes, taint/source labels, injection corpus, HITL integration | Prompt filtering alone is insufficient; pair with tool authorization | Medium | Predicted |
| 7 | Add offline sync/conflict contracts by domain | Local-first differs across MEMENTO and other apps | Deterministic replay and conflict fixtures; no generic CRDT claim | Avoid applying CRDT where not useful; keep outbox semantics explicit | Medium | Predicted |
| 8 | Add host adapters for credential providers, sandbox/TEE and accelerator metering | Hardware/platform-specific | Integration tests on named target/provider; revocation and recovery tests | Host facilities may be unavailable; expose explicit unsupported state | Low | Predicted |
| 9 | Add operations envelopes: trace/span propagation, SLOs, config/secret lifecycle, readiness and progressive rollout | Production operations need real collectors and runtime owners | End-to-end trace, SLO scenario and rollback drills; secret values never logged | No common production collector/deployment platform yet | Medium | Predicted |
| 10 | Complete portfolio conformance and release review | Only after owner PRs integrate | Nine reviewed PRs, relevant CI green, schema/profile validation, threat model and rollback notes | Independent human approvals remain required; do not merge or deploy automatically | Medium | Predicted |

## Execution notes

- This forecast is a rolling horizon. Update each status only with direct source or workflow evidence.
- No profile is proof of a runtime capability. Host-dependent facilities require a named provider and target-specific conformance.
- Branch pushes triggered repository workflows. Latest Reaper runs were queued at the time of this snapshot; other repositories' latest workflow runs were also queued. Profiles were fetched back from all nine branches and passed structural, capability-ID pattern and no-duplicate preflight checks.
- Pull-request creation through the GitHub connector returned an internal error; no PR is claimed as created. The nine feature branches remain reviewable, and no changes were written directly to `main`.
- Never use force-push, bypass review, or auto-merge as a shortcut for this work.
