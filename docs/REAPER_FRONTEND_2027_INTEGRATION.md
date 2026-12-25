# Reaper frontend 2027 — integration map

**Contract:** `reaper.frontend.integration/2027`  
**Compatibility:** additive hardening over the supported `.rpr` v1 surface.  
**Evidence status:** repository source inspected; the C17 lexer collision repair is merged in PR #1179. Full current-head CI is not yet recorded as passed.

## Executive summary

Reaper already has the pieces of a modern language frontend. The right direction is to make them behave as one versioned system—not to introduce a second lexer/parser beside the real repository implementation.

Canonical flow:

`source + syntax profile → lexer → token spans → program/expression parser → AST → diagnostics/recovery → semantic checks → typed IR → backend/runtime`

The three frontend implementations have different roles:

- **Reference:** `reaper/lexer.py` and `reaper/parser.py` provide the Python compatibility/reference path and differential oracle.
- **Native:** `src/lexer.c`, `src/parser.c`, `src/program_parser.c` and `include/reaper/ast.h` provide the C17 implementation and public AST boundary.
- **Self-hosted:** `selfhost/lexer.rpr`, `selfhost/parser.rpr`, `selfhost/program_parser.rpr` and the Reaper-native golden runner express bootstrap behavior and language-owned conformance.

They must converge on the same accepted syntax and observable diagnostics, while keeping implementation-specific ownership explicit.

## What already exists

| Area | Repository implementation | Honest boundary |
|---|---|---|
| Syntax profiles | `reaper/syntax_profiles.py`, exact aliases and `.rpr` / `.ka` / MOST profiles | A profile selects surface spelling; it does not automatically grant new semantics |
| Native lexer | `src/lexer.c`, UTF-8 validation, byte spans, source/token limits, token catalogue | Token storage currently uses heap allocation |
| Reference lexer | `reaper/lexer.py`, Unicode XID handling, source maps, bounded input, exact aliases | Must remain parity-tested against native behavior |
| Bootstrap lexer | `selfhost/lexer.rpr` | A narrower bootstrap implementation; its own limits are documented |
| Expression parser | C17 Pratt parser in `src/parser.c`; public AST and caller-owned arena API | The documented native M1 slice is not a complete universal parser |
| Program parser | `src/program_parser.c`, `reaper/parser.py`, `selfhost/program_parser.rpr` | Keep the expression parser and complete-program parser as explicit layers |
| Error recovery | `src/parser_recovery.c`, `include/reaper/parser_recovery.h`, `selfhost/parser_recovery.rpr` | Top-level balanced-delimiter recovery; not nested-block or incremental recovery |
| Diagnostics | `reaper/diagnostic_catalog.py`, `reaper/diagnostic_contract.py`, `selfhost/diagnostics.rpr`, `docs/errors/DIAGNOSTICS.md` | C parser error structs still carry message/position; one shared C diagnostic ABI remains a separate integration gate |
| Golden corpus | `tests/golden_runner.c`, `selfhost/frontend_golden_cases.rpr`, `selfhost/frontend_golden_runner.rpr`, `selfhost/frontend_golden_runner_tests.rpr` | The C runner uses fixed report storage and an arena for AST nodes, but its public lexer still allocates |
| Proposed grammar expansion | `docs/REAPER_GRAMMAR_V2_EXPANDED_RU.md` | Proposal only; it must not silently reinterpret v1 source |

The existing operator/token catalogue contains **666 reserved three-symbol entries**. A catalogue reservation is not an executable operator: the parser explicitly rejects unregistered catalogue tokens. Executable meaning requires a token contract, grammar production, AST representation, type/semantic rule, runtime/backend behavior and conformance tests.

## 2027 operator-collision rules

| Source spelling | Canonical result |
|---|---|
| `:::` | One reserved catalogue token; not executable |
| `::` | Canonical flow/pipeline operator |
| `::#quote` | Flow token followed by a line comment; not a metadata-tag token |
| `::bus` | Flow token followed by identifier `bus` |
| `+-`, `--`, `-` | Distinct existing spellings |
| `|>`, `|>>`, `|=>`, `-+` | Reject as complete unsupported spellings; never split into misleading shorter operators |

The native C17 lexer now rejects the full unsupported spelling before catalogue, pair and single-character fallback, and frees tokens already emitted for the failed input. The existing native regression test `test_contextual_operator_prefix_collisions` covers these cases. The Reaper-native contract also calls the actual bootstrap lexer and checks both accepted token streams and rejected sequences.

## What this does not claim

- The whole lexer+parser path is **not zero-allocation**. The AST can be built in caller-owned arena storage, but the current lexer owns dynamically allocated token text and buffers.
- The native C Pratt M1 expression parser is not the same thing as a complete language parser.
- Recovery is currently top-level and balanced-delimiter based. It does not recover inside a damaged nested block or provide lossless incremental parsing.
- A reserved catalogue entry does not implement its own operator semantics.
- The expressive-v2 grammar, metadata tags and broad operator families are not activated by this increment.
- Source review and a merged PR do not substitute for current-head CI results.

## Integration order

1. **Freeze the v1 collision contract.** Keep `::`, catalogue reservations, comments and unsupported prefixes deterministic across C17, Python and Reaper bootstrap.
2. **Unify diagnostics.** Move stable codes, severity, stage and source-span ownership into one native C contract, then adapt Python, CLI, Studio and self-hosted reports without renumbering existing IDs.
3. **Promote one golden corpus.** Keep positive, negative and recovery cases in Reaper-owned fixtures; have native C17, Python and self-hosted frontends emit comparable JSON results and byte/line/column spans.
4. **Strengthen recovery deliberately.** Add nested-block and editor/incremental recovery only with explicit synchronization rules and AST error-node semantics.
5. **Version new syntax.** Add contextual operators, metadata tags, safe access, ranges, spread, aggregates and richer match forms only through an opt-in grammar profile with parser/AST/type/runtime support.
6. **Gate semantic and backend parity.** Require the same source to produce compatible semantic diagnostics, typed IR and deterministic runtime behavior before a feature is promoted from experimental.

## Acceptance gate

For each frontend change, record the exact commit and current results for:

- native C17 configure/build and focused CTest targets;
- Python lexer/parser differential tests;
- Reaper self-hosted bootstrap/golden runner;
- positive, negative and recovery fixtures;
- diagnostic code and source-span parity;
- full required repository checks.

Statuses must remain `IMPLEMENTED`, `PARTIAL`, `PROTOTYPE`, `PLANNED`, `BROKEN` or `UNVERIFIED` according to current evidence. Do not promote a feature based on a roadmap, token catalogue or documentation example alone.
