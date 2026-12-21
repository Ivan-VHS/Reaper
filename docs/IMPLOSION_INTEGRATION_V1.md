# Reaper Implosion Integration v1

**Status:** implemented C17 optimizer API; source-language and serialized-IR integration remain separately gated  
**Canonical concept:** controlled inward consolidation  
**Owner:** Reaper optimizer / verified native C17 IR  
**Scope:** the linear, typed value `ReaperIrModule` declared by `include/reaper/ir.h`

## 1. Definition

In Reaper, **implosion** is a controlled reduction of representational spread toward the values that determine an observable result. It is a compiler-engineering metaphor, not a claim about physical collapse and not a lossy compression format.

A program representation becomes denser when redundant or unreachable pure values are removed, surviving dependencies are brought into a compact sequence, and every reference is remapped without changing meaning.

The governing rule is:

> Reduce representation, never reduce the program's contract.

The pass must preserve the result, typed operations, dependency order, source spans, verifier acceptance and the explicit boundary between total pure computation, checked failures and effects.

## 2. Four invariants

1. **Concentration.** Retain only values that contribute to an observable result.
2. **Structural integrity.** Every surviving operand reference must point to the same logical dependency after remapping.
3. **Minimal sufficient representation.** Remove dead pure nodes without rewriting a live operation into a different operation.
4. **Reversibility of diagnosis.** Preserve source line, column and byte-span data so diagnostics can still point to the original source.

The pass does not reorder instructions, reassociate arithmetic, change integer overflow behavior, erase source locations, infer effects, or claim lower machine-code size or faster execution without measurement.

## 3. Implemented C17 mechanism

The native C17 optimizer exposes two functions from `include/reaper/optimizer.h`.

### `reaper_ir_implode`

This pass:

1. verifies the input module;
2. requires exactly one `RETURN`, at the final node;
3. marks the return value and its transitive dependency closure;
4. computes the result type selected by `RETURN` and conservatively roots every node that its typed executor cannot execute, so existing unsupported-opcode diagnostics remain observable;
5. walks the verified, topologically ordered IR in source order;
6. copies live nodes into a compact workspace and remaps operand indexes;
7. verifies the compacted module;
8. copies the verified result to caller-owned output storage.

The algorithm is iterative and bounded by the number of input nodes. It uses heap workspaces rather than variable-length stack arrays. Exact in-place operation is supported because the pass completes analysis and verification in separate storage before copying the result.

### `reaper_ir_optimize_executable`

This is the composed executable path:

```text
verified input
    -> checked fixed-point constant folding
    -> implosive live-value compaction
    -> final IR verification
    -> compact executable IR
```

The caller receives the existing `ReaperOptimizationReport` plus a separate `removed_nodes` count. The removal count is structural evidence only; it is not a performance benchmark.
The existing fixed-point folder reports a diagnostic and returns failure when it encounters a constant expression that itself overflows, divides by zero or uses an invalid shift count. The composed API does not suppress that diagnostic or emit a misleading compact module. The standalone `reaper_ir_implode` pass preserves such checked operations as observable roots when they are already present in a verified executable module.

## 4. Current safety boundary

The current native C17 IR has no general I/O or state-write instructions, but it does contain checked arithmetic whose evaluation can produce an observable runtime error. It also has separate typed executors: an otherwise valid node with a value type unsupported by the executor selected by `RETURN` produces an observable unsupported-opcode error. Therefore, the pass is not allowed to discard every unused result: it preserves **all potentially trapping checked operations as roots**, together with their operand dependencies, even when those results do not reach `RETURN`. The current conservative may-trap set includes signed and unsigned checked arithmetic, signed negation and shifts. Nodes whose type differs from the `RETURN` value type are also retained as diagnostic roots, together with their dependencies. Constants, bitwise operations and bitwise-not are removable only when they are total for the selected executor and are not needed by a live or diagnostic root.

The pass fails closed for opcodes without an explicit preservation rule. When effectful instructions are introduced, their effects must become observable roots before the pass can accept them. At minimum, future roots must cover externally observable I/O, state writes, allocation and release, volatile or atomic operations, calls with unknown effects, and control-flow terminators. A future proof pass may relax conservative retention only when it can establish that a checked operation cannot fail for the actual operands.

The following are not permitted:

- removing an instruction because its result is unused when its effect is unknown;
- collapsing an error-producing operation when doing so changes whether or when the error occurs;
- changing overflow, division-by-zero or shift-count behavior;
- dropping source spans or debugging identity;
- treating a verifier or parser's acceptance as proof of runtime equivalence.

## 5. Representation boundary

This C17 API operates on the native `ReaperIrModule` in `include/reaper/ir.h`. It is **not** the serialized `reaper.ir.v1` basic-block contract, the Python VM stack-bytecode IR, or the complete .rpr language pipeline. These paths are documented separately in [Reaper basic-block IR v1](REAPER_IR_V1.md) and [Compiler Pipeline v1](COMPILER_PIPELINE_V1.md).

No source-language keyword such as `implode` is introduced by this work. No new operator glyph, ABI, serialized record, runtime behavior or compatibility promise is implied.

## 6. Verification contract

The native optimizer regression suite covers:

- retained transitive dependencies and deletion of unused total pure nodes;
- preservation of unused checked division-by-zero and overflow operations as observable failures;
- preservation of nodes incompatible with the selected typed executor, including the original diagnostic location and message;
- identical execution result before and after compaction;
- preserved source spans and valid remapped references;
- exact in-place operation;
- rejection of missing, multiple or non-terminal `RETURN` nodes;
- rejection when output capacity is insufficient;
- the composed constant-folding-plus-implosion path.

The build's `native-optimizer` CTest target is the acceptance gate. The full repository CI remains authoritative for integration and platform coverage.

## 7. Broader engineering use
### Canonical documentation policy

The broader documentation and architecture work follows the repository's [Documentation Compression and Integrity Standard](DOCUMENTATION_COMPRESSION_STANDARD.md): increase information density without losing unique behavior, assumptions, evidence, exceptions, constraints, risks or recovery paths. The C17 IR pass below is a separate executable algorithm; documentation compression is not a substitute for semantic verification.


The same design principle may guide Reaper's documentation and module architecture, but those changes must remain reviewable and evidence-based:

- one canonical owner for each semantic contract;
- duplicate explanations replaced by links to the owner;
- compatibility adapters retained when they carry real migration behavior;
- source maps, diagnostics, tests, error behavior and safety constraints kept intact;
- optimization measured against a reproducible baseline rather than described as inherently faster.

This broader use is a governance principle, not an additional compiler optimization pass.

## 7a. Related domain model

The corresponding Kungen chapter applies the same abstract discipline to movement quality, attention and reversible completion: [Kungen — Implosive Organization](https://github.com/Ivan-VHS/Kungen/blob/main/docs/method/implosive-organization.md). This is a conceptual crosswalk only; the Kungen method is not a compiler specification, and the Reaper pass is not a physical or martial technique.

## 8. Acceptance and extension gates

The C17 pass is implemented in this branch. Before extending it to CFG, typed HIR, the serialized IR or the executable source pipeline, require:

1. explicit effect and control-flow representation;
2. dominance / def-use validation appropriate to that IR;
3. a versioned pass contract with preconditions and preserved invariants;
4. independent before/after execution or differential conformance evidence;
5. source-map and diagnostic parity;
6. negative tests proving that observable operations are never removed.

The implementation claim is limited to the native linear C17 value IR, with conservative preservation of checked runtime failures and typed-executor diagnostics.
