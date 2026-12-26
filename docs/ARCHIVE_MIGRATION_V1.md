# Archive migration to canonical Reaper v1

This record covers every file in the two supplied archives. It is a migration ledger, not a claim that every binary, build file, or foreign runtime was converted into `.rpr`. The repository language profile keeps build/host adapters and native C17 mechanisms in their owning formats and forbids mass translation of non-language files.

## Result

- Source entries reviewed: **44** (first archive: 20; second archive: 24).
- Ported executable examples: `examples/archive_migration/hello_world.rpr` and `examples/archive_migration/fibonacci.rpr`.
- Behavioral regressions: `tests/test_archive_migration.py` runs both examples through the tree-walk interpreter and VM.
- Native C17 admission scan: `reaper_source_audit_rpr` lexes a source unit and reports token, identifier, `::` and catalogue-operator counts. It does not rewrite source or certify parser/runtime support.
- Generated `.pyc` entries are excluded. Packaging, CI, host CLI and C build files remain in their appropriate formats.

## Language boundary decisions

1. The first archive's `|>` operator is incompatible with the repository's canonical Reaper grammar. Reaper uses `::` for data flow; `|>` is intentionally rejected before shorter-token fallback in both Python and C17 frontends. The migrated flow example therefore uses `5 :: double :: add_ten`.
2. The second archive's `fn`/`let`/`return` family is a separate implementation of overlapping behavior. Existing root Reaper modules already own lexing, parsing, AST, reference execution, VM, type checking and compiler stages. Those modules are the replacement; the duplicate Python compiler/VM is not copied into the product tree.
3. Archive standard-library imports (`math`, `crypto`, `json`) are not silently rebound to similarly named or differently scoped modules. Their mapping is marked for explicit API review rather than a fake port.
4. Python modules are retained only where the repository language profile identifies bootstrap/host compatibility responsibility. This migration does not claim Python-free self-hosting.
5. Build manifests, Docker, workflow YAML, Python package markers and C17 source are not `.rpr` source and remain in their owning formats.

## Inventory by file

| Archive | Source path | Disposition | Canonical target / reason |
|---|---|---|---|
| `reaper-1.0.0 (1).zip` | `Dockerfile` | `retained-host-infrastructure` | Dockerfile; existing host container build contract — Docker is packaging infrastructure, not Reaper source. |
| `reaper-1.0.0 (1).zip` | `README.md` | `replaced-by-migration-record` | docs/ARCHIVE_MIGRATION_V1.md — Archive overview and language claims reconciled into the migration record. |
| `reaper-1.0.0 (1).zip` | `pyproject.toml` | `retained-host-infrastructure` | pyproject.toml — Keep Python packaging as the declared bootstrap/compatibility adapter. |
| `reaper-1.0.0 (1).zip` | `.github/workflows/ci.yml` | `retained-host-infrastructure` | .github/workflows/ — CI workflow files remain YAML host automation. |
| `reaper-1.0.0 (1).zip` | `tests/test_reaper.py` | `ported-regression-coverage` | tests/test_archive_migration.py; tests/test_archive_migration.c — Core flow/runtime behavior is re-exercised through tree-walk/VM and C17 lexer audit. |
| `reaper-1.0.0 (1).zip` | `tests/__pycache__/test_reaper.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-1.0.0 (1).zip` | `examples/hello_world.rpr` | `ported-example` | examples/archive_migration/hello_world.rpr — Legacy |> flow is rewritten to canonical ::. |
| `reaper-1.0.0 (1).zip` | `core_c/Makefile` | `retained-host-infrastructure` | CMakeLists.txt — Native build orchestration remains CMake. |
| `reaper-1.0.0 (1).zip` | `core_c/reaper_core.c` | `replaced-by-c17-core` | src/lexer.c; src/source_audit.c; include/reaper/source_audit.h — The small C stub is superseded by the repository C17 frontend and bounded source-audit API. |
| `reaper-1.0.0 (1).zip` | `src/reaper/cli.py` | `replaced-by-canonical-cli` | reaper/cli.py; reaper/compiler_cli.py; reaper/format_cli.py — The root toolchain already owns CLI/build/format commands. |
| `reaper-1.0.0 (1).zip` | `src/reaper/interpreter.py` | `replaced-by-reference-runtime` | reaper/runtime.py; reaper/vm.py — The repository already has a fuller reference interpreter and VM. |
| `reaper-1.0.0 (1).zip` | `src/reaper/parser.py` | `replaced-by-canonical-parser` | reaper/parser.py; selfhost/parser.rpr; selfhost/program_parser_core.rpr — Use the repository parser and Reaper-authored bootstrap parser. |
| `reaper-1.0.0 (1).zip` | `src/reaper/ast_nodes.py` | `replaced-by-canonical-ast` | reaper/parser.py; selfhost/ast.rpr; selfhost/typed_ast.rpr — Canonical syntax and typed AST already exist. |
| `reaper-1.0.0 (1).zip` | `src/reaper/lexer.py` | `replaced-by-canonical-lexer` | reaper/lexer.py; selfhost/lexer.rpr; src/lexer.c — Use existing profile-aware Python, Reaper-authored and C17 lexers. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__init__.py` | `retained-bootstrap-package` | reaper/__init__.py — Package initialization remains adapter packaging. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__pycache__/ast_nodes.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__pycache__/parser.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__pycache__/lexer.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__pycache__/interpreter.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-1.0.0 (1).zip` | `src/reaper/__pycache__/__init__.cpython-310.pyc` | `excluded-generated` | none — Generated Python bytecode is excluded. |
| `reaper-lang-v1.0.0.zip` | `reaper_cli.py` | `replaced-by-canonical-cli` | reaper/cli.py; reaper/compiler_cli.py; reaper/format_cli.py — The root CLI already owns run, compile, REPL and formatting entry points. |
| `reaper-lang-v1.0.0.zip` | `pyproject.toml` | `retained-host-infrastructure` | pyproject.toml — Build/package metadata remains in the host packaging format. |
| `reaper-lang-v1.0.0.zip` | `README.md` | `replaced-by-migration-record` | docs/ARCHIVE_MIGRATION_V1.md — Migration disposition and evidence are consolidated in one record. |
| `reaper-lang-v1.0.0.zip` | `docs/SPEC.md` | `reconciled-with-canonical-spec` | docs/COMPILER_FOUNDATIONS_V1.md; docs/COMPILER_PIPELINE_V1.md; docs/REAPER_COMPILER_CONTRACTS_V2_RU.md — The archive grammar is not imported as a second normative grammar. |
| `reaper-lang-v1.0.0.zip` | `tests/test_reaper.py` | `ported-regression-coverage` | tests/test_archive_migration.py; tests/test_language_v2.py; tests/test_archive_migration.c — Behavior is checked against root tree-walk/VM and the C17 frontend. |
| `reaper-lang-v1.0.0.zip` | `examples/stdlib_demo.rpr` | `not-directly-ported-api-mismatch` | stdlib/; reaper/stdlib/ — math/crypto/json imports need explicit API mapping; they are not silently rebound. |
| `reaper-lang-v1.0.0.zip` | `examples/fibonacci.rpr` | `ported-example` | examples/archive_migration/fibonacci.rpr — Recursion/loop example is rewritten using craft/yield/when/each. |
| `reaper-lang-v1.0.0.zip` | `examples/hello.rpr` | `ported-example` | examples/archive_migration/hello_world.rpr — Basic output example is folded into the migrated flow-first example. |
| `reaper-lang-v1.0.0.zip` | `reaper/__init__.py` | `retained-bootstrap-package` | reaper/__init__.py — Keep the package boundary for host adapter compatibility. |
| `reaper-lang-v1.0.0.zip` | `reaper/tools/repl.py` | `replaced-by-canonical-tooling` | reaper/cli.py — The installed REPL entry point is owned by the root CLI. |
| `reaper-lang-v1.0.0.zip` | `reaper/tools/pkg.py` | `replaced-by-canonical-tooling` | reaper/package_manager.py; selfhost/package_resolver.rpr — Package resolution already has canonical implementations. |
| `reaper-lang-v1.0.0.zip` | `reaper/tools/linter.py` | `replaced-by-canonical-tooling` | reaper/cli.py --check; reaper/compiler.py; reaper/typecheck.py — Static diagnostics and type checking are integrated into the root pipeline. |
| `reaper-lang-v1.0.0.zip` | `reaper/tools/formatter.py` | `replaced-by-canonical-tooling` | reaper/format_cli.py; reaper/formatter.py — Formatting is a root toolchain responsibility. |
| `reaper-lang-v1.0.0.zip` | `reaper/tools/__init__.py` | `retained-bootstrap-package` | none — Empty package marker, not product-language logic. |
| `reaper-lang-v1.0.0.zip` | `reaper/stdlib/builtins.py` | `replaced-by-runtime-contracts` | reaper/runtime.py; reaper/system_functions.py; reaper/stdlib/system.rpr; stdlib/ — Host builtins remain adapters; Reaper standard-library modules own source APIs. |
| `reaper-lang-v1.0.0.zip` | `reaper/stdlib/__init__.py` | `retained-bootstrap-package` | none — Empty package marker, not product-language logic. |
| `reaper-lang-v1.0.0.zip` | `reaper/vm/vm.py` | `replaced-by-canonical-vm` | reaper/vm.py; selfhost/vm_core.rpr; selfhost/bytecode_vm.rpr — Root and Reaper-authored VM stages exist; expression VM v1 remains bounded. |
| `reaper-lang-v1.0.0.zip` | `reaper/vm/__init__.py` | `retained-bootstrap-package` | none — Empty package marker, not product-language logic. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/compiler.py` | `replaced-by-canonical-compiler` | reaper/compiler.py; selfhost/compiler.rpr; selfhost/compiler_core.rpr — Canonical typed/compiler stages remain authoritative. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/parser.py` | `replaced-by-canonical-parser` | reaper/parser.py; selfhost/parser.rpr; selfhost/program_parser_core.rpr — Current parser remains the single language grammar authority. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/ast_nodes.py` | `replaced-by-canonical-ast` | reaper/parser.py; selfhost/ast.rpr; selfhost/typed_ast.rpr — Existing syntax/typed AST modules replace the archive AST. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/lexer.py` | `replaced-by-canonical-lexer` | reaper/lexer.py; selfhost/lexer.rpr; src/lexer.c — Existing profile-aware and native lexers replace the duplicate lexer. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/tokens.py` | `replaced-by-token-catalog` | reaper/token_catalog.py; src/token_catalog.c — Use stable token identities and operator catalogues. |
| `reaper-lang-v1.0.0.zip` | `reaper/compiler/__init__.py` | `retained-bootstrap-package` | none — Empty package marker, not product-language logic. |

## Verification boundary

The supplied archives' original test suites passed 4/4 and 5/5 before migration. The new repository-side fixtures and C17 API are added for CI; they are not declared passed until the target repository's CI runs them. The self-hosted bytecode VM remains an expression-only v1 profile, while broader behavior is tested through the root tree-walk/VM engines. A passing lexical audit is not proof of parse, type, backend, native-target or self-hosting parity.
