# ADR-0001: Reaper-native application layer and host capability boundary

**Status:** Accepted for the Stage 1 source-model increment  
**Date:** 2026-12-13

## Context

The Covenant Core request requires application logic in Reaper. The accessible Ivan-VHS/Reaper repository contains the .rpr language, a reference runtime, a partial native C17 path and a documented executable grammar. The reference runtime currently implements path predicates, bounded file handles, JSON input/output and explicit native FFI, but it does not expose a general directory iterator, GitHub HTTP client, embedded SQL driver or HTTP server. The native backend does not have full parity with the reference runtime.

The Covenant Core product repository does not exist among the repositories accessible to this GitHub connection. The similarly named public repositories found by search are owned by other accounts and are not writable. The implementation therefore belongs in a dedicated covenant-scoped area inside Ivan-VHS/Reaper until a separate repository can be created by an authorized GitHub administration workflow.

## Decision

- Keep all product-domain logic added by this increment in Reaper .rpr files.
- Represent inventory records as a versioned positional sequence because the currently implemented grammar does not yet provide source-level object literals/property access.
- Use a prebuilt, read-only GitHub JSON snapshot as the input boundary and index Reaper source units only in Stage 1. Stable entity IDs are deterministic from provider owner, repository name and a slash-normalized, case-preserving relative path.
- Preserve every declared dependency edge. Missing endpoints and cycles are diagnostic records, not reasons to discard graph evidence.
- Store only the names of required environment variables; never accept or persist their secret values in the entity schema.
- Add Reaper conformance fixtures and run them in CI through the existing reference runtime.
- Use the existing explicitly injected Capsule store for durable, bounded inventory snapshots, while keeping it separate from the required graph database.
- Defer filesystem walking, authenticated GitHub discovery, embedded database transactions, the web UI, MCC signatures, AQ, Studio and deployment until separately implemented host adapters and independent tests exist.

## Consequences

This delivers a testable Reaper-native catalog model and makes the future adapter contract explicit. It is not a production Panopticon service and cannot be installed as a complete Covenant Core deployment. The current implementation has list-based graph operations and therefore makes no sub-second, tens-of-thousands-of-entities performance claim. The source requires the Reaper Python reference runtime until the relevant native constructs have verified parity.

## Rejected alternatives

- **Pretend that a JSON fixture is a live scanner:** rejected because it would misrepresent the evidence and security boundary.
- **Store arbitrary dependency cycles as parse errors:** rejected because real application graphs must remain representable.
- **Copy Python implementation code into the product layer:** rejected because the user requires Reaper as the application language and the current request does not authorize a Python product runtime.
- **Write directly to another repository:** rejected because all cross-repository changes must be proposed through a pull request.
