# Reaper peer protocol v1 — request, capability and receipt contract

Reaper is the single workflow and language entry point for the connected 13-repository portfolio. Every peer is a capability provider; Reaper retains the global discovery, authorization, routing, plan validation, receipt reconciliation and cross-repository workflow.

## Wire contracts

- Request: `ecosystem/peer-request.v1.schema.json`
- Receipt: `ecosystem/peer-receipt.v1.schema.json`
- Portfolio: `ecosystem/portfolio.v1.json`
- Peer descriptor: `integrations/reaper/participant.v1.json`
- Peer adapter: `integrations/reaper/adapter.rpr`
- Reaper protocol admission: `reaper/peer_protocol.rpr`

A request includes an opaque request ID, exact `owner/repository`, operation name, bounded JSON arguments, explicit effect grants and resource budgets. An adapter may not infer permission from the caller, the filesystem, its location, or another repository's trust.

A receipt binds the request and operation to the actual peer revision and provider version. A `completed` receipt is valid only when the adapter is `qualified`, execution was actually enabled, and verification evidence is present. A plan or blocked request must not report execution.

## Universal invocation path

```text
User / Reaper Studio / CLI / LSP
          |
          v
Reaper portfolio gateway
          |
          +--> exact repository + capability ownership
          +--> request/schema + budget validation
          +--> explicit effects + approval policy
          |
          v
Peer adapter in owning repository
          |
          +--> qualified native / Reaper provider
          +--> bounded result + evidence receipt
          |
          v
Reaper receipt validation + reconciliation
```

## Peer responsibilities

The 12 peer repositories publish the same adapter interface while retaining their domain implementations. Their capability lists are not interchangeable. Audio generation is owned only by VentuSample; device and kernel authority stays with DAK/OPlague; processor inspection stays with Pytyliki; HopeYouRise is the reusable C17 engine and Potreby is its separate game consumer; GitHub mutations remain with SAM's guarded host path.

## Qualification gate

A peer becomes `qualified` only after all of the following exist on its own branch:
1. The manifest identity, protocol version, operations and effect list match the central Reaper registry.
2. A real provider binding points to the repository's current implementation, not to a stub or documentation artifact.
3. Positive, negative, malformed, boundary, timeout and recovery tests run in the owning repository's CI.
4. The adapter returns bounded results and a receipt tied to the exact repository revision and provider build.
5. Reaper validates receipt provenance and rejects stale or mismatched revisions.
6. The peer's security and domain-specific invariants remain enforced.

Until then, all peer adapters stay `contract-only`; no capability is represented as fully executable from Reaper. The Reaper connector can inspect and write GitHub source but does not provide a runtime execution environment, so tests are supplied as source fixtures but were not run in this session.
