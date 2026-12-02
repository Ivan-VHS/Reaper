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
| Native C17 | lexer, expression Pratt parser, owned AST, checked i64 IR, constant folding and limited lowering | partial |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | 54 aliases: 21 executable, 33 reserved | mixed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| OCTA-8 | eight bounded value kinds, deterministic JSON envelope, validate/unpack/digest/map language builtins | implemented in Python reference runtime; C17 parity not claimed |
| CLife | bounded snapshots, SHA-256 verify and safe restore into new directory | implemented Python utility |
| Registries | 813 proposals; 666 API contracts; 666 symbolic lexemes | specification, not completion |

The structured error-handling construct is implemented in the Python reference runtime and canonical IR/VM. Native C17 grammar and runtime parity remain out of scope for this feature. Python remains the compatibility reference. Native C17 is not yet a full interpreter.
