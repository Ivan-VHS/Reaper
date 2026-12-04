# RForge SaaS Backend Control Plane v1

**Contract:** rforge.saas-control-plane.v1  
**Implementation:** Reaper .rpr policy modules  
**Status:** deterministic policy layer and conformance fixtures introduced by this change; not a hosted SaaS service.

## Scope

This layer expands the existing Pestilence / Malady SaaS frame pair into a reusable backend policy surface. It defines tenant identity, membership and role checks, generation-bound sessions, tenant-owned resources, plan quotas, rate-admission decisions, job transitions, idempotency replay and audit evidence.

The modules are deterministic and consume caller-supplied records and clocks. They do not authenticate passwords, issue signed tokens, persist rows, open network listeners, charge money, schedule workers or perform external effects.

## Module map

| Module | Responsibility | Main invariant |
|---|---|---|
| saas_identity.rpr | Tenant, membership, session and resource validation | Access is bound to tenant, subject, membership generation and tenant generation |
| saas_capacity.rpr | Plan limits, quota admission and rate buckets | A request is admitted only when remaining budget covers the full requested cost |
| saas_jobs.rpr | Idempotency and job lifecycle | Replays match tenant, operation, key and request fingerprint; updates use an expected generation |
| saas_evidence.rpr | Audit sequence, operational samples and export policy | Audit sequence is contiguous; remote export requires explicit consent and completed redaction |
| saas_backend.rpr | Stable import surface and contract identity | Consumers bind to one versioned control-plane contract |

## Security decisions

- Tenant identity is part of every membership, session, resource, idempotency and job record.
- A resource identifier alone is never authorization. Tenant and subject scope, membership state, session expiry and both generation counters are checked.
- Roles are deny-by-default. Owner, admin, operator, viewer and auditor have separate action sets.
- Tenant suspension, revoked membership, expired sessions, stale generations and inactive resources fail closed.
- Quotas use subtraction after validating current usage, avoiding unchecked used-plus-requested overflow.
- Idempotency records reject cross-tenant reuse and payload fingerprint changes. Pending work is not represented as a completed replay.
- Audit records are sequence-validated. This policy does not claim cryptographic tamper evidence or signer authenticity.
- Export to a remote destination requires explicit consent and completed redaction. Product adapters may impose stricter local-only rules.

## Product integration boundary

DAK may enforce tenant-scoped process, object and service capabilities at the native boundary. Pytyliki may provide bounded compute and execution-resource mechanisms. OPlague, VentuSample and Kaskad consume the same record semantics through their own Reaper policy adapters while retaining current product boundaries.

OPlague stays read-only. VentuSample stays offline-first and does not gain real-time audio or remote streaming. Kaskad remains mathematics-first; computation does not become proof. No product gains an external listener or network permission through a policy record.

## Verification

Run from the repository root:

    python -m reaper --check frameworks/rforge/saas_identity.rpr
    python -m reaper --check frameworks/rforge/saas_capacity.rpr
    python -m reaper --check frameworks/rforge/saas_jobs.rpr
    python -m reaper --check frameworks/rforge/saas_evidence.rpr
    python -m reaper --check frameworks/rforge/saas_backend.rpr
    python -m reaper --check tests/rforge/saas_backend_tests.rpr
    python -m reaper tests/rforge/saas_backend_tests.rpr

The workflow is the executable verification record. A green policy test is not evidence that a public cloud deployment, authentication provider, durable multi-instance queue or billing gateway exists.
