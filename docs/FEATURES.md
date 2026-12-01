# Feature matrix

| Component | Current scope | Status |
|---|---|---|
| Semantic Core v1 | normative semantic baseline, versioned machine contract and initial conformance seed | available as specification; Typed AST / cross-backend IR contracts pending |
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules | broad compatibility implementation; temporary oracle, not normative authority |
| Static type analysis | conservative AST inference, numeric/operator checks, collection/index checks, mutability and call-arity diagnostics | partial; built into `reaper --check`, Studio and LSP; static-only, no source execution |
| Engine Foundry | twenty Reaper engine profile operations, bounded caller-owned registry, lifecycle gates and cooperative reference dispatch | reference-runtime partial; native/privileged backends pending |
| Quotas/resources | steps, calls, collections, text, heap, open handles | reference runtime |
| Division | Euclidean divmod, quotient/remainder, divisibility | implemented |
| Allocation | partition/split, distribute, weighted allocation | implemented |
| Audit/governance | explicit grants, HMAC scope, TTL/revocation | reference runtime |
| Studio | Windows editor/debugger, command palette, MCU profile and hardware-boundary overview | desktop app; no live device inspector |
| CODEX-66 | searchable 66-item native feature catalogue with JSON export and maturity labels | implemented metadata/UI; feature statuses remain evidence-based |
| Native C17 | lexer, expression Pratt parser, owned AST, checked i64 IR, constant folding and limited lowering | partial |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | 54 aliases: 21 executable, 33 reserved | mixed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| Registries | 813 proposals; canonical API contract registry; canonical symbolic-token catalogue | specification, not completion |

The Semantic Core specification is normative. Python is a temporary executable compatibility oracle. Native C17 is not yet a full interpreter or general machine-code backend. The initial conformance corpus is a seed suite, not proof of complete parity. The MMIO API is a checked adapter contract, not a complete hardware runtime. The systems-language migration and maturity gates are documented in [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).
