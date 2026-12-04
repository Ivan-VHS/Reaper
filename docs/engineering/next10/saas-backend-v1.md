# NEXT-10 — SaaS backend control-plane v1

## Outcome

Deliver a deterministic, tenant-scoped Reaper policy layer and versioned contract. Preserve Reaper's local toolchain boundary; do not claim a public hosted service.

## Ten-stage forecast

| Stage | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect RForge SaaS pair and backend standard | Pestilence/Malady sources and backend engineering standard reviewed | Existing scope is local-first | High | Verified |
| 2 | Define tenant, membership, session and resource records | Stable fields, explicit generations and fail-closed states | Additive v1 contract | High | Verified |
| 3 | Implement role and tenant access decisions | Positive and cross-tenant negative fixtures | Policy is not native enforcement | High | In progress |
| 4 | Implement plan quotas and rate admission | Boundary, overcommit and malformed-input fixtures | Starter limits are not billing promises | High | In progress |
| 5 | Implement job lifecycle and idempotency | Fingerprint scope, expiry, pending/replay and generation tests | Storage is adapter responsibility | High | In progress |
| 6 | Implement audit and export decisions | Sequence-gap, provenance and consent fixtures | No cryptographic signer implied | High | In progress |
| 7 | Publish machine-readable schema and RForge import surface | Schema validation and import smoke | Reference runtime only | Medium | Ready |
| 8 | Add per-product backend adapters | Each adapter preserves its domain constraints | Downstream Reaper pin may lag | Medium | Ready |
| 9 | Run source, regression and cross-product workflows | Green workflow runs and inspectable diffs | CI may expose syntax gaps | Medium | Predicted |
| 10 | Review, document maturity and prepare merge sequence | Exact CI evidence; no cloud-readiness overclaim | Hosted transport requires separate design | High | Predicted |

## Known / inferred / unknown

Known: RForge has Pestilence and Malady SaaS policy modules; Reaper's current backend API is loopback-local; backend standard forbids adding a network service without product requirement and review.

Inferred: a reusable tenant/role/quota/job policy contract can be shared across products without turning each product into a hosted service.

Unknown: identity provider, public transport, data residency, tenant database, billing provider, key management, deployment topology and operational SLOs. These are outside this policy-layer change.
