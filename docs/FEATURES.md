# Feature matrix

| Component | Current scope | Status |
|---|---|---|
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules | available |
| Map/record inspection helpers | `has_key`, `get`, strict `to_int` with explicit fallback, `to_str`, `len`; JSON maps and plain objects with `__dict__` | implemented in Python reference runtime; covered by duck pipeline tests |\n| Static type analysis | conservative AST inference, numeric/operator checks, collection/index checks, mutability and call-arity diagnostics | partial; built into `reaper --check`, Studio and LSP; static-only, no source execution |
| Quotas/resources | steps, calls, collections, text, heap, open handles | reference runtime |
| Industrial Result/Context | typed success/failure values, map/and_then/recover pipelines, explicit correlation context, runtime telemetry | implemented in Python reference runtime; native C17 parity not yet implemented |
| Duck language profile | structural map checks, safe inspection, canary probes, default adaptation and runtime telemetry | implemented in Python reference runtime; no native C17 parity |
| Division | Euclidean divmod, quotient/remainder, divisibility | implemented |
| Allocation | partition/split, distribute, weighted allocation | implemented |
| Audit/governance | explicit grants, HMAC scope, TTL/revocation | reference runtime |
| CLife lifecycle | verified local checkpoints, restore to a new directory, hash-guarded reflash plans, rollback, read-only local repository registry | Python reference runtime; explicit local operations |
| Studio | Windows editor, debug, call stack, local completion and current-document symbol navigation | desktop app |
| CODEX-66 | searchable 66-item native feature catalogue with JSON export and maturity labels | implemented metadata/UI; feature statuses remain evidence-based |
| Native C17 | lexer, expression Pratt parser, owned AST, checked i64 IR, constant folding and limited lowering | partial |\n| Framework federation | 20 importable Reaper namespaces, 120 stable contracts, 120 Reaper reference-runtime source handlers and a separate bounded native C ABI registry | reference handlers implemented and smoke-tested in the new PR; native C17 domain handlers remain 0 and Reaper-to-native source bindings remain 0 |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| Native system-runtime contract | 20 operations (111–130), effect/adapter/profile authorization, cron/dependency/log/ACPI/firmware/tensor/container/VM/package/target validators | partial C17 contract layer; no privileged operation dispatcher or OS/AI/package execution |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | 54 aliases: 21 executable, 33 reserved | mixed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| ДОМ | Canonical application/system runtime with eight subsystem boundaries; first Reaper-source slice covers contracts, budgets, lifecycle, manifests, message envelopes, signals, reload plans and runtime composition | initial reference-runtime vertical slice; native parity and DAK integration not claimed |
| Registries | 813 proposals; 666 API contracts; 666 symbolic lexemes | specification, not completion |

Python remains the compatibility reference. Native C17 is not yet a full interpreter or general machine-code backend. The MMIO API is a checked adapter contract, not a complete hardware runtime. The systems-language migration and maturity gates are documented in [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md) and the [System runtime contract](SYSTEM_RUNTIME.md).
