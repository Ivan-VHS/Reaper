# Reaper basic-block IR v1

**Contract:** `reaper.ir.v1`  
**Implementation:** [`selfhost/ir.rpr`](../selfhost/ir.rpr)  
**Machine schema:** [`language/reaper_ir.v1.schema.json`](../language/reaper_ir.v1.schema.json)

## 1. What this contract describes

This is the Reaper-authored, target-neutral basic-block IR currently present in the repository. It is distinct from the Python VM's stack-bytecode IR (`reaper/ir.py`) and from the C17 native compiler's internal lowering. Those three paths are **not yet one shared pipeline**.

The existing Reaper verifier is executable source code and checks structural and control-flow invariants. This document and JSON Schema formalize its current record shape; they do not claim that a parser/typechecker emits this IR or that native AOT consumes it.

## 2. Records

The current module record is:

```text
Module = ["reaper.ir.v1", module_name, entry_block_id, blocks]
Block = [block_id, instructions]
Instruction = [opcode, destination, operands, result_type, span]
Span = [start, end]
```

- `module_name` is non-empty text.
- `entry_block_id` identifies one block in `blocks`.
- Block IDs are non-negative integers and unique within the module.
- Each instruction has a known opcode, a result-type name and a half-open source span.
- Non-terminators have a destination name. Terminators have `nothing` as the destination.
- `jump` operands are `[target_block_id]`.
- `branch` operands are `[condition, true_block_id, false_block_id]`.
- `return` operands are empty or contain one returned value.

The supported opcode catalog in this bootstrap version is `const`, `copy`, `add`, `sub`, `mul`, `div`, `mod`, `compare`, `call`, `load`, `store`, `jump`, `branch`, `return`, `emit`, `drop`, `alloc` and `free`.

## 3. Verifier invariants

The Reaper-native verifier enforces:

1. A module has the exact schema tag, a non-empty name, at least one block, and an existing entry block.
2. Block IDs are unique and non-negative.
3. Every block is non-empty and contains exactly one terminator, as its final instruction.
4. Every instruction has a known opcode, non-empty result-type string and a valid half-open span within the supplied source length.
5. Terminators have no destination; non-terminators have one.
6. The currently specified operand arities are checked: `const`/`copy` take one operand; arithmetic/comparison take two; `jump` takes one; `branch` takes three; `return` takes at most one; `emit` takes one.
7. Every CFG successor refers to an existing block.

The verifier also exposes reachability and unreachable-block counting. Unreachable blocks are reported as analysis data rather than rejected; dead-code policy belongs to a later pass.

## 4. Current v1 limitations

The serialized module record does not yet include a source ID or source length. The validator receives source length as an external argument. Span coordinates are codepoint offsets from the bootstrap AST, not canonical UTF-8 byte offsets or UTF-16 editor positions.

The record does not yet carry a typed operand algebra, explicit effects, ownership/region facts, calling convention, target ABI or source-map identity. Type names are strings. The verifier checks record structure and control flow; it is not a type/effect verifier and does not prove SSA dominance or data-flow correctness.

These are known limits, not implied guarantees. A self-contained, typed, source-mapped interchange IR requires a versioned successor contract and adapters.

## 5. Migration policy

- Keep the existing Python stack IR as a legacy VM input during migration; do not relabel it as this IR.
- Add a deterministic Reaper-authored AST/Typed-AST-to-`reaper.ir.v1` producer.
- Extend the record in a versioned successor when source identity/length, typed operands, effects, ownership or ABI facts become mandatory; do not silently change v1 arrays.
- Make the shared verifier the acceptance gate for every producer and consumer.
- Adapt the native C17 backend to consume verified IR before advertising shared-backend parity.
- Preserve AST/IR fixtures and compare VM/native output, errors, ordering and observable side effects for every supported feature.

The full status and next implementation gates are tracked in [the Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## Versioned resource successor

Do not append resource ownership fields or filesystem/database opcodes to the v1 array schema. The additive successor is `reaper.resource-ir.v2`, with typed resource descriptors, explicit effects, memory/effect tokens and cleanup scopes. It is an architecture contract until a producer, verifier and native consumer are implemented.

See [Resource Handles, File I/O and SQLite Runtime v1](RESOURCE_HANDLE_IO_SQLITE_IR_RUNTIME_V1.md) and [the machine schema](../schemas/reaper.resource-ir.v2.schema.json).
