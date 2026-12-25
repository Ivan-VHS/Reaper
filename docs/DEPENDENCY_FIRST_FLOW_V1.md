# Dependency-First Flow — Reaper language contract v1

**Status:** architecture contract; graph-planning primitives implemented in the reference repository branch, source-to-graph lowering and runtime evaluation remain future gates.  
**Owner:** Reaper language and compiler.  
**Compatibility:** preserves the established `.rpr` grammar, `::` flow operator, Python reference behavior, canonical IR, Span/SourceMap and DABI contracts.

## 1. Decision

Reaper remains **flow-first at the source-language level**. Dependency becomes a first-class semantic relationship in the compiler's typed dataflow representation.

These are complementary, not competing, foundations:

- **Flow** expresses the programmer-visible route through operations. The established `::` operator passes the left value as the first argument to the next operation.
- **Dependency** records why an operation can be evaluated, which typed input it consumes, and which results become stale when an input changes.
- **Type** is the contract on every node input and output.
- **Effect and capability** declarations constrain what an operation may observe or change.
- **Resource ownership** determines who may retain, mutate, transfer or release a resource.

The source language is not replaced by a graph editor or a second declarative grammar. The graph is a structured semantic view derived from canonical language representations.

## 2. What dependency means

A dependency is a directed, typed relationship from one node's output to a specific input port of another node.

A graph node describes an operation and its contract:

- semantic content identity;
- operation name;
- ordered input types;
- output type;
- declared effects;
- optional finite JSON scalar literal;
- optional human-readable label.

An edge identifies one dependency: source node, target node and target input port. Its identity is derived from those three fields. A label is presentation metadata and does not change semantic node identity.

A dependency is not merely a cached value. It is inspectable structure that supports validation, deterministic ordering, invalidation analysis and provenance explanations.

## 3. Keep the Reaper source contract intact

Do not import PFL operators or invent a second assignment model in Reaper.

The following existing forms retain their current meaning:

| Intent | Reaper source form | Contract |
|---|---|---|
| Immutable binding | `make name := expression` | Bind a value; do not silently turn it into a reactive cell |
| Mutable binding | `vary name := expression` | Declare state that may be changed through the language's mutation form |
| State change | `change name := expression` | Perform an explicit state transition |
| Computation | expression / `craft` call | Preserve evaluation, type and effect rules of the expression |
| Composition | `value :: operation(args)` | Pass the left value as the first argument, according to the established flow contract |

The tokens `=>`, `<-`, `watch` and `explain` are **not** introduced as new Reaper syntax by this contract. A future syntax proposal must pass the normal grammar, compatibility, formatter, LSP, diagnostic and conformance gates.

Illustrative current-style source:

```reaper
craft throughput(cores, frequency) {
    yield cores * frequency
}

make cores := 16
make frequency := 5000
make result := throughput(cores, frequency)

emit result
```

This demonstrates ordinary Reaper composition. It does not claim that the current frontend automatically lowers every expression into SemanticGraph nodes.

## 4. The semantic graph contract

The existing `reaper.semantic_graph` module supplies an acyclic typed graph substrate.

### 4.1 Node identity

`SemanticNode.content_id` is SHA-256 over canonical semantic JSON containing the schema version, operation, ordered input types, output type, effects and literal. Human labels are excluded, so renaming a label preserves semantic identity.

### 4.2 Dependency identity

`SemanticEdge.dependency_id` is SHA-256 over the versioned edge schema, source node ID, target node ID and target input port. Changing a connection or its destination port therefore creates a different dependency identity.

### 4.3 Validation invariants

A valid graph must satisfy all of the following:

1. Every node has a valid semantic content address and a unique ID.
2. Every edge references nodes in the same graph.
3. Every target port exists and is connected at most once.
4. The source output type exactly matches the target port type.
5. Optional completeness validation rejects unconnected input ports.
6. The graph is acyclic in schema v1.
7. Serialization and graph-analysis results are deterministic.

Feedback, delayed values and persistent state are not smuggled into v1 by allowing cycles. They require a separately versioned state/delay contract.

## 5. Implemented graph-analysis operations

The reference graph API now exposes the following analysis operations:

| API | Behavior | Does not do |
|---|---|---|
| `topological_order()` | Returns a deterministic dependency-first ordering of all nodes | Execute operations |
| `execution_layers()` | Returns deterministic readiness layers; every graph prerequisite of a node is in an earlier layer | Start threads or guarantee effect-safe concurrency |
| `dependents(node_id)` | Returns all transitive downstream consumers in dependency-first order | Recompute their values |
| `explain(target_id)` | Returns the target's provenance subgraph with typed edges and stable dependency IDs | Prove correctness of an arbitrary operation or fetch live hardware data |
| `to_dict()` | Returns the existing deterministic, sorted, versioned graph projection | Persist a database or define a binary file format |

The explanation projection uses the `reaper.semantic-explanation/v1` schema. Its node list is in dependency-first order and contains only ancestors needed by the requested target plus the target itself. Its edge list preserves the source, target and target port and includes the stable dependency identity.

The graph-analysis algorithms operate on the graph supplied by the caller. Their cost is proportional to graph size (linear graph traversal plus deterministic sorting of ready sets and adjacency lists); callers must still apply repository and service input limits.

## 6. Compiler placement

The intended compiler relationship is:

```text
.rpr source
  -> lexer / parser / AST + Span
  -> name, type and effect analysis
  -> canonical typed IR + SourceMap
       |                         |
       | control flow            | pure/dataflow projection
       v                         v
     MIR / CFG              SemanticGraph
       |                         |
       +------ verifier ---------+
                  |
          deterministic plan
                  |
       effect-aware executor (future)
```

The canonical typed IR remains the semantic authority. SemanticGraph is a derived, inspectable graph projection; it must not become a competing source of language meaning.

Control flow, loops, early returns, exceptions-as-values, resource drops and effect sequencing must retain their defined semantics in canonical IR/MIR. A plain DAG is not a replacement for CFG/MIR. Graph projection may represent pure data dependencies while control-flow and effect order remain in the canonical execution representation.

Source provenance must be mapped through canonical `Span` and `SourceMap` records. Do not add a second incompatible source-location system to graph nodes. The current explanation API returns semantic graph provenance; source-span enrichment is a compiler-integration milestone, not an existing capability.

## 7. Parallelism and effects

A readiness layer shows that graph edges do not order its members relative to one another. That is only a necessary condition for parallel execution.

Before running nodes concurrently, a future executor must additionally check:

- declared effects and their conflict classes;
- shared mutable resources and ownership;
- device, MMIO, IRQ, DMA and host capability boundaries;
- resource budgets, cancellation and backpressure;
- determinism requirements and externally observable ordering.

Pure nodes with independent inputs are candidates for parallel evaluation. Effectful nodes are scheduled only under explicit compatibility and synchronization rules. The existence of a dependency graph does not remove the need for synchronization, locks, atomics or serialized adapters where the resource contract requires them.

The scheduler must never infer that two `io`, `mmio`, `irq`, `dma`, process or network effects are safe to run together merely because there is no graph edge between them.

## 8. Incremental evaluation and observation — future contract

Reactive recomputation, generations and `watch` are not part of the currently implemented graph-analysis API. They require an explicit runtime state model.

The next runtime contract should define:

1. An immutable input snapshot and monotonically increasing evaluation generation.
2. A changed-input set and the exact downstream invalidation set.
3. Recalculation in deterministic dependency order or validated readiness layers.
4. Atomic publication of a generation only after all required nodes succeed.
5. Stale-result detection when an input generation changes during evaluation.
6. Stable error propagation; failed derived values must not be replaced with plausible defaults.
7. Bounded observer queues, explicit subscription lifetime and backpressure.
8. A `watch`-like observer as an opt-in runtime service, not an implicit global side effect.

A hardware reading is an effectful observation, not an ordinary pure value. Its timestamp, source, target, sampling policy and validity must be captured in an explicit input snapshot. Re-evaluation of downstream math must not silently re-read hardware.

## 9. Invariants, contracts and resource ownership

A boolean dependency such as `memory_ok` is evidence about a predicate at a particular input generation. It is not by itself a guarantee that the condition remains true.

An enforcement contract must define the check point, failure result, resource scope and authority that can uphold it. A future `enforce` API must not imply that a computed boolean alone protects a later mutation.

Effects and capabilities remain separate:

- an effect states what an operation may do;
- a capability states what authority the host may grant;
- a dependency states which values an operation consumes;
- ownership states who controls a resource and its lifetime.

A declaration cannot grant device, process, filesystem or network authority. Trusted adapters remain responsible for permission checks and platform enforcement.

## 10. PFL and Pytyliki boundary

PFL is a separate Pytyliki measurement-domain language proposal. Its focus is engineering measurements, sensor-derived values, benchmark provenance, hardware snapshots and explainable diagnostic models.

Do not transplant PFL's proposed `:=`, `<-`, `=>`, `watch` or `explain` surface into Reaper without a separate language-design decision. Reaper may consume a future versioned, typed measurement envelope from Pytyliki, but it must not fork PFL semantics or make Reaper responsible for Pytyliki's hardware measurement policy.

Reaper owns source-language semantics, typed IR, effects, package contracts and orchestration. Pytyliki owns bounded native measurements and hardware-facing primitives. Any shared graph exchange format requires an explicit schema, version negotiation, source provenance, numeric/unit rules and conformance fixtures across both repositories.

## 11. Delivery gates

### Gate A — graph analysis foundation (implemented in this change)

- Stable dependency identity derived from endpoints and target port.
- Deterministic topological ordering.
- Deterministic readiness layers.
- Transitive dependent traversal.
- Target-specific provenance explanation.
- Positive and negative unit tests for order, layers, provenance and unknown nodes.

### Gate B — compiler integration (not yet implemented)

- Lower eligible typed IR dataflow operations into SemanticGraph.
- Preserve canonical `Span` / `SourceMap` provenance.
- Verify graph-to-IR consistency and deterministic round trips.
- Keep loops, state, effects and control flow in their authoritative representations.

### Gate C — pure evaluation (not yet implemented)

- Typed value representation and operation registry.
- Explicit input snapshots and generation identifiers.
- Deterministic pure-node evaluation, quotas and failure propagation.
- Cache keys bound to semantic node identity and input generations.

### Gate D — effect-aware scheduling and observation (not yet implemented)

- Conflict-aware scheduler with bounded workers and resource budgets.
- Explicit host/device effect adapters.
- Opt-in observer subscriptions with bounded queues and cancellation.
- Deterministic replay and stale-generation rejection.

### Gate E — native parity (not yet implemented)

- Reaper-owned semantic conformance fixtures.
- Native backend parity for the declared supported subset.
- Stable cross-version graph exchange only after the schema is independently reviewed.

## 12. Non-goals

This change does not add a second pipeline operator, reactive source syntax, a new VM, JIT compilation, a garbage collector, a general async runtime, automatic hardware polling, distributed graph execution or a promise of lock-free parallelism.

The governing rule is simple: **make every dependency inspectable first; execute it only when types, effects, ownership, resources and failure behavior are explicit.**
