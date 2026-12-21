# Reaper Polyflow v1 — typed multi-directional flow graphs

**Contract:** reaper.polyflow.v1  
**Reaper-native implementation:** stdlib/polyflow.rpr  
**Conformance fixture:** examples/polyflow_abstract_study.rpr  
**Machine schema:** language/polyflow.v1.schema.json

## 1. Structural reading of the abstract study

The source image does not provide a reproducible 420-word plaintext, a known alphabet, word separators or a decoding key. A literal verbal decryption would therefore be invented. The repeatable evidence is structural:

- 268 of 480 cells in the 24×20 analysis grid contain ink.
- The four measured direction energies are 111,296 horizontal, 109,447 vertical, 104,262 descending-diagonal and 105,054 ascending-diagonal.
- Their normalized shares are approximately 25.88%, 25.45%, 24.24% and 24.43%.
- 267 occupied cells contain directional structure; 267 meet the encoder's multi-direction interference condition.

The strongest defensible interpretation is **a dense weave of near-balanced streams with multiple convergences and crossings**. The critical distinction is that a crossing in a picture does not prove a data dependency. This distinction becomes a language-level relation type.

## 2. Graph envelope

A Polyflow graph is:

    Graph = {
      schema: "reaper.polyflow.v1",
      version: 1,
      nodes: [NodeId...],
      edges: [Edge...]
    }

    Edge = [from, to, relation, weight]

Node IDs are non-empty strings of at most 128 characters and cannot contain the edge-key separators ">" or "|". Each edge has known endpoints, one relation kind and a non-negative weight. Duplicate identity is defined by (from, to, relation); the same endpoints may intentionally have different relation kinds.

The caller supplies [node_budget, edge_budget] to validation and analysis. The module does not impose a fixed 4-, 64- or 256-element graph ceiling. Actual process memory, interpreter quotas and the caller's explicit budget remain the resource boundaries.

## 3. Typed relationships

| Relation | Meaning | Participates in topological dependencies? |
|---|---|---:|
| dataflow | A value or operation result is consumed downstream | Yes |
| merge | Multiple input streams converge at a join | Yes |
| crossing | Two paths intersect or influence the same region without asserting execution order | No |
| feedback | Explicit recurrence / loop-back relation | No; retained separately |
| annotation | Evidence, provenance or descriptive relationship | No |

This prevents the compiler from converting every intersection into a dependency edge or cycle. Real control/data dependencies stay acyclic in the dependency projection; recurrence has its own explicit relation.

## 4. Implemented operations

polyflow_graph_valid(graph, limits) validates the envelope, endpoints, relation vocabulary, weights, uniqueness and caller-supplied resource budget.

polyflow_topological_order(graph, limits) performs stable Kahn ordering over only dataflow and merge edges. Stable source-node order breaks ties. A dependency cycle fails; a crossing-only cycle does not.

polyflow_analyze(graph, limits) returns counts for nodes, edges, dependency edges, branch nodes, join nodes, crossings, feedback, annotations and isolated nodes, plus a structural mode and the deterministic topological order.

polyflow_compact(graph, limits) emits canonical node order and a stable relation ordering without discarding crossings, feedback or annotations.

## 5. Language improvements enabled

The abstract drawing motivates a graph-composition layer alongside the existing linear :: pipeline:

- **Fan-out and fan-in:** an operation can provide one value to multiple branches; a typed merge collects results explicitly.
- **Non-causal crossings:** spatial, semantic or evidence relationships are represented without creating false execution dependencies.
- **Explicit feedback:** loops are represented as recurrence, rather than hidden cycles in an otherwise acyclic dependency graph.
- **Topology-preserving optimization:** future optimizers can compact or reorder dependency nodes while preserving all typed crossing, feedback and provenance relations.
- **Bounded polymorphism:** BitPlane<T>, BitSet<T> and BitGrid<T> descriptors use unsigned fixed-width word types. Bitwise, Shiftable, PopCount and UnsignedBitWord traits make the storage and operation constraints explicit.

The generic type and trait validation is implemented in selfhost/type_system.rpr. The graph contract and verifier are implemented in Reaper source. The native C17 Seadlow raster encoder remains a host API; this increment does not claim an automatic FFI bridge from .rpr values to raw raster buffers.

## 6. Syntax and backend boundary

This increment adds a Reaper-native semantic module and a typed graph contract; it does not silently change the implemented .rpr grammar or claim new executable operator spellings. Existing :: remains the canonical linear pipeline operator. A future source-level graph construct must be introduced only after lexer, parser, typed AST, IR verifier, VM, native backend, formatter, LSP and conformance tests share the same contract.

The current C17 Seadlow operators do not by themselves establish source-level BitPlane operators in every Reaper frontend. The type traits specify eligible types; backend parity remains a separate gate.

## 7. Acceptance evidence

The example fixture checks branching, convergence, six pairwise crossings, explicit feedback, crossing cycles, dependency-cycle rejection, missing endpoints, duplicate relation identity, stable order, canonical compaction and caller-provided node/edge budgets. The verify-all script now executes the type-system and Polyflow fixtures alongside the existing examples.
