# Semantic Obligations v1

**Status:** implemented verifier slice; compiler metadata integration and CFG-wide ownership proof remain future gates.

## Purpose

Semantic Obligations v1 adds a shared admission contract for four compiler/runtime boundaries that were previously validated separately:

1. transitive effect inference over a function call graph;
2. declaration and capability checks for the inferred effect closure;
3. target ABI shape and static resource-budget admission;
4. memory-region ancestry and linear ownership-event verification.

The contract is deliberately independent of source syntax. A frontend or lowering pass supplies resolved function identifiers, call edges, effects, target metadata, resource regions and a linearized ownership trace. Unknown effects, unknown callees, missing declarations, ungranted effects and malformed resource transitions fail closed.

## Effect closure

The v1 effect set is aligned with Plan IR v1:

`file.read`, `file.write`, `process`, `clock`, `network`, `device.read`, `device.write`, `randomness`.

For each function `f`, the verifier computes the least fixed point:

[
E(f)=E_{direct}(f)\cup\bigcup_{g\in calls(f)}E(g)
]

The fixed point is monotone and finite, so mutually recursive functions are supported. Every function must declare the complete inferred closure, and every inferred effect must appear in the contract's granted-effect set. A grant is only an admission input; this verifier does not mint or authenticate a host capability.

## Target and budget contract

The verifier applies explicit v1 admission bounds before graph traversal: at most 4,096 functions, 16,384 call edges, 4,096 regions, 4,096 resources and 4,096 ownership events. The target record contains a target triple, pointer size/alignment, calling convention and ABI version. `dabi64` v1 is accepted only for x86-64 with eight-byte pointers and eight-byte pointer alignment. `host-c` is a separate structural calling-convention label. Passing this check does not assert that a linker, native backend or host ABI adapter exists.

The budget contains ceilings and caller-supplied static estimates for steps, memory bytes, wall-time milliseconds and child-process count. Exact-boundary values pass; an estimate above any ceiling fails. These estimates are not runtime measurements or worst-case execution-time proofs.

## Regions and ownership trace

Regions form a forest. A borrow's region must be the resource region itself or one of its descendants. The verifier rejects unknown parents, cycles, duplicate identifiers and escaping borrow scopes.

Owned resources can be moved or dropped once. Borrowed resources cannot be moved or dropped. A borrowed resource carries an explicit `mutable_access` permission: shared borrowed resources cannot be written or mutably reborrowed, while mutable borrowed resources may be mutably reborrowed. Shared borrows permit reads but prohibit writes; a mutable borrow is exclusive and permits both reads and writes through that borrow. Owner writes are blocked while any borrow is active, and owner reads are blocked during a mutable borrow. Every borrow must end, identifiers cannot be reused, and an owned resource marked `must_consume` must be moved or dropped exactly once.

**Important proof boundary:** ownership input is an ordered event trace. This verifies that trace's state transitions; it does not prove all paths of a control-flow graph, model alias sets beyond the supplied resource identifiers, insert cleanup paths, or establish a global affine/linear type system. A future CFG pass must generate or verify traces across every reachable exit before stronger borrow-checker claims are made.

## Interfaces

Python reference API:

- `SemanticObligationContract`
- `analyze_semantic_obligations(contract)`
- `verify_semantic_obligations(contract)`

Native C17 API:

- `include/reaper/semantic_obligations.h`
- `reaper_semantic_contract_verify(...)`

The C API returns one inferred effect bitmask per function in input order. Python returns deterministic function-ID-sorted effect tuples. Both APIs use the same v1 catalogue, target checks, budget dimensions, region model and linear ownership rules.

## Stable diagnostics

| Code | Meaning |
|---|---|
| `RPR-SEM-0001` | Invalid module, version or bounded integer |
| `RPR-SEM-0002` | Invalid target or ABI contract |
| `RPR-SEM-0003` | Unknown or malformed effect |
| `RPR-SEM-0004` | Invalid call graph or unresolved callee |
| `RPR-SEM-0005` | Missing transitive effect declaration |
| `RPR-SEM-0006` | Required effect lacks a grant |
| `RPR-SEM-0007` | Static estimate exceeds a resource ceiling |
| `RPR-SEM-0008` | Invalid or cyclic memory-region hierarchy |
| `RPR-SEM-0009` | Invalid ownership transition or borrow lifetime |

The C API uses `ReaperSemanticErrorCode` categories rather than embedding these textual identifiers in the ABI; the Python reference raises `SemanticObligationError` with the stable `RPR-SEM-*` code and field path.

## Verification

The Python and C regression suites cover positive recursive-effect closure, missing declarations, denied capabilities, unknown effects/callees, ABI mismatch, budget boundaries, shared/mutable borrow permissions, use-after-move, borrowed-resource move rejection, unbalanced/reused borrows, region escape/cycles and unconsumed owned resources.

The C17 implementation is a static validator, not an executor or OS privilege boundary. Neither API claims native backend parity, measured resource use, CFG-wide borrow safety or physical memory protection.
