# librpr_core — native foundation v1

**Status:** integrated native foundation; not a total interpreter replacement.

## Purpose

Expose one linkable C17 core target without copying or weakening native subsystems that already exist in Reaper. The Unix static artifact is `librpr_core.a`; the CMake target is `reaper_rpr_core`, with the compatibility alias `librpr_core`.

The public aggregation header is `include/reaper/rpr_core.h`. Its `rpr_core_query_info` function reports the exact native API surfaces included by this version.

## Reuse map

| Total Replacement Spec area | Existing Reaper implementation used by v1 | Current boundary |
|---|---|---|
| Memory arenas | `include/reaper/memory.h`, `src/memory.c`, target `reaper_memory` | Bounded arenas, allocator ownership, marks/rewind, telemetry, secure wipe and typed borrowed views already exist. Do not add a second arena implementation. |
| Types and values | `typed_ir.h`, `typed_ir_v2.h`, `strict_types_v1.h` | Typed IR verification, ownership/effect metadata validation and checked fixed-width domain types exist. A general interpreter value model is not implied. |
| Lexer/parser/AST | `lexer.h`, `ast.h`, `lexer.c`, `parser.c`, `program_parser.c` | Native C17 lexer and expression/program parsing exist. The expression parser can allocate into `ReaperArena`. |
| Compiler stages | `compiler_pipeline.h`, `compiler_pipeline.c`, `hir.c`, `mir.c`, `lir.c`, `native_backend` | Native expression-to-C17 source emission and the separate HIR/MIR/LIR path exist. The expression emitter is explicitly a subset, not a full .rpr compiler. |
| Public entry point | `facade.h`, `facade.c`, target `reaper_facade` | The existing facade is reused as the single command entry point. |
| Interpreter/evaluator | No complete general-purpose C17 AST evaluator is exposed by the inspected public API | Not implemented by this integration. Do not claim `rpr_eval`, full runtime execution, or parity with the Python reference runtime. |
| .rpr config/test DSL | Existing `selfhost/*.rpr` and conformance fixtures | The language grammar in the repository is authoritative. The sample `module/pub fn/let/@test` grammar in the draft is not accepted as a new language contract by this change. |
| Build system | Existing top-level CMake/CTest and Makefile | Kept as the current tested build entry point. A Reaper-native build DSL is a later stage, after it can build itself and pass a clean bootstrap. |

## v1 build surface

`reaper_rpr_core` statically links the existing bounded-memory, typed-IR, strict-type, compiler-runtime, facade and native-backend targets. It intentionally adds no duplicate parser, allocator, IR verifier or runtime.

`RprCoreInfo.capabilities` is a build/API inventory:

- `RPR_CORE_CAP_BOUNDED_MEMORY_ARENAS`
- `RPR_CORE_CAP_TYPED_IR_V1_VERIFY`
- `RPR_CORE_CAP_TYPED_IR_V2_VERIFY`
- `RPR_CORE_CAP_NATIVE_EXPRESSION_EMISSION`
- `RPR_CORE_CAP_SINGLE_FACADE_ENTRYPOINT`

These bits identify linked APIs only. They are not a claim that all language constructs execute natively.

## Migration gates

1. **Native foundation (this change):** one aggregate C17 target; ABI inventory; tests proving arena-backed parsing and native expression emission are reachable through that target.
2. **Semantic parity:** specify the value model, integer overflow, floating-point behavior, calls, locals, control flow, allocation ownership and effects. Add positive, negative, malformed-input, boundary and deterministic differential tests against the reference implementation.
3. **Native evaluator:** implement and test the missing interpreter/evaluator over the canonical AST or verified IR. Keep execution budgets, call-depth limits and cancellation explicit.
4. **.rpr self-hosting:** make the self-host parser/compiler accept the repository's actual language grammar; run the same conformance fixtures through native and reference paths. Only then consider a Reaper-authored build/test configuration.
5. **Total cutover:** remove Python from compiler/runtime/CI execution only after parity, reproducible clean builds, package installation and rollback evidence pass. Preserve Python solely where it remains useful as non-runtime developer tooling, or where a staged compatibility oracle is still required.

## Draft issues that must be resolved before claiming completion

- The draft declares `rpr_interp_create` and `rpr_eval` but supplies no implementation, AST contract or evaluator semantics.
- Several Reaper DSL types and constructors used by the examples (`Type`, `ArenaHandle`, `BuildTarget`, and others) are not defined in the proposed files.
- The draft's `rpr_align_up` can overflow before masking; the existing arena implementation performs checked address/size arithmetic and should remain authoritative.
- `I32.MAX + 1` cannot be implemented as ordinary signed C addition: signed overflow is undefined in C17. The language must define wraparound and implement it through unsigned arithmetic, or define checked overflow and test that contract.
- Pointer size and alignment must come from the selected target ABI, not a hard-coded x86-64 assumption.
- A zero-cost FFI promise requires a documented calling convention, layout, ownership/lifetime rules and ABI tests; the annotation alone does not prove it.

## Verification

The new CTest target exercises the exported core inventory, arena-backed native parsing and C17 expression source emission. It does not test an interpreter because that subsystem is not yet implemented. The complete repository CTest/CI result must be recorded against the exact PR commit before this migration stage is accepted.
