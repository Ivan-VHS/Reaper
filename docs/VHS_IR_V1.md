# VHS-IR v1 — typed cross-language interchange contract

**Contract:** `vhs.ir.v1`  
**Semantic owner:** Reaper  
**Native verifier/host owner:** Pytyliki  
**Status:** v1 schema and a conservative Reaper-authored verifier foundation are present; full producer/backend conformance is not yet claimed.

## 1. Purpose and boundary

VHS-IR is the interchange representation between language frontends and verified target backends. It is not a universal source language, and it does not assume that different languages share integer overflow, exception, evaluation-order, memory, concurrency or lifetime semantics.

A frontend may lower only a subset it can prove compatible with the target operation. Unsupported constructs remain opaque, source-mapped and non-executable, or fail compilation. A visually similar operator is not enough to authorize a mapping.

The existing `reaper.ir.v1` basic-block format remains a distinct contract. VHS-IR does not silently change it or relabel legacy Python stack bytecode as the new interchange format.

## 2. Module structure

The v1 machine schema is `language-fabric/v1/ir.schema.json`. The Reaper-authored bootstrap verifier currently uses this bounded record model:

```text
Module = [
  "vhs.ir.v1", module_id, language_id, language_version,
  [source_id, source_byte_length],
  types, values, blocks, declared_effects, target_profile,
  [source_bytes, memory_bytes, step_budget, recursion_budget, wall_time_ms],
  entry_block_id
]
Type        = [type_id, kind, canonical_name, type_argument_ids, qualifiers]
Value       = [value_id, type_id, ownership, definition_block_id, definition_index]
Instruction = [id, opcode, result_value_id, operand_value_ids,
               effects, ownership, [source_start_byte, source_end_byte]]
Block       = [block_id, instructions, terminator]
Terminator  = [kind, operand_value_ids, successor_block_ids, effects, byte_span]
```

The JSON schema is the normative interchange shape. The compact Reaper bootstrap record is an implementation fixture, not a replacement for the JSON wire contract.

## 3. Verifier invariants in the initial executable subset

The Reaper-authored `selfhost/vhs_ir_core.rpr` rejects:
- missing module/language/source identity, unsupported schema and invalid source spans;
- duplicate type, value or block IDs, unresolved type arguments and unknown ownership;
- unknown operations, malformed operands and uses that are not defined earlier in the same block;
- operand/result type mismatches in the supported scalar operations;
- unknown or undeclared effects;
- invalid terminators, missing successor blocks and unreachable blocks;
- invalid target descriptors and source/step-budget violations.

The bootstrap subset admits only `const.i64`, `const.bool`, `const.text`, `copy`, checked signed-i64 arithmetic, `emit`, and basic jump/branch/return/throw/unreachable terminators. Checked arithmetic declares `panic`.

**Conservative boundary:** v1 verifier currently accepts same-block, earlier-definition value use only. It does not claim full cross-block SSA dominance, phi/block-parameter verification, full aggregate typing, concurrency/memory-model verification, target ABI lowering, or complete memory ownership analysis. Those require subsequent typed CFG and ABI conformance work.

The fixture `selfhost/vhs_ir.rpr` covers valid arithmetic and branches plus out-of-range spans, undeclared effects, low step budgets, missing CFG targets, unknown types and unreachable blocks. It is not marked as executed until a Reaper runtime/CI run provides evidence.

## 4. Source maps

Reaper's native C17 lexer now records the original UTF-8 byte start and end for each token. The expression AST carries byte spans through literals, unary and binary expressions; parenthesized roots include the opening and closing parentheses. AST JSON carries `source_bytes`, `byte_start` and `byte_end`.

The native expression lowering and FFI now pass the AST byte ranges into each native `ReaperIrNode`. The native IR verifier bounds every span against the module's original source byte length. The optimizer preserves these byte ranges during constant folding and fixed-point passes.

Line and column remain presentation coordinates; they are not substituted for byte offsets. UTF-16 editor projections remain a separate future SourceMap view.

## 5. Semantics-preserving lowering

`selfhost/vhs_lowering_core.rpr` defines a narrow first mapping for checked signed-i64 operations. A lowering request must carry:
- a verified adapter identity with manifest digest, signature-validation state and conformance result;
- exact input/output types;
- evaluation order;
- overflow and error model;
- required effects and original byte span.

The current rule set maps only checked signed-i64 add/subtract/multiply/divide to the matching checked VHS-IR opcodes with the `panic` effect. Wrapping, saturating, arbitrary-precision, trapping, unspecified-order or otherwise incompatible operations are rejected.

Unsupported source semantics can be emitted as an `OPAQUE` record with `executable=false`. That record preserves identity and provenance; it is not a runtime instruction. The Reaper fixture checks the positive path and rejects unverified adapters and semantic mismatches.

The proof record passed to these Reaper functions is a host-issued admission result. A Reaper helper is not itself a signature-verification or sandbox security boundary.

## 6. Native Pytyliki verifier

Pytyliki now has a separate C11 verifier API in `src/vhs_ir_verify.h` / `src/vhs_ir_verify.c`, exposed to the Language Host as `pl_vlf_ir_verify`. It uses caller-owned tables and fixed-size traversal storage; verification does not allocate memory.

The first native executable profile admits unit, signed i64, bool, text and opaque-foreign type records, but only a conservative instruction subset: scalar constants, copy, checked i64 arithmetic and emit. It checks:
- ABI headers and bounded table capacities;
- unique type/value/block/instruction identities;
- source byte spans and declared effects;
- value type, ownership and definition coordinates;
- earlier same-block value use only;
- operation-specific type/effect requirements;
- terminator shape, successor existence and forward-only CFG order;
- entry reachability and static memory/step/recursion/wall-time budgets.

The initial native CFG profile rejects loops, backward edges and cross-block value use. It does not claim dominance analysis, phi/block-parameter support, arbitrary aggregate ownership, exception interoperability or a complete target ABI proof. The CTest suite covers valid arithmetic/branch graphs and negative spans, effect/type mismatch, use-before-definition, missing successors, duplicate/unreachable blocks, back edges and budget failure.

## 7. What is not claimed

VHS-IR v1 does not yet provide:
- a complete frontend for every registered language;
- complete type inference/checking for all Reaper grammar productions;
- verified lowerings for Python dynamic objects, JavaScript coercion, C/C++ undefined behavior, Rust ownership, exceptions, coroutines, threads or foreign memory models;
- native code generation for all IR operations;
- a WASM runtime or general polyglot optimizer;
- proof that a parse, lowering or finite test establishes semantic equivalence.

A language becomes executable only after its adapter, semantics bridge, backend, sandbox, resource policy and conformance suite are all verified.

## 8. Acceptance gates

For every language/backend pair, the conformance suite must include positive, negative, malformed, boundary, differential and deterministic-replay cases. The suite compares values, errors, exit status, source maps, side effects and resource behavior for the declared supported subset. Unsupported constructs must reject or remain opaque; they must not fall through to a guessed translation.
