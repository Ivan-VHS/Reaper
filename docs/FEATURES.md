# Feature matrix

| Component | Current scope | Status |
|---|---|---|
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules; Scenario Flow v1 | available; reference-runtime compatibility track |
| SEAM Core v1 | versioned state/revision, immutable root identity, module contracts, bridge/effect preflight, checkpoint validation and bounded event folding | Reaper standard-library module; structural reference-runtime checks only |
| RFS-01 BlockPulse | bounded node/link/mesh records, pressure reinforcement, gate-salvage matching, signal filtering, phase gates, root-preserving synchronization and tension balancing | Reaper standard-library reference model; no native hardware or distributed runtime |
| Static type analysis | conservative AST inference, numeric/operator checks, collection/index checks, mutability and call-arity diagnostics | partial; built into `reaper --check`, Studio and LSP; static-only, no source execution |
| Quotas/resources | steps, calls, collections, text, heap, open handles | reference runtime |
| Industrial Result/Context | typed success/failure values, map/and_then/recover pipelines, explicit correlation context, runtime telemetry | implemented in Python reference runtime; native C17 parity not yet implemented |
| Duck language profile | structural map checks, safe inspection, canary probes, default adaptation and runtime telemetry | implemented in Python reference runtime; no native C17 parity |
| Division | Euclidean divmod, quotient/remainder, divisibility | implemented |
| Allocation | partition/split, distribute, weighted allocation | implemented |
| Audit/governance | explicit grants, HMAC scope, TTL/revocation | reference runtime |
| Rivet composition | Reaper-native catalogue, dependency closure, deterministic ordering, profile/capability/conflict checks and permission inventory | partial; planning only, no project source emission or package backend |
| Studio | Windows editor/debugger, command palette, MCU profile and hardware-boundary overview | desktop app; no live device inspector |
| CODEX-66 | searchable 66-item native feature catalogue with JSON export and maturity labels | implemented metadata/UI; feature statuses remain evidence-based |
| Native C17 | lexer, expression Pratt parser, owned AST, checked i64 IR, constant folding, limited lowering and Seadlow's bounded 64-bit bitset transforms | partial |
| Seadlow bitset reduction | AND/OR/XOR/NOT, exact-width tails, 256-word tiling and fused transform/popcount | experimental C17 host API; no .rpr bulk builtin, SIMD or offload |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| Processor Kernel v1 | Reaper lifecycle state machine, bounded cooperative scheduler, deterministic trace/replay, version/target contracts, action pulse, DAG compaction and structured table export | partial; reference-runtime model, no native SMP scheduler or privileged CPU execution |
| Processor Kernel v1 | Reaper lifecycle state machine, bounded cooperative scheduler, deterministic trace/replay, version/target contracts, action pulse, DAG compaction and structured table export | partial; reference-runtime example, no native SMP scheduler or privileged CPU execution |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | 54 aliases: 21 executable, 33 reserved | mixed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| Framework programme | 330 independent Reaper `.rpr` modules across 66 domains; 325 indexed module contracts with positive/negative fixtures | source-complete on `feat/frameworks-skeleton-batch-01`; exact-head CI pending |\n| Registries | 813 proposals; 666 API contracts; 666 symbolic lexemes | specification, not completion |

Processor Kernel v1 implementation details and the runnable Reaper example are documented in [PROCESSOR_KERNEL_V1.md](PROCESSOR_KERNEL_V1.md). The model is intentionally distinct from a native SMP scheduler or privileged hardware runtime.

Python remains the compatibility reference. Native C17 is not yet a full interpreter or general machine-code backend. The MMIO API is a checked adapter contract, not a complete hardware runtime. The systems-language migration and maturity gates are documented in [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).
