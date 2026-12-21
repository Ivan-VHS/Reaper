# Reaper Quantum Semantic Runtime v1

**Contract:** `reaper.quantum-semantic-runtime/v1`  
**Implementation:** Reaper source modules in `stdlib/`  
**Conformance:** `examples/quantum_semantic_runtime.rpr`  
**Maturity:** executable reference-runtime policy and contract modules; no claim of native C17 or VM parity.

## Purpose

This increment adds a modular family of Reaper-native contracts for evidence-weighted reasoning, semantic/syntactic projections, allocation audits, lifecycle transitions, isolation conservation, stream ledgers, and function/parameter directives. The design uses the current `.rpr` grammar and the existing reference runtime. It does not add reserved keywords or a second runtime.

## Modules

| Module | Public surface | Responsibility |
|---|---|---|
| `quantum_reasoning.rpr` | `qre_*` | Candidate hypotheses, evidence updates, normalized reflection, deterministic collapse and reopen |
| `semantic_syntax.rpr` | `ss_*` | Versioned syntax nodes, semantic projections, reverse projection and monotonic compiler-state transitions |
| `runtime_conservation.rpr` | `allocation_*`, `lifecycle_*`, `isolation_*`, `stream_ledger_*` | Runtime allocation observations, lifecycle generations, isolation narrowing/sealing and append-only stream progress |
| `function_apologist.rpr` | `apologist_*` | Function contracts, parameter modes/types, effect allow-lists, ordered directive stacks |
| `quantum_semantic_runtime.rpr` | `qsr_*` | Unified component catalog and cross-module bundle validation |

## Quantum reasoning model

The word *quantum* here names a bounded hypothesis-space model. A state contains candidate IDs, non-negative weights, propositions and confidence values. Evidence supplies one non-negative likelihood per candidate. Reweighting is deterministic; reflection normalizes the resulting weights; collapse selects the highest-weight candidate with stable first-in-order tie breaking. No physical quantum process, qubit simulation, random sampling or quantum hardware is claimed.

A collapsed state is closed to further observation. `qre_reopen` explicitly returns it to a superposed phase with a new revision. Evidence IDs cannot be silently reused.

## Syntax and semantics

The semantic-syntax bridge uses explicit versioned positional records. A syntax node retains its source span, syntax kind, semantic operation, result type, declared effects, payload and children. The forward projection produces a semantic node; the reverse projection requires an explicit span. A separate state machine enforces the order:

`parsed → syntax-validated → semantically-resolved → typed → verified`.

Advancing is rejected when a supplied diagnostic has severity `error`. These records are an interchange/validation surface; they are not yet emitted by the compiler pipeline as its authoritative Typed AST, and they do not replace the parser or canonical source-map work.

## Allocation checks

`allocation_measure` reads `heap_stats()` and `resource_stats()` from the existing interpreter. `allocation_check` compares tracked object/byte counts and open resources against caller budgets and runtime limits. `allocation_delta_valid` checks positive growth between two snapshots. The module exposes `allocation_region_begin`, `allocation_region_end` and `allocation_collect` as direct wrappers over the runtime's existing LIFO allocation-region and collection primitives.

The underlying manager is a bounded Reaper ledger over selected mutable host objects; it is not a replacement for the host allocator and does not account for every byte allocated by the Python process. Snapshot checks are observations at a particular execution point, not static proofs that every allocation path is safe.

## Death and reborn

The lifecycle contract has explicit `alive → dying → dead → reborn → alive` transitions. Reborn increments a generation and appends it to lineage. A stale generation is distinguishable from a current incarnation. These are logical lifecycle records; they do not terminate OS processes, release arbitrary resources, resurrect memory or restart threads.

## Isolation conservation

Isolation records bind identity, parent, owner, domain, effects and capabilities. Sealing prevents later unsealing. A conserved child may narrow, but not widen, the parent's effects or capabilities. This is a Reaper policy contract only: it does not create a process sandbox, OS security boundary, address-space separation or kernel-enforced capability.

## Stream conservation

The stream ledger records source revision, declared item count, consumed count, emitted count, last item and an append-only event prefix. Each item has a unique ID and zero-based ordinal; the emitted flag separates consumption from filtering. Conservation requires the same stream identity/revision/extent and an unchanged event prefix.

The interpreter's `StreamValue` remains a bounded, fused, single-use stream. A consumed stream is not replayable, and this ledger does not persist or reconstruct the underlying iterator. Cancellation, scheduling, channels and concurrent producer/consumer execution remain outside this module.

## Function and parameter directives

A parameter contract declares a name, runtime kind, passing mode (`value`, `borrow`, `borrow_mut`, `take` or `share`), nullability and role. A function contract groups parameters, result kind, effects, pre/postcondition descriptors, allocation budget, optional isolation ID and stream policy.

The apologist checks argument count/types and effect subsets before a caller invokes a function. Ordered directive nodes target either the function or one of its declared parameters and carry a phase, payload and order. Preconditions and postconditions are currently named descriptors: this module validates their shape but does not execute arbitrary predicate strings. Ownership modes are declared and checked as metadata, not compiler-enforced borrow checking.

## Usage

```reaper
import "stdlib/quantum_semantic_runtime.rpr" as qsr

emit qsr["qsr_module_catalog"]()
```

Run the end-to-end source contract example with:

```sh
python -m reaper --check examples/quantum_semantic_runtime.rpr
python -m reaper examples/quantum_semantic_runtime.rpr
```

Expected output:

```text
REAPER_QUANTUM_SEMANTIC_RUNTIME_V1:PASS
```

## Qualification gates still open

- Compiler-generated canonical Typed AST and compiler diagnostics integration.
- Native C17/VM lowering and differential conformance for all module behavior.
- Static allocation/ownership analysis and full host-heap accounting.
- OS-enforced isolation and capability enforcement.
- Structured concurrency, scheduler integration, cancellation and stream replay/persistence.
- Executable pre/postcondition predicates and compiler-enforced borrowing/lifetimes.

A passing example proves only the paths exercised by that example on the selected reference runtime.
