# Reaper self-hosting compiler and backend architecture v1

**Contract:** reaper.compiler-backend/v1  
**Status:** target architecture and migration contract; not an implementation-completion claim  
**Language authority:** Reaper Semantic Core and its versioned conformance corpus  
**Compiler source owner:** Reaper  
**Native mechanism/evidence partner:** Pytyliki  
**Primary native system target:** x86-64, including DAK DABI64  
**Compatibility rule:** existing v1 programs and public contracts are preserved until a versioned migration proves parity

## 1. Executive decision

Reaper is the general-purpose systems language in the Ivan-VHS ecosystem and the language that must become self-hosting. The compiler, language services, semantic analysis, IR construction, verification, optimization, bytecode generation and target planning are to be authored in Reaper.

The architecture has one normative semantic model and one verified, target-independent compiler IR. The bytecode VM and native machine backends are separate consumers of that same verified IR. They must not independently reinterpret source syntax or invent their own type, evaluation-order, error, ownership or effect rules.

The backend is a pipeline, not a code-generation function:

Source → tokens → syntax AST → resolved AST → Typed IR → HIR → SSA MIR → verified MIR → optimized MIR → target LIR → ABI lowering → machine instructions → object file → linker → executable/runtime.

Every transition has a versioned input/output contract, a verifier, source provenance and a conformance gate. A backend that does not implement a feature must reject it with a stable diagnostic before emitting an executable artifact.

Self-hosting is complete only when a Reaper-authored compiler can compile itself through a deterministic bootstrap chain and the resulting compiler passes the same semantic corpus as the seed compiler.

## 2. Scope and repository language ownership

The phrase "rewrite every language on itself" must not turn every domain notation into an unnecessary general-purpose language. Self-hosting is appropriate for a language capable of expressing its own compiler. Restricted DSLs should be implemented by the canonical language/runtime that owns their semantics.

| Repository / source form | Actual role | Canonical implementation owner | Required destination |
|---|---|---|---|
| Reaper, .rpr | General-purpose systems language | Reaper | Self-hosted compiler, VM, language services and native backend |
| OPlague, .opl | Declarative, read-only device/package inspection DSL | Reaper owns language semantics; Pytyliki/platform adapters own bounded native inspection mechanisms | Reaper-authored lexer, parser, type checker and closed interpreter; no arbitrary host evaluation |
| Kaskad K3 notation | Canonical positional numeral syntax and exact mathematical domain | Reaper owns mathematical semantics; Pytyliki provides independent bounded verification | Reaper parser/operators and Pytyliki conformance/evidence implementation |
| Pytyliki Iron Syntax v2 | Line-oriented record syntax; no execution semantics | Pytyliki | Keep a bounded C11 parser/validator; do not invent a VM or general compiler |
| DAK kernel | Operating-system kernel, not a programming language | DAK native C11 and x86-64 assembly; Reaper owns policy contracts | Compile Reaper policy to verified contracts; the kernel remains the only hardware-effect authority |
| VentuSample | Native audio application and DSP | Existing native C/C++ ownership | Keep DSP and host UI native; Reaper may describe deterministic workflows but does not replace Qt or the audio host |
| NOO TAH JavaScript integration | External JavaScript execution boundary | Official Node.js runtime | Keep an explicit Node boundary; do not build a JavaScript engine inside Reaper |

Rust, Go and Zig in the preceding comparison are external design references, not repositories owned by this workspace. This architecture does not claim to rewrite their upstream compilers. It uses their documented trade-offs as design evidence for Reaper.

### 2.1 Rules for DSLs

- OPL remains intentionally declarative: workspace, read-only policy, inspect declarations, evidence predicates and report selection. No loops, arbitrary functions, shell execution, dynamic host calls, driver loading or mutation are added merely to make OPL self-hosting.
- The K3 notation remains a formal numeral language, not a second general-purpose runtime. Exact arithmetic and domain operations belong to Reaper; independent C11 verification belongs to Pytyliki.
- Iron Syntax v2 remains a structural record format. Parsing a record does not authorize execution, device access or code generation.
- A DSL's compiler/interpreter is written in its canonical implementation language. The DSL does not need to implement its own parser unless that is genuinely part of the language's purpose and expressive power.

## 3. Observed baseline and non-claims

The following components already exist, but they are not one complete backend:

| Existing component | Observed state | Missing integration |
|---|---|---|
| Reaper-native compiler pipeline | Lexer/parser, top-level resolution/type checks, Typed AST, HIR, one-block IR verification, constant folding and DCE for a bounded straight-line slice | Full lexical resolution, functions, closures, control-flow CFG, complete effects and complete grammar |
| Typed IR / HIR / MIR / LIR modules | Versioned source provenance and a bounded linear lowering chain | Complete CFG/SSA, dominance, phi/block-argument resolution, optimization, register allocation and final machine emission |
| C17 native compiler | Connected frontend through HIR/MIR/LIR to DAK DABI64 assembly for a bounded scalar subset; the host C17 Typed IR emitter also lowers one verified single-block i64/u32 function with typed i64/u32 parameters | Multi-function linking, source-level `craft` body/call integration, collections, strings, captures, generic monomorphization, ownership/drop, complete runtime calls, direct object writer and linker |
| Scalar AOT compatibility path | A Python-hosted path that emits C17 and delegates to a host C compiler | It is not a self-hosted or direct native backend and must not be the final production path |
| Backend Foundations registry | Reaper-authored catalog and dependency validation for backend contracts | The registry does not implement the mechanisms or imply compiler bindings |
| Bytecode VM | Separate execution path with its own existing representation | It must consume bytecode derived from the same verified canonical IR as native compilation |
| DABI64 and aggregate ABI planners | Versioned ABI contracts and bounded aggregate classification | Full argument/return assignment, register exhaustion, stack frames, relocations and target-qualified end-to-end parity |

The architecture must not erase these honest boundaries. A parser recognizing a construct does not mean the type checker accepts it; an IR record describing an operation does not mean the VM or a machine backend can execute it; a backend registry entry does not mean its mechanism is available.

## 4. Architectural invariants

1. **One semantic authority.** Semantic Core plus the machine-readable contract and conformance corpus define language behavior. No backend is allowed to redefine it.
2. **One canonical typed representation.** All execution backends consume the same verified target-independent IR version.
3. **No silent semantic fallback.** Unsupported operations, targets, ABIs or runtime features fail closed with stable diagnostics.
4. **Source provenance is never discarded.** Every source-derived IR node and machine-code range retains source identity and a traceable origin.
5. **Effects are explicit.** I/O, allocation, panic, unsafe operations, MMIO, IRQ, DMA, process control and network effects cannot be reordered as pure computations.
6. **Resource cost is visible.** Allocation, ownership transfer, calls, copies, bounds checks and runtime dispatch are explicit in the IR or in a documented target-lowering decision.
7. **Optimization preserves observable behavior.** Evaluation order, error behavior, memory effects, volatile operations and capability checks are part of the proof obligation.
8. **Reproducibility is required.** The same source, compiler revision, target profile, dependency lock and build options produce deterministic intermediate artifacts and, where supported, deterministic objects.
9. **No premature deletion.** Python/C17 compatibility paths and old bytecode formats remain until the migration gates below pass.
10. **No claim without evidence.** Feature status is based on clean-checkout tests and target execution, not on a roadmap, registry entry or schema alone.

## 5. Canonical compiler pipeline

### 5.1 Source manager and diagnostics

The source manager owns immutable source snapshots identified by a stable SourceId and content digest.

Canonical coordinates are UTF-8 byte offsets, half-open: [start, end). Line and column positions are derived from a line-start index. LSP UTF-16 positions are projections at the editor boundary and are never used as compiler-internal offsets.

Each diagnostic contains:

- stable code, severity and phase;
- primary SourceId and byte span;
- zero or more labelled secondary spans;
- deterministic message arguments and structured notes;
- optional machine-readable fix-it edits;
- related expansion/origin information for generated nodes.

The compiler must never fabricate byte offsets from code-point or display-column positions. The existing line/column bootstrap spans remain a legacy input until the lexer and all consumers emit canonical byte spans.

### 5.2 Lexer and parser

The lexer is deterministic and lossless with respect to source identity. It records token kind, normalized semantic value, original byte span and trivia/comment ranges. Numeric and string literals are parsed with checked bounds before semantic lowering.

The parser produces a versioned syntax AST that preserves grouping, source spans and recoverable syntax errors. Error recovery is local and bounded; it must not turn malformed input into executable nodes. A formatter may discard trivia only after consuming the same parser model.

The grammar is versioned independently from the token catalog. A reserved word is not executable syntax until it has a parser production, semantic rule, typed representation, backend support and conformance fixtures.

### 5.3 Resolution and semantic analysis

The frontend is split into deterministic passes:

1. module/package graph construction and import validation;
2. lexical scope construction and stable binding identity assignment;
3. name, visibility and overload resolution;
4. type inference and constraint validation;
5. generic/interface checking and specialization planning;
6. effect inference and capability requirements;
7. ownership, borrow, region and drop analysis;
8. constant evaluation under a fuel/memory budget;
9. lowering into canonical Typed IR.

Each pass returns a structured result and never mutates the input tree in place. Pass output is immutable or uniquely owned. The verifier runs at every public pass boundary.

### 5.4 Typed IR v2: canonical interchange

Introduce a successor contract rather than silently changing existing TIR v1 or IR v1 records.

The proposed schema identifier is reaper.backend-ir/v2. It has these top-level records:

- Module: schema, stable module identity, compiler semantic version, source manifest, type table, constants, globals, imports, exports and functions.
- Source manifest entry: SourceId, content digest, encoding, byte length and source-map version.
- Type descriptor: stable TypeId, kind, canonical name, type arguments, field layout-independent metadata, mutability and representation attributes.
- Function: stable FunctionId, signature TypeId, parameters, return type, effect signature, linkage/visibility, attributes and basic blocks.
- Block: stable BlockId, typed block parameters, ordered instructions and exactly one terminator.
- Instruction: stable instruction ID, opcode, typed results, operands, explicit effects, optional memory/provenance attributes and source origin.
- Value reference: stable ValueId scoped to a function; a use must resolve to one definition or block parameter.
- Source origin: source span plus optional parent origin for macro expansion, desugaring or compiler-generated operations.

The interchange contract contains no host pointer, native register number or process-specific address. Target layout and ABI facts belong in a separately versioned TargetProfile and ABIPlan.

### 5.5 MIR and control flow

MIR is typed SSA with explicit control-flow blocks. Prefer block parameters and edge arguments as the canonical merge representation; a backend may materialize phi nodes internally. Every function has one entry block, explicit terminators and an explicit return contract.

The MIR verifier checks at minimum:

- unique module, function, block, instruction and value identities in their scopes;
- every block is terminated exactly once and terminators are final;
- every successor exists and every edge supplies the correct block arguments;
- every value use is defined and dominates the use;
- operand and result types agree with the opcode signature;
- return types and call signatures match;
- no illegal control-flow edge enters a protected scope;
- effects are sequenced and effect tokens merge correctly across control-flow joins;
- memory operations carry valid alignment, address-space and mutability facts;
- ownership transfers, borrow regions and drops are balanced;
- source origins resolve to the source manifest;
- unsafe and privileged operations have an explicit unsafe/effect/capability boundary.

A structurally valid JSON object is not a verified IR module. The Reaper verifier is normative; schema validation is only the first structural check.

### 5.6 Effects and observable order

Effect domains are explicit and versioned. The initial core vocabulary is:

- alloc, free, drop;
- io, filesystem, network;
- panic;
- unsafe;
- mmio, irq, dma;
- process, clock;
- synchronization, atomic.

Pure instructions have no effect token. Effectful instructions consume and produce tokens for the domains they touch. A call's effect set is the checked union of its declared effects and the effects of the selected callee. Unknown external effects are rejected or conservatively treated as maximally effectful; they are never assumed pure.

This is the basis for safe scheduling, common-subexpression elimination, dead-code elimination and parallel compilation.

## 6. Type, memory and failure model

### 6.1 Types

Types are interned and referenced by TypeId. The initial backend must support the already documented primitive slice and extend it through versioned features: fixed-width integers, floats, booleans, text, unit, arrays/slices, records, enums, pointers/references, functions, Result and Option.

Generic specialization is bounded and deterministic. Each instantiation has a stable key derived from the generic definition, canonical type arguments and relevant target-independent constraints. Recursive expansion has a hard diagnostic limit. Dynamic dispatch remains an explicit operation rather than an accidental fallback.

There are no implicit host-language conversions. Numeric width, signedness, overflow behavior, floating-point mode and division semantics are properties of the typed operation, never inferred from the host compiler.

The current Semantic Core v1 does not standardize integer width across all existing implementations. Therefore the v2 numeric contract must be ratified separately, with explicit i8/i16/i32/i64/i128 and u8/u16/u32/u64/u128 types, checked overflow as the safe default, and explicit wrapping/saturating operations. No v1 program is silently reinterpreted as v2.

### 6.2 Ownership and allocation

The language has no mandatory garbage collector in the systems profile. The backend supports:

- stack values with statically known size and lifetime;
- explicit caller-provided allocators;
- bounded arenas/regions for bulk lifetime;
- owned heap values with deterministic destruction;
- shared ownership only through an explicit shared type/runtime policy;
- borrowed immutable and exclusive mutable references checked by the frontend;
- explicit FFI ownership transfer and pinning for DMA/device buffers.

Allocation and deallocation are explicit MIR operations or explicit runtime calls. A compiler optimization may eliminate an allocation only when it proves lifetime and observable behavior are unchanged. Every owning path has a defined drop path; drops occur in reverse construction order unless a specific type contract documents otherwise.

This is a target policy, not a claim that the current language already has a complete borrow checker. Existing ownership verifier models must be integrated and then expanded with soundness and backend tests.

### 6.3 Errors and panic

Recoverable failure is represented by typed Result values and explicit propagation. Absence is represented by Option. Panics are reserved for violated invariants or explicitly selected unrecoverable policy and have a declared target behavior.

The IR distinguishes a normal return, a Result return and a panic edge. A target can initially use abort-only panic handling; stack unwinding is a separate capability and must not be implied by the presence of a panic instruction.

Stable diagnostic codes are independent of English wording. User-facing text may improve without changing machine-readable error identity.

## 7. Bytecode backend and VM

The bytecode VM is the first complete, portable execution backend and the differential reference for native output. It must be generated from verified MIR, not from a parallel AST-to-bytecode semantic implementation.

Bytecode format requirements:

- versioned magic, format version and required feature bits;
- typed constant/type/function tables;
- explicit function signatures, local slots, basic blocks and branch targets;
- source map and diagnostic identity tables;
- explicit effect and runtime-call declarations;
- checked bounds on module size, function count, stack depth and execution fuel;
- deterministic encoding and stable verification diagnostics;
- optional debug sections that do not affect program semantics.

The bytecode verifier checks control-flow targets, stack/register typing, call arity, returns, effect permissions and resource limits before execution. The VM uses the same integer, string, collection, error and ownership semantics as native backends. Host-language exceptions must be normalized at the boundary and cannot leak as language semantics.

## 8. Native backend architecture

### 8.1 Target-independent LIR

Lower verified MIR to target-independent LIR. LIR introduces explicit virtual registers, stack slots, memory addressing modes, call operations, atomic operations and runtime-call references but does not yet choose physical registers or machine opcodes.

Each LIR function records:

- calling-convention-neutral function signature;
- virtual registers and register classes;
- live ranges or def/use graph;
- stack-slot size, alignment and lifetime;
- explicit call sites and ABI-lowering requests;
- branch, memory-ordering and atomic constraints;
- source-map references and debug variable locations;
- target feature requirements not yet legalized.

LIR must be verifiable independently from MIR. The MIR-to-LIR pass preserves type, effect, memory and source-origin contracts.

### 8.2 Target profiles

A target is a complete immutable descriptor, not a string passed to code generation. It includes:

- architecture and sub-architecture;
- endianness and pointer width;
- data layout, scalar alignment and aggregate layout policy;
- object format and relocation model;
- process ABI and external FFI ABI;
- stack alignment, red zone, shadow space and callee-saved registers;
- integer/floating/vector register classes;
- atomic widths and memory-order support;
- CPU features and minimum ISA;
- runtime profile, panic policy and available system calls;
- linker identity and required object metadata.

The first qualified targets are:

1. host x86-64 System V ABI;
2. host x86-64 Windows ABI;
3. DAK x86-64 DABI64 v1, kept distinct from System V;
4. AArch64 AAPCS64 after aggregate/variadic/stack rules pass conformance;
5. RISC-V64 LP64D after target-specific instruction and ABI tests;
6. WASM/WASI only as an independently qualified sandboxed target.

A target profile is rejected before code emission if its ABI or mandatory runtime features are not finalized.

### 8.3 Machine lowering passes

The native pipeline runs these ordered passes:

1. target legalization: expand unsupported types/operations and reject unavailable features;
2. instruction selection: map LIR operations to target instruction patterns;
3. register-class constraint resolution;
4. liveness and interference analysis;
5. register allocation: deterministic linear scan for the first implementation; graph coloring only if measurements justify the complexity;
6. spill/reload insertion and stack-slot coloring;
7. frame layout and stack alignment;
8. ABI call/return lowering, including hidden result pointers and register exhaustion;
9. prologue/epilogue and callee-save preservation;
10. branch layout and relaxation;
11. relocation/symbol reference generation;
12. final machine-code and debug-line emission.

Every pass has a verifier and a deterministic ordering rule. Register allocation is not allowed to change evaluation order or effect sequencing.

### 8.4 Object formats and linking

The object writer is a separate backend component. It owns section construction, symbol tables, relocation records, alignment, target notes, debug data and deterministic serialization.

Initial object format order:

- ELF64 relocatable objects for Linux and DAK;
- COFF/PE objects for Windows;
- Mach-O only when a supported Apple target and CI runner are available.

The compiler must not label assembler output as a compiler-authored object writer. During bootstrap, an explicitly selected system assembler/linker may be used through a versioned toolchain adapter. That adapter records executable identity/version, flags, target, inputs, outputs and exit diagnostics.

The compiler does not need to implement a general linker before it has a verified object format. First integrate the platform linker with a strict response-file/argument contract, deterministic input order, symbol diagnostics, linker-script identity and output verification. A native linker is a later independent project, not a prerequisite for a correct compiler IR.

The executable loader is not part of a normal user-space compiler. DAK kernel loading is a separate privileged kernel responsibility.

### 8.5 Runtime ABI

Runtime calls are explicit typed imports with versioned signatures and effects. The minimum runtime surface is:

- panic/abort and structured error reporting;
- allocator allocate/reallocate/free;
- memory copy/fill and bounds-failure paths;
- text/byte-buffer construction and formatting;
- collection allocation, indexing and iteration;
- deterministic drop glue;
- module initialization;
- FFI bridge;
- optional platform I/O behind capabilities.

The compiler can emit calls only to runtime symbols declared by the selected runtime profile. There is no hidden dependency on Python, Node.js, a host garbage collector or an unversioned C runtime.

## 9. ABI and FFI policy

ABI classification and ABI lowering are different passes. Classification decides how a type is passed; lowering assigns actual registers, stack locations, hidden arguments, return registers and spills.

Every ABI plan carries target identity, ABI name/version, argument index, type/layout digest, direction (argument/return), classification, final physical locations and an explicit completion state. A plan in classified state cannot be consumed by code generation.

C ABI is the first general external boundary. FFI declarations specify symbol name, ABI, target, parameter/return layout, ownership, nullability, mutability, thread-safety and effects. Safe wrappers validate sizes, alignment, pointer provenance and ownership. Unsafe calls remain visibly marked and cannot inherit capabilities implicitly.

DAK DABI64 remains a separate custom ABI. It must not be conflated with SysV AMD64 merely because both use x86-64 registers. Its existing v1 frame and result contract remains pinned until a versioned successor is accepted.

## 10. Optimization and compilation modes

Optimization is a verified pass manager with explicit profiles:

- O0: preserve source order and optimize only mandatory lowering;
- O1: local constant folding, propagation, dead pure value elimination and simple block cleanup;
- O2: dominator-based simplification, inlining under a budget, loop transforms and common-subexpression elimination;
- Os: size-oriented selection and deduplication;
- debug: source fidelity, variable locations and low-complexity code layout.

No fast-math, unchecked overflow, undefined-behavior assumptions, speculative I/O, speculative allocation or unsafe memory motion is enabled by default.

Each optimization pass declares required invariants, preserved invariants, effect policy, cost budget and rollback behavior. The verifier runs before and after each pass in tests and at trust boundaries in production builds. Optimized and unoptimized bytecode/native outputs are compared against the same conformance fixtures.

## 11. Module system, packages and incremental compilation

The module graph is content-addressed and cycle-checked. Package resolution is deterministic and produces a lockfile that records exact package identity, version, content digest, source revision and provenance. Offline builds use only content already present in the local cache.

A build cache key includes source digest, semantic version, compiler version, target profile digest, ABI/runtime version, optimization profile, imported interface digests and codegen options. Cache entries are verified before use. A cache hit cannot bypass type checking, effect checks, target validation or artifact integrity checks.

Incremental compilation invalidates only dependent stages whose inputs changed. Stable IDs are derived from source/module identity and local structure, not process addresses or build timing.

## 12. Self-hosting and bootstrap chain

Self-hosting is a property of the compiler source and reproducible bootstrap, not the fact that a lexer or parser happens to be written in Reaper.

### Stage definitions

- **R0 — seed compiler:** small, pinned native C17 bootstrap compiler and/or bytecode loader. It is intentionally limited, auditable and not called self-hosted. Its only job is to build the compiler subset needed for R1.
- **R1 — Reaper compiler:** complete compiler source written in .rpr, built by R0. It compiles the supported language corpus and produces bytecode/native artifacts through the canonical IR.
- **R2 — self-rebuilt compiler:** R1 compiles the exact R1 source and produces a compiler that agrees with R1 on normalized compiler output, target artifacts and the full conformance corpus.
- **R3 — sustained bootstrap:** R2 rebuilds the compiler again; all stage differences are either byte-identical or explained by an explicitly normalized, non-semantic metadata field.

### Bootstrap acceptance

1. Clean checkout and pinned toolchain versions.
2. Build R0 without fetching mutable dependencies.
3. R0 builds R1 from Reaper source.
4. R1 builds R2 from the same Reaper source.
5. R1 and R2 agree on token streams, diagnostics, Typed IR, optimized MIR and bytecode for the full supported corpus.
6. Native artifacts are byte-identical where deterministic output is promised; otherwise semantic object comparison is defined and tested.
7. R2 rebuilds the same compiler successfully.
8. No production executable invokes the Python reference runtime or a generated-C compatibility path.
9. The entire bootstrap is reproducible from a clean source archive with recorded hashes.

Python may remain temporarily as a differential oracle and test harness during migration. It is removed from production, release and mandatory tooling only after native parity, CI parity and dependency-closure checks pass. The C17-generated-C AOT compatibility path is not the final native backend.

## 13. Testing, evidence and observability

Every compiler stage has:

- valid and invalid fixtures;
- golden serialized outputs;
- stable diagnostic assertions;
- boundary/overflow/resource tests;
- fuzz and property-based tests where the input surface permits;
- deterministic repeat-run tests;
- cross-implementation differential tests;
- source-map preservation tests;
- performance baselines with hardware/compiler metadata.

Required compiler test families:

1. lexer/token spans and Unicode-to-UTF-16 projection;
2. parser precedence, recovery and syntax ambiguity;
3. name binding, visibility, imports and shadowing;
4. type inference, generic substitution and trait/interface contracts;
5. effects, capabilities and unsafe boundaries;
6. ownership, borrow overlap, region escape and exact drop order;
7. Typed IR schema, references and provenance;
8. CFG construction, dominance, block arguments and effect-token joins;
9. optimizer pass equivalence and resource budgets;
10. bytecode verification and VM behavior;
11. ABI argument/return classification and final physical assignment;
12. instruction selection, register allocation, spills and stack alignment;
13. relocation, object writer, linker and executable metadata;
14. FFI boundary, allocator contracts and runtime failures;
15. R0/R1/R2 bootstrap and clean-checkout build reproducibility.

The compiler records timings, allocation counts, cache hits/misses, pass counts and artifact sizes per stage. Measurements are evidence for optimization decisions; they are not invented or reported when instrumentation is unavailable.

## 14. Delivery sequence and hard gates

| Phase | Delivery | Exit gate |
|---|---|---|
| P0 — authority | Freeze semantic authority, source-coordinate rules, numeric migration policy and feature/status matrix | No conflicting semantic source |
| P1 — canonical IR | Define machine schema, Reaper constructors, verifier and golden corpus for backend IR v2 | Every producer emits verifiable IR; provenance is complete |
| P2 — frontend parity | Reaper-native parser/resolver/type/effect/ownership pipeline covers the supported grammar | All frontend fixtures pass; no unsupported construct is silently accepted |
| P3 — bytecode convergence | Generate bytecode from verified MIR and run the complete Semantic Core corpus | VM and reference oracle agree for claimed support |
| P4 — complete MIR | CFG/SSA, dominance, block arguments, effects, memory/ownership facts and verifier | All MIR invariants pass after each pass |
| P5 — native LIR | Legalization, virtual registers, liveness, allocation, spills and frame layout | LIR is fully verified; no code emission from unverified IR |
| P6 — qualified x86-64 | System V, Windows and DAK DABI64 call/return paths | ABI vectors and end-to-end executable tests pass |
| P7 — object/link | ELF64 writer, relocations, linker adapter and artifact verification | Executable runs in the declared target environment |
| P8 — runtime parity | Text, collections, Result/Option, allocator, drop, panic and FFI | VM/native differential corpus passes |
| P9 — bootstrap | R0 → R1 → R2 → R3 deterministic rebuild | Clean-checkout bootstrap gate passes |
| P10 — ecosystem migration | OPL and K3 implementation logic moved to Reaper; Pytyliki validators remain independent | Legacy runtime dependency closure is zero for migrated production paths |
| P11 — additional targets | AArch64, RISC-V64 and WASM only when justified | Per-target ABI, runtime and CI qualification |

No phase may declare completion based solely on documentation or source files. Each exit gate requires a clean-checkout command, test evidence and recorded environment.

## 15. Rollback and compatibility

- Keep the current Semantic Core v1 and its conformance fixtures immutable except through a reviewed versioned amendment.
- Introduce backend IR v2 alongside existing TIR/IR v1. Do not reinterpret old serialized records.
- Keep the old VM and native scalar paths available as differential oracles until the successor covers their declared features.
- Gate new backends by an explicit feature/target matrix. Never silently fall back from a requested native target to a different ABI or to the Python runtime.
- If a pass changes observable results, diagnostics, source spans, resource behavior or build determinism, disable that pass/profile and preserve the previous verified artifact path.
- Delete legacy files only after semantic parity, evidence parity, CI parity, dependency closure and clean-checkout reproducibility all pass.
- A failed bootstrap or ABI gate blocks release of the affected target; it does not justify weakening verifier rules.

## 16. Definition of done

The self-hosted compiler/backend is complete only when all of the following are true:

- The language's normative semantics, grammar and typed backend IR are versioned and mutually consistent.
- Compiler frontend, semantic passes, IR verifier, optimizers, bytecode generator and target planning are written in Reaper.
- R0 → R1 → R2 → R3 bootstrap passes on a clean checkout.
- VM and native backends consume the same verified MIR contract and agree on the full corpus they claim to support.
- At least one general host target and DAK DABI64 are fully ABI-qualified, linked and executed.
- Object files, relocations, debug/source maps and runtime dependencies are verified.
- No production path depends on Python-generated C or a second semantic implementation.
- OPL/K3 migration has preserved their intentionally restricted semantics; Iron Syntax remains a validator rather than an invented runtime.
- Benchmarks and telemetry justify optimization decisions, and rollback switches exist for every optional optimization/target.
- Documentation, release metadata, examples, CI and tests describe actual shipped behavior without overstating it.

**Governing principle:** one language semantics, one verified compiler IR, multiple honest backends, and a reproducible self-hosting chain. Complexity is allowed only when it is explicit, bounded, testable and owned by a clearly defined layer.
