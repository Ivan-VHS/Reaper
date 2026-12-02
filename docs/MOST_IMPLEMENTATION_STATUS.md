# MOST implementation status

**Status:** deprecated historical profile; no active source-language support.

| Surface | Historical record | Current status |
|---|---:|---|
| Russian keyword aliases | 54 | Archived only |
| Former executable aliases | 21 | Not accepted by active lexer |
| Former reserved aliases | 33 | Not accepted by active lexer |
| Separate parser/runtime | 0 | Never introduced |
| Current source syntax | Reaper ASCII grammar | Active |

| Slice | Current state | Evidence / next gate |
|---|---|---|
| C17 build and native lexer | implemented | `src/lexer.c`, `tests/test_lexer.c` |
| MOST lexical vocabulary | implemented | keyword/operator lexer tests; grammar is not implied |
| Semantic IR data model | implemented | `include/reaper/ir.h` |
| IR structural verifier | implemented | `src/ir.c`, `tests/test_ir.c` |
| Bounded fixed-point optimizer driver | implemented | `reaper_ir_optimize_fixed_point`; verified pass loop, 64-iteration ceiling, convergence report and idempotence tests |\n| Native C17 evolution evidence gate | implemented | `src/evolution.c`, `include/reaper/evolution.h`, `tests/test_evolution.c`; fail-closed acceptance gates and human approval requirement |
| OmniCore M1 language ingestion | implemented in Python reference package | `reaper/language_evolution.py`, `tests/test_language_evolution.py`, `docs/OMNICORE_LANGUAGE_EVOLUTION.md`; bounded source/grammar/manifest/trace ingestion, Python AST + optional Tree-sitter + structural fallback, UAST/OpaqueNode recovery, evidence extraction, deterministic proposal IDs and local evolution memory; proposal-only, not native C17 |\n| Checked i64 constant-folding pass | implemented | `src/optimizer.c`, `include/reaper/optimizer.h`, `tests/test_optimizer.c`; rejects signed overflow and verifies input/output IR |
| Pratt expression parser | implemented | `src/parser.c`, `include/reaper/ast.h` |
| Flat owned AST with source locations | implemented | `ReaperAstNode`; parser acceptance tests |
| Declaration/block grammar | planned | function/module/record declarations, blocks and recovery |
| Name resolution and static type checker | planned | symbol tables, inference, ADT/exhaustiveness tests |
| Ownership, borrow and region analysis | specified | CFG-based move/borrow checking and negative tests |
| Effect/capability checking | specified | explicit effect rows and denied-capability tests |
| Native code generation | planned | target ABI and executable conformance fixtures |
| WASM/Web Core | specified | WASI/browser host tests and capability boundary |
| Original 147-feature systems registry | specified | `docs/MOST_147_FEATURE_REGISTRY.md`; separate from the additional cognitive/text/data feature proposal set |
| Directed 20×20 MOST architecture matrix | specified | `language/most_matrix_20x20.json`; 400 traceable projections, not 400 implemented compiler features |
| Combinatorial matrix integrity validator | implemented | `tools/validate_most_matrix.py`, `tests/test_most_matrix.py`; verifies cardinality, pair coverage, traceability and fail-closed status |
| Cognitive 147-function proposal set | architecture input; implementation not claimed | Must be mapped into compiler primitives, deterministic stdlib and optional intelligence services with per-feature acceptance gates |
| 813-feature architecture map | specified | `docs/REAPER_813_FEATURE_ARCHITECTURE.md` |
| MOST bilingual bridge | planned | AST/Intent AST, canonical symbols, scoped domain dictionaries and equivalent IR tests |

## IR contract in this increment

The first IR slice is deliberately small and backend-neutral:
- nodes are stored in a caller-owned immutable array;
- each operand refers only to an earlier node, giving a deterministic topological order;
- source line/column are carried for later diagnostics;
- the verifier checks opcode, result type, operand presence, reference bounds and operand types;
- no parser, optimizer, ownership proof or machine-code generator is claimed.

Supported operations are integer constant, signed 64-bit addition (semantic overflow policy still needs to be fixed before lowering), and return. The next semantic increment must define checked/wrapping/saturating arithmetic explicitly and add a typed AST-to-IR lowering path.

## Expanded 813-feature roadmap

The original 147-feature registry remains intact. The continuation (148–813) is mapped in `docs/REAPER_813_FEATURE_ARCHITECTURE.md` into stable ranges: 148–220 bilingual frontend/MOST bridge; 221–310 types and mathematics; 311–410 concurrency and memory; 411–510 data and schemas; 511–610 security and resilience; 611–710 developer tooling; 711–813 integrations and host interaction. These are proposals with explicit implementation gates, not implemented APIs.

The architecture separates the Russian MOST layer from REAPER's canonical semantics: both source forms must lower to the same typed AST/IR. Morphology and synonyms may resolve names only; they may not alter types or execution semantics. Ambiguous Russian input must fail with a diagnostic rather than be guessed.

## Next acceptance-gated phase

**M1 is in progress.** The first expression-parser slice now provides a Pratt parser for literals, identifiers, unary/binary operators, calls and `~>`/`|>` flow expressions, with source line/column metadata and malformed-expression tests. Remaining M1 work: module/declaration/block grammar, complete source spans (byte offsets and end positions), structured diagnostics, and parser/formatter agreement. M2 (MOST name/domain resolver and bilingual lowering) depends on those stable contracts. Do not implement morphology heuristics in the lexer or create a second runtime for MOST.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Python remains a compatibility oracle until C17 semantic parity is demonstrated. This branch does not remove Python or claim full native interpreter parity.


## Consolidated 666-function registry

`language/functions_666.json` содержит 666 стабильных MOST API/feature contracts (147 прежних предложений + 519 расширений). Это каталог спецификации и source traceability, не 666 исполняемых функций. См. `docs/MOST_FUNCTIONS_666.md`; проверка: `python tools/validate_most_functions.py`.

В текущей ветке native C17 есть частичный frontend (lexer, expression parser, owned AST/source positions, integer lowering slice and verified IR). Полный MOST grammar, intent resolver, static type/effect/ownership analysis и native backend ещё не завершены. Python reference runtime и внешние C11/Python-проекты помечены отдельно; все 666 записей сейчас имеют `most_native=false`.
