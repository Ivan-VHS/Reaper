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
| REAPER lexical vocabulary | implemented | keyword/operator lexer tests; grammar is not implied |
| Russian REAPER keyword aliases | implemented in Python reference | reaper/lexer.py maps 54 exact spellings: 21 runtime-supported aliases and 33 lexical reservations; parity is checked against language/most_keyword_aliases.json |
| C17 Russian alias canonicalization | implemented lexical API | reaper_token_canonical_text() canonicalizes all 54 aliases while preserving original token text; tests/test_lexer.c |
| Python/C17 source columns for valid UTF-8 | implemented | C17 counts UTF-8 code points; tests/test_lexer.c |
| 20-principle Russian native profile | specified | language/most_russian_native_profile.json; docs/MOST_RUSSIAN_NATIVE_PROFILE.md |
| Alias manifest parity validator | implemented | tools/validate_most_keywords.py; tests/test_most_russian_profile.py |
| Semantic IR data model | implemented | `include/reaper/ir.h` |
| IR structural verifier | implemented | `src/ir.c`, `tests/test_ir.c` |
| Bounded fixed-point optimizer driver | implemented | `reaper_ir_optimize_fixed_point`; verified pass loop, 64-iteration ceiling, convergence report and idempotence tests |\n| Native C17 evolution evidence gate | implemented | `src/evolution.c`, `include/reaper/evolution.h`, `tests/test_evolution.c`; fail-closed acceptance gates and human approval requirement |
| OmniCore M1 language ingestion | implemented in Python reference package | `reaper/language_evolution.py`, `tests/test_language_evolution.py`, `docs/OMNICORE_LANGUAGE_EVOLUTION.md`; bounded source/grammar/manifest/trace ingestion, Python AST + optional Tree-sitter + structural fallback, UAST/OpaqueNode recovery, evidence extraction, deterministic proposal IDs and local evolution memory; proposal-only, not native C17 |\n| Checked i64 constant-folding pass | implemented | `src/optimizer.c`, `include/reaper/optimizer.h`, `tests/test_optimizer.c`; rejects signed overflow and verifies input/output IR |
| Pratt expression parser | implemented | `src/parser.c`, `include/reaper/ast.h` |
| Flat owned AST with source locations | implemented | `ReaperAstNode`; parser acceptance tests |
| Declaration/block grammar | planned | function/module/record declarations, blocks and recovery |
| Name resolution and static type checker | planned | symbol tables, inference, ADT/exhaustiveness tests |
| Separate MOST intent resolver | deprecated / excluded | МОСТ uses exact aliases and the existing REAPER name resolver; no independent dictionary or intent stage |
| Integer AST-to-IR lowering slice | implemented | `src/lower.c`, `include/reaper/lower.h`, `tests/test_lower.c`; integer literals and binary `+` lower to verified IR; unsupported AST kinds fail explicitly |
| Ownership, borrow and region analysis | specified | CFG-based move/borrow checking and negative tests |
| Effect/capability checking | specified | explicit effect rows and denied-capability tests |
| Native code generation | planned | target ABI and executable conformance fixtures |
| WASM/Web Core | specified | WASI/browser host tests and capability boundary |
| Original 147-feature systems registry | specified | `docs/MOST_147_FEATURE_REGISTRY.md`; separate from the additional cognitive/text/data feature proposal set |
| Directed 20×20 MOST architecture matrix | specified | `language/most_matrix_20x20.json`; 400 traceable projections, not 400 implemented compiler features |
| Combinatorial matrix integrity validator | implemented | `tools/validate_most_matrix.py`, `tests/test_most_matrix.py`; verifies cardinality, pair coverage, traceability and fail-closed status |
| Cognitive 147-function proposal set | architecture input; implementation not claimed | Must be mapped into compiler primitives, deterministic stdlib and optional intelligence services with per-feature acceptance gates |
| 813-feature architecture map | specified | `docs/REAPER_813_FEATURE_ARCHITECTURE.md` |
| Separate MOST bilingual bridge | deprecated / excluded | exact keyword aliases enter the REAPER token stream; no second frontend or resolver |

## IR contract in this increment

The current native parser accepts exactly one REAPER expression and produces a flat, owned AST. It does not yet parse the complete REAPER declaration/block grammar. Russian keyword aliases do not define a separate grammar:
- integer/decimal/string/boolean/null literals and identifiers;
- prefix arithmetic/logical operators;
- arithmetic, comparison, equality, boolean, null-coalescing and flow operators;
- documented precedence and right-associative exponentiation;
- parentheses and a maximum nesting depth of 256;
- source line/column on every node;
- rejects malformed expressions and trailing tokens.

Supported operations are integer constant, signed 64-bit addition (semantic overflow policy still needs to be fixed before lowering), and return. The next semantic increment must define checked/wrapping/saturating arithmetic explicitly and add a typed AST-to-IR lowering path.

## Expanded 813-feature roadmap

The original 147-feature registry remains intact. The continuation (148–813) is mapped in `docs/REAPER_813_FEATURE_ARCHITECTURE.md` into stable ranges: 148–220 bilingual frontend/MOST bridge; 221–310 types and mathematics; 311–410 concurrency and memory; 411–510 data and schemas; 511–610 security and resilience; 611–710 developer tooling; 711–813 integrations and host interaction. These are proposals with explicit implementation gates, not implemented APIs.

The architecture separates the Russian MOST layer from REAPER's canonical semantics: both source forms must lower to the same typed AST/IR. Morphology and synonyms may resolve names only; they may not alter types or execution semantics. Ambiguous Russian input must fail with a diagnostic rather than be guessed.

## Next acceptance-gated phase

1. REAPER is the only language, parser, semantic model and runtime.
2. МОСТ maps exact Russian keyword spellings to existing REAPER tokens before the same parser.
3. No separate МОСТ parser, AST, type checker, intent resolver, standard library or backend is permitted.
4. No stemming, guessed inflection, synonym lookup or probabilistic meaning selection occurs during compilation.
5. Russian identifiers are ordinary REAPER identifiers and use the existing REAPER name resolver.
6. A feature is implemented only when REAPER semantics, API, tests, documentation and target behavior have acceptance evidence.

## Next acceptance-gated phases

- **M1 continuation:** declarations, blocks, source-span propagation, parser recovery and parser fuzz tests.
- **M2:** complete REAPER grammar and parser; exact Russian aliases enter the same parser.
- **M3:** REAPER name resolution, typed AST, type/effect checking and expansion of lowering to the full typed expression set.
- **M4:** ownership/region analysis, contracts and resource-effect verification.
- **M5:** native code generation and target ABI conformance.
- **M6:** runtime, standard library, WASM and host capabilities.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Python remains a compatibility oracle until C17 semantic parity is demonstrated. This branch does not remove Python or claim full native interpreter parity.


## МОСТ: implementation boundary

МОСТ is a Russian-first exact-alias surface over REAPER, not a second compiler. The Python/C17 lexers recognize 54 exact aliases; 21 are executable through the REAPER 0.1 reference grammar and 33 are reserved lexically for future grammar milestones. The canonical manifest checks cross-lexer parity. No separate grammar, AST, runtime, morphology engine or synonym resolver is planned. The 66 rules are readability guidance only; see docs/MOST_LANGUAGE_SPEC.md, docs/MOST_RUSSIAN_NATIVE_PROFILE.md and docs/MOST_RUSSIAN_66_RULES.md.


## MOST Function Registry 666

The current registry contains 666 API/feature contracts, not 666 implemented runtime functions. Every entry currently declares `most_native=false`; external Python/C11 APIs are tracked separately from the native MOST surface. Promotion to implemented requires typed signatures, effect/capability and ownership contracts, resource bounds, executable conformance tests, documentation and source mapping. Run `python tools/validate_most_functions.py`.


## Russian-native profile v0.2.0

The profile defines 20 engineering dimensions spanning Russian-first source syntax, deterministic lexical mapping, UTF-8 source positions, canonical IR boundaries, explicit system capabilities, modularity, author rights and third-party license compliance. The structured source is `language/most_russian_native_profile.json`. Run `python tools/validate_most_keywords.py` to validate alias parity and profile cardinality. The profile does not promote the 33 lexical reservations into supported grammar.
