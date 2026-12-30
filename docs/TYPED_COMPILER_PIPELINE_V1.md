# Typed compiler pipeline v1

**Status: partial foundation with a separate native executable vertical slice.** This milestone adds Reaper-written canonical typed IR, source provenance, generic/interface contracts, a bounded HIR/MIR/LIR pass chain and aggregate ABI planning. The Reaper-authored selfhost object pipeline remains incomplete. Separately, `reaper_native_compile_expression_elf64` connects the C17 native expression frontend through verified HIR/MIR/LIR, Canonical Typed IR v1, verified target-specific x86-64 Machine IR v1, instruction encoding, ELF64 ET_REL and the in-tree static linker to a runnable Linux x86-64 ELF64 ET_EXEC. That route is limited to signed-i64 expressions and does not establish full-language AOT, target-neutral Machine IR or direct PE/COFF parity.

## 1. Canonical Typed IR, Span and SourceMap

Source: `selfhost/typed_ir.rpr`.

The v1 schemas are:

- `SPAN_V1`: source identity, one-based start line/column and end line/column.
- `TIR_NODE_V1`: stable node id, operation, type identity, effect list, Span, operand ids and payload.
- `SOURCE_MAP_V1`: source identity plus exactly one `SOURCE_MAP_ENTRY_V1` per typed node.
- `TIR_MODULE_V1`: module identity, source name, type table, typed nodes and SourceMap.

The verifier rejects duplicate node ids, missing or duplicate provenance, mismatched source names, malformed spans and dangling operand ids. HIR and MIR preserve the exact Span value and SourceMap entries.

**Boundary:** the existing bootstrap token contract stores `[kind, lexeme, line, column]`; byte offsets are not present. The current Span schema therefore preserves source line/column coordinates and does not invent byte positions. Parser-to-TIR semantic normalization is not yet wired into the main compatibility frontend.

## 2. Generics, constraints and interfaces

Source: `selfhost/generic_types.rpr`.

Implemented contracts include generic parameter lists, interface-name bounds, exact arity/default binding, bound satisfaction against explicit implementation records, structural substitution through pointer/array/distinct descriptors, interface method-signature checking and associated-type presence checking.

**Boundary:** inference, overload resolution, superinterface closure, associated-type substitution, variance, recursive constraint solving, generic parser syntax and native monomorphization are not complete. Interface conformance is descriptor-level validation, not proof that executable method bodies exist.

## 2.1 Bounded CFG dominator primitive

A reusable CFG dominance primitive is provided by `selfhost/cfg_dominance.rpr` and the caller-workspace C17 API in `include/reaper/cfg_dominance.h` / `src/cfg_dominance.c`. It computes deterministic dominator sets for reachable graphs of up to 256 blocks and rejects duplicate IDs/edges, unknown successors, unreachable blocks and insufficient native workspace.

**Integration boundary:** this primitive is not yet wired into the legacy `reaper.ir.v1` or `selfhost/vhs_ir_core.rpr` verifier, nor does it make the compiler's Typed IR/SSA pipeline complete. VHS-IR v2 value-use validation and block-argument verification remain separate integration gates.

## 3. HIR, MIR and LIR

Source: `selfhost/typed_lowering.rpr`.

The pass chain is explicit:

`TIR_MODULE_V1 -> HIR_MODULE_V1 -> MIR_MODULE_V1 -> LIR_MODULE_V2`.

The implemented linear operation subset includes constants, copies, add/subtract/multiply, compare, calls, field loads/stores, aggregate construction, phi placeholders and return. MIR-to-LIR assigns deterministic virtual registers, resolves only prior value definitions, carries the exact SourceMap and binds LIR to a validated platform whose process ABI is declared. `LIR_NODE_V2` also retains the typed effect set; v1 did not, so the contract is explicitly versioned rather than silently changing the v1 record.

`lowering_contract_validate(typed, hir, mir, lir, platform)` is the cross-stage gate. It validates each stage independently, then checks exact module/source/type-table identity, SourceMap identity and ordering, node count and node identity, operation mapping, type/effect/Span/payload preservation and deterministic operand/output register mapping. `lower_typed_pipeline` does not return a successful result until this gate passes; its result envelope is `LOWERING_RESULT_V2`.

**Boundary:** this is not a complete CFG/SSA implementation. Branch/switch construction, dominance, phi elimination, optimization, liveness, register allocation, spilling, stack frames, instruction encoding and a final machine-code emitter remain incomplete. A profile-only DAK target is rejected before ABI-dependent LIR is produced.

### 3.1 Host C17 source emission from Canonical Typed IR

The native backend now consumes `ReaperTypedIrModule` directly through
`reaper_backend_host_c17_emit_typed_ir`. It first runs the canonical Typed IR
v1 verifier and only then emits bounded C17 source. Its advertised subset is
exactly `CONST_I64`, `ADD_I64`, `SUB_I64`, `MUL_I64` and `COPY`, ending in
a `RETURN` terminator.

The first target shape is intentionally narrow: one parameter-free function,
one basic block and an `i64` return. Unsupported signatures, CFG shapes,
malformed source maps and insufficient output capacity fail closed. Generated
arithmetic checks signed overflow before mutation and leaves the caller's
result untouched on failure. A deterministic golden fixture is compiled and
executed by the native test target.

**Boundary:** this emits portable C17 source, not machine code or an object
file. The host C compiler still owns code generation and process ABI. Branches,
multiple functions, parameters, aggregates, floating-point operations,
register allocation, object writing, linking and loading are not claimed by
this increment. The Python reference runtime and the broader Typed IR model
remain unchanged.

### 3.2 Direct x86-64 machine-code emission from verified Typed IR

A separate experimental backend slice now consumes the same Canonical Typed IR v1 C API directly and writes x86-64 instruction bytes into an ELF64 ET_REL object through the existing ELF64 object writer. It does not emit C17 or invoke an assembler.

The exact supported shape is one parameter-free function, one basic block, a RETURN terminator and i64/u32 scalar values. Implemented operations are const.i64, add/sub/mul.i64, const.u32, add/sub/mul/div.u32 and copy. Checked arithmetic failures return a non-zero entry status without writing the result pointer.

The implementation is in include/reaper/native_x86_64_backend.h and src/native_x86_64_backend.c. Its qualified target is x86_64-unknown-linux-gnu with a System V AMD64 C-facing entry adapter. It is independent of the custom DAK DABI64 LIR-to-assembly backend.

**Boundary:** this is a direct IR-to-object vertical slice, not yet a whole-source .rpr compiler route. It does not add complete CFG/SSA, dominance, phi/block-argument resolution, multiple functions, parameters, calls, general ABI classification, register allocation, spill code, linker invocation, loading, DWARF, AArch64 or E2K. Unsupported inputs fail closed. Focused tests validate ELF identity, deterministic object output and negative cases; native execution and linker integration remain separate acceptance gates.

## 4. Native aggregate ABI classification

Source: `selfhost/native_abi.rpr`.

The v1 classifier returns versioned plans, not executable call sequences:

- SysV AMD64 accepts caller-supplied per-eightbyte `INTEGER`/`SSE` classes for aggregates up to 16 bytes, with memory fallback for larger or explicitly unaligned aggregates.
- Microsoft x64 classifies 1/2/4/8-byte aggregates as direct GPR values and other sizes as indirect caller storage.
- AAPCS64 recognizes declared homogeneous `f32`/`f64` aggregates of one to four elements, otherwise uses direct GP passing up to 16 bytes and indirect passing above that.

The `native_abi_lower_aggregate` pass expands the selected policy into explicit byte-offset pieces (SysV eightbytes, AAPCS64 HFA/GP chunks, or an indirect pointer). The result still explicitly remains `register_assignment_and_stack_frame_pending`.

**Boundary:** SysV field merging and class derivation are not yet computed from actual aggregate field trees; SSEUP, x87, vectors, variadic rules, platform-specific coercions, hidden parameters, register exhaustion/spills, stack alignment and final call/return sequences are not implemented. These are ABI planning primitives, not full ABI conformance.

## 5. ELF64/PE32+ object writer, linker and loader

Source: `selfhost/object_pipeline_contract.rpr` for the Reaper-authored selfhost route. The separate C17 expression-to-ELF64 path is documented in [Direct source-to-executable native AOT v1](REAPER_NATIVE_AOT_TO_EXECUTABLE_V1.md).

The object request requires explicit target identity, matching format, architecture-specific machine identifier (ELF x86_64=62, ELF AArch64=183, PE/COFF AMD64=34404), declared process ABI, section and symbol metadata. Link requests reject mixed targets and unverified object inputs. Loader requests require a linked artifact for the exact target and an independent integrity-verification result.

**Status for this selfhost contract: planned.** The `object_write_elf64`, `object_write_pe32_plus`, `link_executable` and `load_executable` entrypoints intentionally return stable diagnostics instead of placeholder bytes or unsafe execution. The separate C17 native expression route has its own ELF64 writer/linker path; it does not make these selfhost entrypoints executable or implement a Reaper-native PE writer. ELF headers/sections/symbols/relocations, PE/COFF sections and relocations, symbol resolution, relocation application, executable serialization, import resolution, memory mapping and entrypoint transfer do not yet exist.

**Separate host-AOT capability:** the checked C17 AOT subset can produce a Windows x64 PE32+ console executable through an installed MinGW-w64 C compiler/linker (`reaper build source.rpr --target windows-x64 -o app.exe`). The external toolchain owns COFF/PE output and linking; the Reaper-native `object_write_pe32_plus` entrypoint remains planned. The AOT target verifies the PE signature, AMD64 machine, PE32+ optional header and executable-image structure before publishing the file. This does not imply a direct Reaper PE writer or a general Windows machine-code backend.

## 6. Real target-runtime checks

Workflow: `.github/workflows/typed-compiler-pipeline.yml`.

The workflow runs the Reaper-source conformance modules, then compiles `examples/native_target_runtime_smoke.rpr` through the existing scalar C17 AOT backend and executes the resulting host binary on Linux, macOS and Windows runners. The native source is Reaper; Python is only the repository's existing CLI/reference runner and process harness.

**Boundary:** this is real host-native scalar execution. It does not prove the new typed aggregate ABI classifier, generated ELF/PE artifacts, cross-target execution, DAK runtime compatibility, or cross-compilation to a different target. Those require the corresponding writer/linker/runtime implementation and target-native test fixtures.

## Acceptance commands

```sh
python -m reaper selfhost/typed_ir_tests.rpr
python -m reaper selfhost/generic_types_tests.rpr
python -m reaper selfhost/typed_lowering_tests.rpr
python -m reaper selfhost/native_abi_tests.rpr
python -m reaper selfhost/object_pipeline_tests.rpr
python -m reaper --check examples/native_target_runtime_smoke.rpr
python -m reaper examples/native_target_runtime_smoke.rpr --native build/native-target-smoke
./build/native-target-smoke
```

The dedicated workflow is the acceptance gate; a local source edit or a queued workflow is not a passing result.

## 7. Atomic backend engineering contract

The twenty Ivan-VHS/Vyunенко formulations for atomic, element-oriented, component, microstructural, incremental, precise, contract-driven, IR-first and holistic development are **one engineering doctrine, not twenty parallel subsystems**. Reaper enforces them as six backend invariant families. Each family has one owner, a machine-checked boundary and a negative conformance fixture.

| Invariant | Backend law | Enforcement |
|---|---|---|
| **A — Atomic representation** | Every node is a complete, uniquely identified operation with a known opcode, exact arity and explicit value/result behavior. | `typed_ir_validate`; malformed shapes and unsupported operations fail closed. |
| **S — Semantic consistency** | Linear operands refer only to prior value definitions; operation type relations hold; inherited effects cannot disappear. | `typed_ir_validate`; diagnostics `RPR-TIR-0017`–`RPR-TIR-0024`. |
| **P — Provenance and identity** | Module/source identity, node ordering, Span and exactly one SourceMap entry remain stable across all stages. | Typed IR, HIR, MIR and LIR validators plus cross-stage identity checks. |
| **X — Transformation compatibility** | A lowering pass may change representation/opcode only through an explicit mapping; it may not change node meaning or silently drop type, effects, payload or source data. | `lowering_contract_validate`; the typed/HIR, HIR/MIR and MIR/LIR edges have separate diagnostics. |
| **T — Target isolation** | Target-specific LIR requires a validated target and declared process ABI. Virtual registers are deterministic and may only consume prior definitions. | `platform_validate`, `platform_process_abi_declared`, `lir_validate`; profile-only DAK stays blocked. |
| **V — Verifiable evolution** | Public record changes are versioned; each accepted increment has a positive and negative Reaper-native conformance fixture and CI entry point. | `TIR_MODULE_V1`, HIR/MIR v1, `LIR_MODULE_V2`, `LOWERING_RESULT_V2` and the typed compiler workflow. |

### Mapping the development principles

| Principle and development form | Enforced invariant |
|---|---|
| Непротиворечивость — Atomic Development | A, S |
| Совместимость — Element-oriented Development | A, X |
| Согласованность структур — Minimum Unit Principle | A, P |
| Системная целостность — Microstructural Development | P, S |
| Логическая совместимость — Component Development | S, X |
| Архитектурное единство — Fine-grained Development | X |
| Структурная согласованность — Decomposition Development | A, P |
| Семантическая непротиворечивость — Incremental Development | S, V |
| Функциональная совместимость — Precision Development | X, T |
| Синхронизированность — Element-modular Development | P, X |
| Унифицированность — Microarchitectural Design | A, X |
| Гармонизированность — Contract-oriented Development | S, X |
| Взаимосвязанность — Locally isolated Development | X, T |
| Системная синхронность — Single-purpose Development | P, X |
| Методологическое единство — Minimum-sufficient Implementation | A, V |
| Концептуальная целостность — Semantically atomic Design | A, S |
| Интероперабельность — Element-by-element Engineering | T, X |
| Согласованность контрактов — Micro-level System Engineering | P, S |
| Кросс-компонентная совместимость — Detailed Component Design | P, X |
| Глобальная непротиворечивость — Atomic-incremental Engineering | P, S, V |

### Compatibility and scope rules

- Typed IR, HIR and MIR keep their v1 node envelopes. LIR changes to v2 because effect metadata is now part of the executable backend contract; consumers must reject `LIR_MODULE_V1` rather than interpret it as v2.
- The stage gate is intentionally linear. It proves prior-definition ordering for the implemented linear subset; it does **not** prove CFG dominance, branch-sensitive SSA, phi elimination or general control-flow correctness.
- `LIR_MODULE_V2` remains a target-bound virtual-register representation. It is not machine code, an object file, a linker input or proof of executable native lowering.
- The typed lowering conformance workflow already selects `selfhost/typed_ir.rpr`, `selfhost/typed_lowering.rpr` and `selfhost/*_tests.rpr`; no parallel CI framework is needed.
- No profile, plan, documentation row or passing schema validator upgrades a capability's maturity status. Runtime/code-generation claims still require the corresponding backend implementation and target execution evidence.
