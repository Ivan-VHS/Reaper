# Computation Models v1

**Status:** architecture and integration contract. This document does not introduce fifteen new languages or claim fifteen new runtime engines.

The supplied KINETIC, LEXICON, TOPOS, VESSEL, COVENANT, CONSTELLATION, PULSE, AEGIS, INVARIANT, CHRONICLE, QUORUM, TESSERA, NEXUS, VOW and FORGE sketches are adopted as **computational model families**. They describe useful semantic dimensions, not competing source grammars.

## 1. Canonical source-language boundary

Keep the existing `.rpr` vocabulary and semantics:

- `craft`, `make`, `vary`, `change`, `when`, `each`, `yield` and `emit`;
- the canonical first-argument flow operator `::`;
- named functions and standard-library combinators for reusable operations;
- explicit imports, bounded runtime operations and explicit host capabilities.

Do not add uppercase pseudo-keywords such as `STREAM`, `PACT`, `QUORUM` or `REWRITE` as a parallel surface language. A model is expressed using ordinary Reaper constructs and, where appropriate, a typed semantic-graph sidecar or a versioned Pytyliki contract.

## 2. Canonical lowering and ownership

```text
.rpr source + Span/SourceMap
        |
        v
Lexer -> AST -> semantic analysis
                    |
                    +--> type / effect / capability obligations
                    |
                    +--> typed SemanticGraph sidecar (when useful)
        |
        v
Canonical IR -> IR verifier -> VM / supported native backend
        |
        +--> explicit, versioned Pytyliki ABI for native mechanisms
```

Reaper owns grammar, evaluation order, domain policy, semantic meaning, graph construction, diagnostics and the decision to request a native operation. Pytyliki owns bounded C11 mechanisms such as DSP kernels, memory/device contracts, measurement primitives and target-specific execution. Pytyliki must not fork Reaper syntax or silently decide application policy.

The existing `reaper/semantic_graph.py` is an immutable typed graph sidecar: it validates node identities, typed input ports, single connections, dangling references and cycles, and emits a deterministic versioned projection. It does not execute graphs, schedule workers or prove arbitrary properties. The current stack IR and native C17 IR are separate implementation tracks; a graph node is not automatically an executable instruction.

## 3. Fifteen model families and current maturity

| Model family | Reaper semantic home | Pytyliki mechanism / boundary | Maturity limit |
|---|---|---|---|
| KINETIC — flow and confluence | `::`, named combinators, typed dataflow graph | bounded pipeline plan; offline audio analysis | Finite collection flow exists; a real-time stream scheduler, backpressure and cadence-preserving confluence are not claimed. |
| LEXICON — laws and verdicts | predicates, `when`, `assert`, conservative type checks | target, memory-map and budget contract checks | No general theorem prover or proof-producing axiom solver. |
| TOPOS — topology and routes | `SemanticGraph`, typed edges and DAG validation | architecture catalog and native dependency metadata | The graph sidecar validates structure; it does not execute routes. |
| VESSEL — state machines | explicit mutable state and guarded branches | transactional runtime state and rollback | No first-class `.rpr` FSM declaration or exhaustive reachability verifier yet. |
| COVENANT — obligations and ownership | explicit resources, modules and capability requests | low-level capability, memory-region and IRQ contracts | No complete affine/linear type checker or global borrow proof. |
| CONSTELLATION — hierarchy | module/import boundaries and typed registries | architecture profiles and platform catalogs | No implicit cross-level wiring; hierarchy needs explicit adapters. |
| PULSE — event and cadence | explicit control flow and bounded runtime operations | monotonic clock and cadence analysis | Cadence analysis is descriptive; it is not a scheduler or a WCET certificate. |
| AEGIS — effects | explicit host capabilities and effect-bearing graph metadata | capability-gated native operations | Effect metadata exists, but full effect inference/polymorphism is not implemented. |
| INVARIANT — constraints | predicates, assertions, type checks and resource budgets | numeric/budget checks and bounded validators | No general-purpose constraint solver. |
| CHRONICLE — provenance | source spans, SourceMap and semantic identity | measurement trace and atomic snapshot storage | Trace is evidence metadata; a digest alone is not proof of source trust. |
| QUORUM — consensus | explicit policy predicate and threshold data | no distributed consensus engine is implied | Specification-only until a protocol, failure model and adversarial tests exist. |
| TESSERA — grids and fields | bounded collections and explicit shape metadata | system-array and audio/DSP numeric kernels | No general tensor compiler or automatic SIMD guarantee. |
| NEXUS — non-invasive taps | separate observation nodes and declared read effects | read-only audio analysis and trace APIs | The analyzer is allocation-free and read-only; hard real-time non-interference is not claimed. |
| VOW — capabilities and leases | explicit capability and lifetime obligations | DMA/MMIO/IRQ capability contracts | A validated descriptor does not pin pages or perform physical DMA by itself. |
| FORGE — IR rewrites | canonical IR and optimizer passes | native pipeline/build validation only | No user-defined rewrite language or general termination proof. |

Maturity labels describe the checked-in implementation, not the expressive power of the supplied pseudocode.

### IR, type, effect and verifier map

The following is the normative lowering target for future model-specific semantic records. It is **not** a list of currently implemented opcodes. Today, the existing stack IR and the typed SemanticGraph sidecar remain separate; the compiler does not automatically lower every model below into native execution.

| Family | Semantic IR shape | Type and effect contract | Required verifier obligation |
|---|---|---|---|
| KINETIC | Typed flow nodes, fork edges and explicit confluence nodes | `Stream<T, Cadence>`; source/sink and buffering effects are declared | Match element types at every join; reconcile cadence or require an explicit resampler; prove each branch reaches a terminal or bounded cancellation path. |
| LEXICON | Predicate, witness, obligation and verdict records | Witnesses produce `Bool`; audit reveal is an explicit effect | Check verdict coverage and predicate consistency; report unresolved or contradictory obligations instead of guessing. |
| TOPOS | Stable NodeId/EdgeId graph with typed ports | Edge output type must equal destination port type | Reject duplicate IDs, dangling ports and cycles in DAG regions; require explicit state/delay nodes for feedback. |
| VESSEL | State table plus guarded transition records | State is a closed enum; guards are pure Boolean predicates unless effects are separately declared | Check transition endpoints, reachability, terminal-state policy and overlapping guards; exhaustive reachability analysis remains future work. |
| COVENANT | Resource region, capability token and borrow/lease records | Affine or linear capability tokens; memory/device effects are explicit | Reject use-after-release, duplicate exclusive ownership and access outside lease lifetime; full affine checking is not implemented. |
| CONSTELLATION | Hierarchical domain nodes with parent IDs and typed boundary ports | Dimensioned values such as `Hz`, `dB` and `sec`; crossings require an adapter effect | Validate parent/child ownership, unit compatibility and legal layer crossings. |
| PULSE | Event nodes, clock-domain edges and bounded queue descriptors | Event payload types and clock units are explicit; clock/scheduling effects are declared | Check clock-domain compatibility, bounded queue policy and terminal paths; WCET needs target-specific evidence outside static graph validation. |
| AEGIS | Typed operations annotated with an EffectSet | Pure operations cannot acquire IO/device/write effects through a call edge | Check declared effects against caller grants and reject effect escalation; full effect inference and polymorphism remain future work. |
| INVARIANT | Constraint and proof-obligation nodes attached to values/blocks | Numeric types carry units and ranges; solver resources are bounded | Check obligation well-formedness and known interval contradictions; general SMT solving is not implemented. |
| CHRONICLE | Provenance DAG with source spans and transform records | Content identity, source location and transformation origin are distinct metadata | Verify parent references, transform order and digest consistency; a digest alone is not authenticity proof. |
| QUORUM | Membership, vote, threshold and commit-state records | Vote identity is distinct from payload type; network/clock effects are explicit | Check threshold against membership and define crash/partition/adversary semantics before claiming safety; no consensus runtime exists. |
| TESSERA | Shape/stride/element-type field descriptors and bounded kernel nodes | Element type, rank, dimensions, strides and alignment are explicit | Check shape products for overflow, bounds, aliasing and alignment; SIMD lowering requires backend-specific evidence. |
| NEXUS | Main-flow node plus read-only observation/tap nodes | Tap receives a read-only view and carries no mutation effect | Prove observer edges cannot write or reorder the main-flow dependency; hard real-time non-interference needs measurements. |
| VOW | Capability, memory-region and lifetime records | A capability names an operation, resource region and validity interval | Check capability grant, region bounds and lifetime containment; page pinning/DMA completion require native platform evidence. |
| FORGE | Rewrite pattern, side condition, replacement and proof-obligation record | Rewrite effects must preserve the source EffectSet and evaluation order | Check type/effect preservation and a well-founded decreasing metric or bounded fuel; general termination proof is not available. |

## 4. Cross-model invariants

1. **Typed edges:** every graph edge connects an output to an input of the exact declared type. Graph composition introduces no implicit coercion.
2. **Acyclic by default:** ordinary dataflow graphs are DAGs. Feedback requires an explicit state/delay boundary; it must not be hidden as a graph cycle.
3. **Explicit effects:** IO, allocation, clocks, device access, mutation, async work and nondeterminism must be visible in the contract. A `TAP` is read-only by contract and cannot acquire mutation effects.
4. **Boundary validation:** validate sizes, indices, rates, dimensions, resource budgets, ABI versions and capability grants before entering native code.
5. **Bounded execution:** loops, recursion, queues, graph sizes, rewrites and memory need explicit limits. A severed flow is a typed error/terminal path, not silent truncation.
6. **Deterministic projection:** canonical graph/IR serialization and stable ordering must be reproducible. A seed controls only operations that explicitly consume it.
7. **Provenance:** preserve source identity, spans and transformation origin through lowering. Observation must not silently mutate observed data.
8. **Evidence over claims:** WCET, SIMD, pinned-memory, consensus safety and native parity require separate implementation and tests; a schema field or example is not proof.

## 5. Existing-syntax vertical slice

This example uses the current language instead of reserving a new grammar:

```reaper
craft within_limit(value) {
    yield value >= -0.92 and value <= 0.92
}

craft square(value) {
    yield value * value
}

make samples := [0.25, -0.50, 0.125, 0.75, 1.10]
make admitted := samples :: keep(within_limit)
make energy := admitted :: map(square) :: sum()

vary phase := "dormant"
when size(admitted) > 0 {
    change phase := "active"
}
when phase == "active" and energy >= 0 {
    change phase := "sealed"
}

assert(size(admitted) == 4, "the peak gate must reject the out-of-range sample")
assert(phase == "sealed", "the state path must reach its declared terminal state")
emit "admitted = " ++ text(size(admitted))
emit "energy = " ++ text(energy)
```

This demonstrates finite collection flow, a boundary predicate, explicit state changes and assertions. It does **not** claim streaming scheduling, a statically verified FSM or a hardware call. Native DSP/measurement operations cross into Pytyliki only through an explicitly versioned and capability-limited contract.

## 6. Acceptance gates for future implementation

A model family becomes an implemented language/runtime feature only after it has:

- a normative semantic definition and stable versioned contract;
- AST/typed-AST and canonical IR representation, with preserved Span/SourceMap;
- positive, negative, malformed-input and boundary tests;
- IR/type/effect/capability verifiers for the properties it claims;
- reference-runtime behavior and native parity fixtures where native support is advertised;
- deterministic/golden output and regression coverage;
- documented resource, ownership, concurrency and failure semantics;
- formatter, diagnostics and editor alignment before new syntax is exposed.

Related boundaries: [Reaper + Pytyliki migration target](REAPER_PYTYLIKI_ONLY_TARGET.md) and the Pytyliki implementation contract at [REAPER_COMPUTATION_MODELS_BACKEND_V1.md](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/REAPER_COMPUTATION_MODELS_BACKEND_V1.md).
