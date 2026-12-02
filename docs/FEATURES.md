# Feature matrix

| Component | Current scope | Status |
|---|---|---|
| Python runtime | lexer, parser, interpreter, CLI, REPL, modules | available |
| Static type analysis | conservative AST inference, numeric/operator checks, collection/index checks, mutability and call-arity diagnostics | partial; built into reaper --check, Studio and LSP; static-only, no source execution |
| Quotas/resources | steps, calls, collections, text, heap, open handles | reference runtime |
| Industrial Result/Context | typed success/failure values, map/and_then/recover pipelines, explicit correlation context, runtime telemetry | implemented in Python reference runtime; native C17 parity not yet implemented |
| Duck language profile | structural map checks, safe inspection, canary probes, default adaptation and runtime telemetry | implemented in Python reference runtime; no native C17 parity |
| Division | Euclidean divmod, quotient/remainder, divisibility | implemented |
| Allocation | partition/split, distribute, weighted allocation | implemented |
| Audit/governance | explicit grants, HMAC scope, TTL/revocation | reference runtime |
| AESTHETICA | dual-axis beauty/ugliness evaluation, context weights, evidence provenance, stage contracts and revision comparison | Partial — executable .rpr reference module and acceptance example; no C17 parity or Studio integration |
| AESTHETICA | dual-axis beauty/ugliness evaluation, context weights, evidence provenance, stage contracts and revision comparison | Partial — executable .rpr reference module and acceptance example; no C17 parity or Studio integration |
| Studio | Windows editor/debugger, command palette, MCU profile and hardware-boundary overview | desktop app; no live device inspector |
| CODEX-66 | searchable 66-item native feature catalogue with JSON export and maturity labels | implemented metadata/UI; feature statuses remain evidence-based |
| Native C17 | lexer, expression Pratt parser, owned AST, checked i64 IR, constant folding and limited lowering | partial |
| Native Framework Core | typed C17 manifests, ABI gate, dependency/version/conflict resolution, deterministic topological order, explicit capability grants, lifecycle rollback and statistics | implemented host API; dynamic loading and Reaper-source syntax are not included |
| Built-in framework profiles | CodexNo, Joint Baby, Correpse, Allocate Purpose and Collillio | declarative extension contracts; domain handlers are not claimed |
| Framework manifest interchange | versioned JSON Schema and catalogue | contract metadata; current C17 host API receives typed manifests, it does not dynamically load JSON packages |
| Native MMIO contract | checked region/register descriptors, widths, bounds, alignment, access policies, capability checks and adapter callbacks | implemented C API; no physical mapping or device driver |
| Native system-runtime contract | 20 operations (111–130), effect/adapter/profile authorization, cron/dependency/log/ACPI/firmware/tensor/container/VM/package/target validators | partial C17 contract layer; no privileged operation dispatcher or OS/AI/package execution |
| LSP semantic tokens and diagnostics | lexical highlighting plus local inferred-type diagnostics from the reference AST checker | stdio LSP; UTF-16 positions; no cross-file type inference |
| МОСТ | 54 aliases: 21 executable, 33 reserved | mixed |
| QCS | separate lexer/parser/JSON AST | validation tool |
| THESIS | versioned assertion/evidence graph | no auto-verification |
| Pytyliki | optional C ABI metric calls | explicit trusted path |
| ДОМ | Canonical application/system runtime with eight subsystem boundaries; first Reaper-source slice covers contracts, budgets, lifecycle, manifests, message envelopes, signals, reload plans and runtime composition | initial reference-runtime vertical slice; native parity and DAK integration not claimed |
| Registries | 813 proposals; 666 API contracts; 666 symbolic lexemes | specification, not completion |
| PLAGUE | Ten-component Reaper registry, default-deny action policy, bounded profile/proposal evaluator, deterministic risk/benefit selection and versioned evidence contracts | Genesis foundation; repository adapters, autonomous patching and sandboxed checks are not delivered |

Python remains the compatibility reference. Native C17 is not yet a full interpreter or general machine-code backend. The MMIO API is a checked adapter contract, not a complete hardware runtime. PLAGUE evaluates proposals but does not discover or modify repositories; repository grants, path matching, source adapters and side-effect enforcement remain unimplemented. The systems-language migration and maturity gates are documented in [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).