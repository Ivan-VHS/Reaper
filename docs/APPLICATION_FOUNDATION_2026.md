# Application Foundation 2026

**Contract family:** \`vhs.application-foundation\`  
**Profile schema:** \`vhs.application-foundation-profile.v1\`  
**Native reference ABI:** \`REAPER_APPLICATION_FOUNDATION_ABI_VERSION = 1\`  
**Coordinator:** Reaper  
**Adoption model:** owner-specific, local-first, fail-closed

## Purpose

This document turns the 2026 application baseline into repository-owned, testable contracts. It is not a claim that every project must become a cloud application. Each product keeps its domain and execution model; only applicable controls are adopted.

Every project profile separates existing evidence, partial support, host requirements, planned work and capabilities that do not belong to that product. A profile is an adoption record, not proof that a remote service, security provider or platform adapter is installed.

## Shared native admission layer

The first native slice is in:

- \`include/reaper/application_foundation.h\`
- \`src/application_foundation.c\`
- \`tests/test_application_foundation.c\`

It provides five bounded mechanisms:

1. **Human and machine principal admission.** A principal distinguishes a user, AI agent and service identity. Machine identities must bind to an owner and use a bounded token lifetime. A host must set \`host_verified\` only after verifying the actual credential.
2. **ABAC/ReBAC/JIT policy evaluation.** Rules bind an exact resource type, resource ID and action; tenant, role, relation, risk and elevated-grant expiry are checked together. Wildcard rules are deliberately excluded from v1.
3. **Human approval validation.** Critical actions can require a separate human approver, exact action/resource binding, expiry and an unconsumed approval. The host must atomically consume the approval with the protected mutation.
4. **AI/compute budgets.** Token, CPU-time and accelerator-time charges are reserved together or not at all.
5. **Resilience controls.** A caller-owned token bucket implements bounded rate limiting; a circuit breaker implements closed/open/half-open transitions and a single half-open probe.

The native API evaluates already verified claims and caller-supplied state. It does **not** issue passkeys, verify signatures, mint/revoke credentials, persist budget ledgers, coordinate threads, send network requests, perform payments, or execute agent tools. Hosts must supply secure identity providers, durable stores, locks and actual isolation.

## Capability map

| Catalog area | Shared contract | Product integration required |
|---|---|---|
| Passkeys / WebAuthn | Verified human principal input | Platform authenticator, challenge storage, origin/RP validation and recovery |
| NHI / AI agents | Owner-bound principal and bounded expiry | Workload identity provider, signing keys, revocation and service-account inventory |
| ABAC / ReBAC / JIT | Exact policy evaluation and relation input | Trusted relationship resolver, policy store and grant lifecycle |
| Sandboxes / MicroVM / TEE | Explicit host boundary | OS hypervisor, namespace/seccomp or TEE backend; never implied by this library |
| MCP / tool contracts | Host-owned admission boundary | Versioned MCP server/client transport and per-tool manifests |
| Context and prompt injection | Data/instruction boundary policy | Source attribution, taint labels, prompt isolation, output filtering and tool allow-lists |
| HITL | Human approval record validation | UI, authenticated approver, durable single-use consumption and audit |
| AI cost / compute budgets | Atomic in-memory reservation primitive | Durable per-tenant/per-agent ledger and actual GPU/NPU metering |
| Local inference | Budget and policy input | Model runtime, device capability probing and local data governance |
| Local-first / offline | Product-specific profile | Local persistence, outbox and sync adapter |
| CRDT / OT | No generic merger is asserted | Domain-specific conflict model, deterministic replay and conformance tests |
| Idempotency | Required mutation contract | Durable key store, request digest and transactional result replay |
| Audit history | Existing Reaper audit log remains separate | Durable append, retention, export and tamper/key management |
| Edge / network | Rate limit and circuit-breaker primitives | Real edge provider, transport, deadlines, TLS and deployment topology |
| Progressive delivery | Versioned policy input | Feature-flag store, cohort assignment, canary health gate and rollback |
| OpenTelemetry / SLO | Bounded local execution trace remains available | Trace/span envelope, exporters, collector, sampling and product SLOs |
| Secrets / configuration | No secrets in the native API | Host secret manager, rotation, versioned config and reload safety |
| Accessibility / i18n | Existing locale-tag support remains available | UI-specific keyboard, screen-reader, contrast, RTL and pluralization tests |
| API / webhook / supply chain | Contract/version boundaries | Signed webhook delivery, retry ledger, SBOM, artifact provenance and dependency policy |

## Security invariants

- Deny by default. Missing identity, policy, relation, approval, budget or host evidence is not an allow.
- Never confuse an identity claim with credential verification.
- Agents and services have an accountable human owner; delegated actions must name that owner.
- Every machine token and JIT grant is short-lived and scoped to the exact task/resource.
- Financial, irreversible and external actions require a human approval path; the host consumes approval exactly once with the mutation.
- No agent receives ambient filesystem, shell, network, secret, device or repository-write access.
- Retrying a mutation requires a durable idempotency key; retrying an unsafe action without one is forbidden.
- Telemetry is local or disabled by default and excludes secrets, tokens and unnecessary personal/device identifiers.
- Hashes, audit chains, signatures and trusted timestamps are distinct evidence types.
- The native token bucket and circuit breaker are caller-owned structures; callers must serialize access.

## Repository ownership and adoption

| Repository | Role in the foundation |
|---|---|
| Pytyliki | Bounded native mechanisms, host supervision and resource metering |
| Reaper | Canonical general application policy, access rules and cross-project orchestration |
| DAK | OS identity/session integration, process sandboxing, syscall/device capabilities and secure local services |
| OPlague | Read-only device/package evidence and bounded untrusted-input inspection |
| VentuSample | Offline audio workflow, deterministic rendering and local session budgets |
| MEMENTO | Local-first state, outbox semantics, lifecycle and conflict policy |
| Ynifed | Decision provenance, audit chain, durable approvals and portfolio evidence |
| SAM | GitHub machine identity, human review gates, idempotent merge attempts and automation audit |
| Kaskad | Research integrity and reproducible computation only; general app authentication/network features are out of scope |

Each repository carries a machine-readable profile at \`application-foundation/2026/profile.v1.json\`. Reaper owns this contract and schema; domain repositories own their local adapters. No repository is allowed to claim a host capability merely because the contract is present.

## Delivery sequence

1. **Foundation contracts and native admission slice** — implemented in this branch; CI and independent review pending.
2. **Host identity adapters** — WebAuthn/passkeys, NHI signing/rotation and owner binding.
3. **Durable action safety** — single-use approvals, idempotency ledger, append-only event retention and export.
4. **AI execution boundary** — MCP tool manifest, context provenance/taint, prompt-injection gates and sandbox policy.
5. **Local-first data plane** — offline queues, domain-specific conflict resolution and versioned sync.
6. **Network resilience** — deadlines, backoff+jitter, circuit breakers, bulkheads, transport-level rate limits and safe shutdown.
7. **Operations** — OpenTelemetry propagation, SLOs, config/secret rotation, health/readiness and progressive delivery.
8. **Client readiness** — accessibility, locale coverage, API compatibility, webhooks, SBOM and artifact verification.
9. **Repository integration** — consume the contracts from each owner repository without moving domain code.
10. **Release evidence** — native tests, host adapter conformance, threat model, dependency attestations, rollout and rollback evidence.

## Maturity language

- **Implemented:** source exists and relevant tests pass on a named revision.
- **Partial:** a bounded subset exists; missing host or product integrations are listed.
- **Host required:** the capability depends on a platform/provider boundary outside this portable library.
- **Planned:** no implementation evidence yet.
- **Not applicable:** the capability conflicts with the product's declared scope.

Do not upgrade a status without source and verification evidence.
