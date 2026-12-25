# Universal language prototype — Reaper-native migration v1

**Status:** integrated Reaper-native compatibility slice; backend maturity remains bounded.  
**Authority:** `docs/REAPER_SEMANTIC_CORE_V1.md`, `docs/REAPER_LANGUAGE_GRAMMAR_V1.md`, and the self-hosted compiler sources.

## Decision

The uploaded archive contains a small Python reference prototype and a second, incompatible language dialect (`fn`, `let`, `mut`, `if`, `while`, `print`). Reaper already has a normative `.rpr` grammar and a substantially more complete self-hosted compiler. The port therefore does not introduce a second parser or silently expand the language grammar. It maps each prototype responsibility to the existing Reaper-owned implementation and adds `selfhost/universal_language_v1.rpr` as a single integration facade.

New application/compiler policy and executable language logic are written in `.rpr`. The repository's Python package remains a host/bootstrap adapter for CLI launch, JSON-RPC stdio, editor integration and test orchestration; removing that boundary would require a separately verified native executable and clean-bootstrap gate. This migration does not claim that every Python file in the 5,637-file repository has been ported.

## Archived Python modules and their Reaper destination

| Archived module | Reaper-native destination | Qualification |
|---|---|---|
| `compiler/lexer/lexer.py` | `selfhost/lexer_core.rpr` | Canonical `.rpr` lexer; archived token dialect is not retained |
| `compiler/parser/parser.py` | `selfhost/program_parser_core.rpr` | Canonical `.rpr` parser; no parallel `fn/let` grammar |
| `compiler/ast/nodes.py` | `selfhost/typed_ast_core.rpr` | Versioned Typed AST validation and construction |
| `compiler/semantic/checker.py` | `selfhost/compiler.rpr` | Name resolution, semantic checks and typed analysis |
| `compiler/ir/ssa.py` | `selfhost/compiler.rpr`, `selfhost/ir_core.rpr` | Reaper HIR/MIR/CFG and verified IR; not the archive's statement-label pseudo-SSA |
| `compiler/codegen/bytecode_gen.py` | `selfhost/bytecode.rpr` | Reaper bytecode v1 expression lowering; separate general-program execution uses verified Reaper IR |
| `compiler/codegen/c17_emitter.py` | `selfhost/compiler.rpr`, `selfhost/compiler_authority.rpr` | Checked C17 subset only; not whole-language parity |
| `vm/runtime/vm.py` | `selfhost/vm_core.rpr`, `selfhost/runtime_core.rpr`, `selfhost/bytecode_vm.rpr` | Verified IR execution plus bounded expression bytecode VM |
| `compiler/driver/reaperc.py` | `selfhost/execution_kernel.rpr`, `selfhost/compiler_authority.rpr` | Reaper-owned compile/run/native entry points; Python CLI remains host bootstrap |
| `pkg/resolver/resolver.py` | `selfhost/package_contract.rpr`, `selfhost/package_resolver.rpr` | Deterministic offline lock/closure validation; replaces fake fixed-version resolution |
| `tools/formatter/rprfmt.py` | `universal_format` in `selfhost/universal_language_v1.rpr` | Trailing-whitespace removal, CRLF/CR normalization and final newline |
| `tools/linter/rprlint.py` | `universal_lint` in `selfhost/universal_language_v1.rpr` | Tab and 120-column diagnostics; compiler check remains the semantic lint pass |
| `tools/lsp/server.py` | `universal_lsp_dispatch` and `selfhost/lsp_positions.rpr` | Reaper-owned dispatch/UTF-16 mapping; host adapter still owns JSON framing and stdio |
| `tests/unit/test_compiler_vm.py` | `selfhost/universal_language_v1_tests.rpr` | Reaper-native positive, negative and boundary tests |

Generated `__pycache__` bytecode was discarded; it is not source and is not migrated.

## Public Reaper facade

`selfhost/universal_language_v1.rpr` exposes:

- `universal_check` — parse, analyze, lower, verify and optimize with the canonical compiler;
- `universal_run` — execute the verified IR through the Reaper execution kernel with explicit step/output limits;
- `universal_emit_c17` — emit only the subset accepted by the compiler-authority gate;
- `universal_compile_expression` / `universal_execute_expression` — use the existing expression bytecode v1 contract;
- `universal_resolve_offline_packages` — validate package manifest, lock, dependency closure and cache digests;
- `universal_format` / `universal_lint` — Reaper-authored source hygiene functions;
- `universal_lsp_dispatch` / `universal_lsp_position_to_offset` — normalized protocol dispatch and UTF-16 source-position mapping.

## Explicit non-claims

The archive's `async`/`await`, struct syntax, generic dynamic runtime, GC/arena behavior, network/crypto standard libraries, full JSON-RPC transport and unrestricted C17 code generation were specifications or placeholders, not completed features. This port does not claim they are implemented. The bytecode VM remains expression-only; the C17 backend remains a bounded subset; the LSP JSON parser/framing and the CLI process entry point remain host responsibilities. Each expansion requires its own language-contract migration and conformance evidence.

## Verification

`selfhost/universal_language_v1_tests.rpr` covers compiler stage provenance, VM execution, negative name resolution, C17 artifact production, expression bytecode execution, formatter/linter behavior, LSP dispatch/UTF-16 mapping and fail-closed package metadata. `.github/workflows/universal-language-v1.yml` runs the Reaper-native suite and a tree-walk/VM example. A green check demonstrates only those cases; it does not imply full backend parity or a Python-free bootstrap.
