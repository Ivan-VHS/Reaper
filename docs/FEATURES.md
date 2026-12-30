# Feature matrix

## Reaper improvement modules — implementation branch

| Component | Current scope | Status |
|---|---|---|
| Reaper Project Hub v1 | Bounded .rpr inventory, existing static import/type/effect graph, package and lock integrity, deterministic JSON report and offline HTML dashboard | Python CLI and dashboard source + focused tests committed; CI pending |

| Component | Current scope | Status |
|---|---|---|
| Backend Conformance Gate | Versioned feature × backend registry, AST requirement extraction, strict target admission, evidence-path validation and CLI | source + focused tests committed; CI pending |
| Diagnostic Contract | Family-aware stable ID, severity, stage, source-span and catalogue uniqueness validation | source + focused tests committed; current IDs preserved |
| Pure Effect Policy | Existing call-graph analysis, builtin effect map, strict unknown/dynamic call rejection and resolved-import effect summaries | source + focused tests committed; not an OS sandbox |
| .rpr/.ka Profile Converter | Source-span keyword rendering, target parse and canonical AST fingerprint comparison | source + integration test committed; native/frontend parity not claimed |
| Pipeline Trace / DAP | Optional post-execution stage observer, bounded/redacted ring buffer and read-only DAP custom request | Python tree-walk path instrumented; VM/native parity pending |
| Cross-module quality gate | Targeted test workflow followed by the existing make verify-all gate | workflow committed; CI pending |

| Component | Current scope | Status |
|---|---|---|
| Static resource ownership | source-flow checking for known file/FFI/Pytyliki/region owners: copy, move, use-after-release, leak, overwrite, branch and loop diagnostics | partial; only tracked builtins and implemented AST flow forms; not arbitrary pointer or whole-program proof |
| Borrow/lifetime contracts | existing Region/RegionReference runtime scopes plus tracked-owner flow and explicit lease APIs in dynamic/native boundaries | partial; runtime and restricted static checks; full source borrow checker across every expression/backend is not complete |
| Refinement / indexed contracts | bounded predicate validation and value-bound slice witnesses; indexed `Fin n`/`Vec n` vectors in Haskell conformance | partial; not unrestricted dependent types or a theorem prover |
| Imported module contracts | non-executing import graph scan with export signatures, per-module diagnostics, source hashes and transitive effect closure | partial; handles resolved source graph; dynamic code loading and all runtime reflection are outside the graph |
| Dynamic call registry | registered symbol/signature, parameter/result type validators, explicit ownership modes, effect list and fail-closed dispatch | partial; host/runtime registry; unknown targets fail closed only where calls use the registry |
| Native effect enforcement | DAK operation→resource/right map and capability-ledger reservation/commit; Pytyliki generation-checked resource handles | partial; protected native call paths must route through DAK/adapter; source declaration is never authority |
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules | available |
| Reaper neural learning v1 | Rank-2 reverse-mode CPU autodiff, eight model families, Adam/SGD mini-batch training, SOM learning and JSON checkpoints | partial; Python API/CLI only; GPU, native, `.rpr` and Studio integration pending |
| Reaper neural AutoTeacher v1 | Dataset diagnostics, supervised/self-supervised/unsupervised routing, deterministic holdout, bounded plans, early stopping and optional checkpointing for all eight v1 models | partial; Python reference supervisor only; no native/GPU/Studio integration |
| Diptera syntax runtime v1 | Seven bounded source builtins plus allocation-free C17 companion helpers | reference runtime + C17 companion; native source lowering not implemented |
| Reaper Pattern System (RPS) | pattern values, transactional captures, scans, text transformations and bounded tables | design proposal; not implemented |
| Static type analysis | conservative AST inference, numeric/operator checks, collection/index checks, mutability and call-arity diagnostics | partial; built into `reaper --check`, Studio and LSP; static-only, no source execution |
| Compiler contract v2 | canonical type/source-map/diagnostic/Typed AST/IR schemas plus Reaper-native structural validators and shape tests | structural validation added; CI pending; semantic producers, SSA verifier and backend consumers are not yet integrated |
| Hollow v1 | reason-carrying absence record helpers, validation, explicit lossy Option conversion | Reaper standard-library module and example added; static `Hollow<T>` and CI qualification pending |
| Result / Option values | `Ok`/`Err`, `Some`/`None`, mapping and bounded composition | reference runtime/VM-tested; generic static enforcement and native parity remain partial |
| Pattern matching | literal/binding/list/map/variant patterns with optional boolean guards; shared type analysis and tree-walk/VM execution | reference parser, typechecker and interpreter-backed VM path; native AOT lowering remains unsupported |
| Generics | generic function signature parsing and unification helpers | partial; end-to-end constraint checking, Typed AST/IR and monomorphization pending |
| Live stream scheduler | bounded stream graph, channels, backpressure, cancellation and structured Task scopes | specified; current fused single-pass stream is not a live async/concurrent scheduler |
| Async / structured concurrency | Task scopes, cooperative cancellation, bounded channels and worker-pool target contract | specified; no general language-level async executor is shipped |
| Macro expansion | hygienic AST expansion provenance, expansion budgets and deterministic output | specified; expansion stage is not implemented |
| Incremental module compiler | content-addressed stage graph and dependency invalidation | specified; existing native cache remains single-source |
| Engine Foundry | twenty Reaper engine profile operations, bounded caller-owned registry, lifecycle gates and cooperative reference dispatch | reference-runtime partial; native/privileged backends pending |
| Reaper Game Engine Roadmap 0–100 | 101 Reaper-authored work-item contracts, stable IDs, dependency validation and maturity inventory | catalog/policy only; not a game-engine runtime |
| Reaper Game Engine Logic v1 | 25 Reaper functions for bounded fixed-step, collision, input, hitstop, animation, render/audio intents, replay, rollback, snapshots, scripts, AI, progression and telemetry | executable pure logic/validation; host device and privileged mechanisms remain external |
| Reaper Game Native Mechanisms v1 | Fixed-point OBB rigid-body solver plus Reaper GPU, audio, focused input, network, HMAC and durable-store contracts; C17 host ABI adds capability-gated GPU/audio/sync operations | Reaper solver executable in the reference tree-walk/VM; native device and OS adapters are not yet qualified |
| Unified Game Online Stack v1 | One engine-owned lifecycle composing transport, HMAC authentication, replay-window, tick/input admission, rollback and durable snapshots | Source-level orchestration policy; real network/crypto/storage providers remain host-qualified work |
| Quotas/resources | steps, calls, collections, text, heap, open handles | reference runtime |
| File format registry | suffix/basename metadata, Reaper builtins, C17 lookup ABI | implemented metadata slice; parser/tool adapters and full native source lowering pending |
| Execution Trace v1 | bounded source-mapped C17 event ledger for compiler/runtime stages | implemented native API; frontend/VM/backend emission hooks pending |
| Division | Euclidean divmod, quotient/remainder, divisibility | implemented |
| Seadlow Abstract Image Field v1 | decoded grayscale raster to occupancy, density, dominant-direction and interference bitplanes; aggregate counters validated with popcount | native C17 API integrated into core; no OCR, no source-language builtin, no image decoder |
| Polyflow v1 | Reaper-native typed flow graph with branch/merge dependencies, non-causal crossings, explicit feedback, stable topological order and topology-preserving compaction | semantic module and conformance fixture implemented; new source-level graph syntax and backend IR integration remain gated |
| Fixed-width bit-plane type contracts | BitPlane<T>, BitSet<T>, BitGrid<T> plus Bitwise, Shiftable, PopCount and UnsignedBitWord traits | Reaper-native type descriptor validation; executable source operators and native generic lowering remain gated |
| Allocation | partition/split, distribute, weighted allocation | implemented |
| Audit/governance | explicit grants, HMAC scope, TTL/revocation | reference runtime |
| Rivet composition | Reaper-native catalogue, dependency closure, deterministic ordering, profile/capability/conflict checks and permission inventory | partial; planning only, no generated project source |
| Package Manager v1 | strict manifest and file allowlist, local dependency graph, deterministic SHA-256 lockfile, reproducible `.rpk` source bundles, atomic content-addressed cache installation | partial; offline/local only; runtime import resolution, registry trust, signatures and native build integration remain open |
| Studio | Windows editor/debugger, command palette, MCU profile and hardware-boundary overview | desktop app; no live device inspector |
| Studio Adaptive Experience v1 | 25 Reaper-native policy contracts for ephemeral/context UI, intent previews, semantic/spatial state, agent transparency, multimodal gating, privacy, snapshots, eco budgets and WAL-gated rollback | reference-runtime policy implemented; native renderer, sensors, device transport, durable store and rollback executor remain host-adapter work |
| Reaper UI Runtime v1 | Bounded retained scene graph, primitive renderer ABI, absolute/row/column/grid layout, SVG reference output, paint-order hit testing, focus traversal, accessibility metadata and semantic themes | C17 scene core and SVG renderer implemented; clipping, text shaping, input/event services, GPU and native platform hosts pending |
| Reaper Advanced UI Compositor v1 | Bounded C17 vector compositor with Bézier paths, linear/radial gradients, alpha, shadows, clips, affine transforms, blend modes and local asset keys; Reaper-native descriptor validation and SVG output | Native ABI/SVG sink and source contracts implemented; desktop host bridge, text shaping, raster decoding and hardware GPU backends pending |
| CODEX-66 | searchable 66-item native feature catalogue with JSON export and maturity labels | implemented metadata/UI; feature statuses remain evidence-based |
| Native C17 | lexer, expression Pratt parser, owned AST, checked integer IR v2 with i8/u8/i16/u16/i32/u32/u64 scalar descriptors, constant folding, limited AOT lowering, operand-valued lazy `and`/`or`, native `text(i64)` / `text(bool)` / string identity conversion, and a bounded host C17 Typed IR slice with one single-block i64/u32 function and typed i64/u32 parameters | partial |
| Native Store intrinsics v1 | Twelve bounded host operations, StoreHost ABI, payload, handle and transaction contract | specification only; no native source lowering or SQLite adapter |
| VOLT//15 native backend | fifteen C17 handlers, immutable registry, versioned context/result ABI, intrinsic-gated dispatch, bounded JSON/HTML serializers | native backend slice; source-language lowering not yet implemented |
| Programming Code Engine | PCE-001…PCE-020 capability registry, shared compiler-stage vocabulary and cross-repo ownership map | registry implemented; compiler/backend parity remains partial; no general machine-code backend |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| Processor Kernel v1 | Reaper lifecycle state machine, bounded cooperative scheduler, deterministic trace/replay, version/target contracts, action pulse, DAG compaction and structured table export | partial; reference-runtime model, no native SMP scheduler or privileged CPU execution |
| Processor Kernel v1 | Reaper lifecycle state machine, bounded cooperative scheduler, deterministic trace/replay, version/target contracts, action pulse, DAG compaction and structured table export | partial; reference-runtime example, no native SMP scheduler or privileged CPU execution |
| Reaper bytecode VM v1 | Verified stack-bytecode execution for checked i64/u64, bool, text and unit expression values with bounded execution and explicit arithmetic diagnostics | partial: Reaper-authored expression VM; no branches, loops, general calls, collections, ownership frames or host effects |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | Stable `.most` profile; 102 aliases: 39 executable, 63 reserved; Unicode identifiers | implemented surface profile; reserved forms fail closed |
| KA | Stable `.ka` profile; 108 exact aliases (51 executable, 57 lexically reserved); Unicode XID identifiers | implemented reference profile; native C17 parser/backend parity is not claimed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| Framework programme | 330 independent Reaper `.rpr` modules across 66 domains; 325 indexed module contracts with positive/negative fixtures | source-complete on `feat/frameworks-skeleton-batch-01`; exact-head CI pending |\n| Registries | 813 proposals; 666 API contracts; 666 symbolic lexemes | specification, not completion |

Processor Kernel v1 implementation details and the runnable Reaper example are documented in [PROCESSOR_KERNEL_V1.md](PROCESSOR_KERNEL_V1.md). The model is intentionally distinct from a native SMP scheduler or privileged hardware runtime.

Python remains the compatibility reference. Native C17 is not yet a full interpreter or general machine-code backend. The MMIO API is a checked adapter contract, not a complete hardware runtime. The systems-language migration and maturity gates are documented in [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).


Native typed IR v2 adds explicit signed/unsigned fixed-width scalar type tags. Consumers must reject unsupported IR versions rather than interpreting unknown type tags as i64.

## Native typed IR v2

Native typed IR v2 adds explicit signed and unsigned fixed-width scalar type tags. Consumers must reject unsupported IR versions rather than interpreting unknown type tags as i64.


## Complete language surface

The [300-component language surface v1](LANGUAGE_SURFACE_300_V1.md) is the canonical inventory for syntax, types, execution, compiler phases, backends, standard library, tooling and verification. Each component has a stable ID and an evidence-based maturity state in `language/features.json`.
