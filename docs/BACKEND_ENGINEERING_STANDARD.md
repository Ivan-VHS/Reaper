# Reaper Backend Engineering Standard

**Canonical shared standard:** [DAK — Backend Engineering Standard v1.1](https://github.com/Ivan-VHS/DAK/blob/main/docs/BACKEND_ENGINEERING_STANDARD.md)
**Project profile:** [`.architecture/backend-engineering.v1.json`](../.architecture/backend-engineering.v1.json)
**Scope:** local language toolchain, reference runtime, experimental native compiler backend, Studio/LSP/DAP and explicitly enabled local service adapters.

This file is the Reaper-specific entry point. The shared backend standard is maintained only in DAK so that common requirements do not drift across duplicated copies. This page records Reaper's domain ownership and implementation limits; it does not restate the shared rules.

## Reaper-owned semantics

- Reaper owns source-language semantics, grammar, typed values, semantic diagnostics, compiler-stage contracts, canonical IR, optimization policy, effect/capability declarations and application/service policy.
- Compiler dependencies remain one-way: `source → frontend → semantic core → verified IR → optimizer → execution/backend`. Backends consume verified IR and cannot redefine source-language semantics.
- Keep the reference runtime and its conformance corpus as the compatibility baseline while native execution tracks mature independently. A backend may advertise only the constructs and effects that its tests qualify.
- Domain and policy decisions remain independent of transport and platform adapters. Host time, randomness, filesystem/process state and external service results enter through explicit request context or effect adapters where deterministic behavior is required.

## Native and host backend boundaries

- The native C17 Typed IR emitter is a bounded source-lowering backend, not a complete machine-code emitter. Its current verified scope is one parameter-free function, one basic block, and `i64`/`u32` operations. It emits C17 source; the selected host C compiler owns machine-code generation and process ABI.
- Unsupported IR shapes, types, operations or effects must fail closed with a stable diagnostic. Do not infer full language parity, LLVM lowering, native object emission, self-hosting or cross-target ABI qualification from the current C17 fixture.
- Pytyliki owns low-level processor and hardware mechanisms. Reaper owns the language-facing request, validation and dispatch contract. Physical/device effects require an explicit trusted host adapter and host-issued capability; a Reaper declaration does not grant authority.
- The local HTTP backend is opt-in and loopback-only. It uses bounded JSON requests, authentication, request/resource limits, a bounded worker pool and persistent SQLite idempotency. It is not an Internet-facing hosted SaaS service or an implicit execution sandbox.

## Canonical project architecture records

- [Backend foundations registry](../backend/foundations.rpr) and [Backend Foundations v1](REAPER_BACKEND_FOUNDATIONS_V1.md) define backend subsystem ownership, maturity and dependency order.
- [Backend federation registry](../backend/federation.v1.rpr) and [Backend Federation v1](REAPER_BACKEND_FEDERATION_V1.md) define explicit peer bindings.
- [ADR-0002](adr/0002-canonical-ir-and-backend-separation.md) and [ADR-0003](adr/0003-compiler-stage-dependency-direction.md) govern compiler-stage boundaries.
- The project backend profile records evidence and limitations. Update it in the same change as the subsystem it describes; a registry entry or document alone is not implementation evidence.

## Reaper-specific completion gates

1. A behavior change has a source-language or backend contract and positive, negative, malformed-input and boundary fixtures as applicable.
2. Reference runtime and VM behavior remain equivalent for the shared conformance subset.
3. Native support is explicitly declared per feature and verified by compiling and executing the matching fixture; unsupported cases retain explicit diagnostics.
4. Memory, output, recursion, collection, worker and request limits are bounded; failures preserve resource ownership and cleanup.
5. Cross-project calls use versioned Reaper/Pytyliki/DAK contracts and never bypass capability admission.
6. Documentation, backend maturity and CI evidence match the exact reviewed revision.

Use the common DAK standard for all other backend controls. Do not copy it into this repository or introduce an additional universal backend framework.
