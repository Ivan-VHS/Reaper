# Reaper source decomposition v1

**Status:** native C17 source compilation split implemented; the public aggregate remains for compatibility.  
**Scope:** compiler frontend, verified IR, language services, system contracts and architecture services.

## 1. Native build decomposition

The former single `reaper_core` source list is now compiled through five independently configured CMake OBJECT targets:

| Object target | Owned sources |
|---|---|
| `reaper_frontend_objects` | lexer, parser, token catalog, AST JSON |
| `reaper_ir_objects` | IR, optimizer, lowering |
| `reaper_language_services_objects` | GodRa, music genre, locale tags, linguistic system |
| `reaper_system_contract_objects` | capability suite, hardware descriptors, system features |
| `reaper_architecture_services_objects` | evolution, command palette, lineage, architecture registry, snapshot audit |

The existing `reaper_core` STATIC target aggregates those object groups and keeps its public include path and downstream link contract. `reaper_division` remains its own leaf module under `modules/division`; system ABI, intrinsics, DABI64 desktop and FFI libraries remain separately owned targets.

This is an actual compile-graph decomposition, not a claim that every group is already an independently linkable static library. The next split must be based on symbol-reference and include evidence, not on assumed layering.

## 2. Canonical semantic pipeline

```text
UTF-8 source + SourceMap
  -> lexer / parser
  -> canonical AST and name resolution
  -> Typed AST (types, binding identity, effects, spans)
  -> canonical Reaper IR
  -> verifier
  -> verified optimizer passes
  -> backend adapter
  -> Pytyliki native execution through versioned ABI
```

The Semantic Core, grammar, schemas and conformance corpus remain authoritative. Python tree-walk/VM sources remain compatibility and differential evidence only. C17 native sources remain a bootstrap implementation. Neither implementation may redefine language semantics.

## 3. Dependency rules

- Frontend code does not depend on VM execution.
- Semantic analysis does not depend on backend-specific layouts.
- Optimizers accept only verified IR and preserve observable evaluation order.
- System effects and host capabilities remain explicit.
- Editors and applications consume public diagnostics and language-service APIs.
- Pytyliki owns native execution mechanisms; Reaper owns language meaning and policy.

## 4. Next extraction gate

Before turning OBJECT groups into separate static libraries, map every cross-object symbol reference, include edge and generated-header dependency. Establish the acyclic target graph, then move one leaf at a time while preserving `reaper_core` as a compatibility aggregate. Every split must pass native configure/build, CTest, FFI/ABI tests and the corresponding Reaper conformance slice.

**This increment does not claim a unified cross-backend IR, complete Typed AST producer, self-hosting compiler, backend parity or retirement of Python/C17 bootstrap implementations.**
