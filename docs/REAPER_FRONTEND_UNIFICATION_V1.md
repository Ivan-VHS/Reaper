# Reaper frontend unification contract v1

**Contract:** `reaper.frontend-contract.v1`  
**Source of truth:** `grammar/reaper_frontend_contract.v1.json`  
**Generated adapters:** Python, C17, and Reaper bootstrap  
**Compatibility:** existing syntax profiles remain explicit; this contract does not silently widen `.rpr` or `.rpr2`.

## Architecture: one contract, three frontends

Reaper keeps three frontends because they serve different jobs. Unification means they share versioned invariants and report their remaining differences, not that one implementation is copied into every runtime.

The ten kernel layers are:

1. source-profile selection and normalization;
2. lexing and token-stream invariants;
3. token catalog and exact aliases;
4. operator precedence and associativity;
5. statement/expression grammar dispatch;
6. canonical AST construction;
7. source spans and source-map projections;
8. structured diagnostics;
9. bounded parser recovery;
10. canonical AST serialization.

The 15 extended services tracked by the same contract are bounded lookahead, contextual keywords, versioned profiles, generic type expressions, typed function signatures, pattern destructuring, match guards/exhaustiveness, loop-control context, structured attempt/recover/finally, stable diagnostic codes, localized diagnostics, UTF-8/code-point/UTF-16 coordinates, partial-AST recovery, cross-frontend AST normalization, and a golden conformance corpus.

The contract sets a measurable **2× coverage target**: at least twice the currently shared executable grammar surface, counted only by golden fixtures that pass on all three frontends. This is a target, not a statement that the target has already been reached.

## Generated precedence and resource limits

Do not edit precedence tables independently in source files. Edit the JSON contract, then run:

```sh
python tools/generate_parser_contract.py
python tools/generate_parser_contract.py --check
```

The generator produces:

- `reaper/parser_contract_generated.py` for the Python reference parser;
- `include/reaper/parser_contract_generated.h` for the C17 expression parser and public AST depth bound;
- `selfhost/parser_contract_generated.rpr` for the self-hosted expression/program parsers.

All frontends preserve their versioned profile names. The contract also checks that the common operator sequence has the same binding order across Python expressive-v2, C17 expressive-v2, and the bootstrap parser. Operators may share one precedence group when the language defines them as comparisons.

The resource policy is also generated: block depth 256, expression depth 256, pattern depth 128, type depth 128, recovery default 64 diagnostics, and a hard recovery cap of 256.

## Canonical AST mapping

The JSON contract maps canonical node concepts to each frontend's representation. Python uses named `Node.kind` values, C17 uses the `ReaperAstKind` enum and index-linked nodes, and self-host uses the compact `[kind, token, value, children]` array form.

The contract currently describes the common executable core plus planned or partial nodes such as `match`, `attempt`, and `throw`. A declared mapping is not proof that every backend implements that node. The matrix is used to make unsupported paths visible rather than silently pretending they are equivalent.

## Recovery report envelope

All three recovery APIs map to the same logical fields:

| Logical field | Python | C17 | Self-host |
|---|---|---|---|
| Parsed results | `ParseReport.tree` | `report.roots[]` | `REPORT[1]` |
| Diagnostics | `ParseReport.diagnostics` | `report.diagnostics[]` | `REPORT[2]` |
| Dropped count | `diagnostics_dropped` | `diagnostics_dropped` | `REPORT[3][2]` |
| Truncation | `diagnostics_truncated` | `diagnostics_truncated` | `REPORT[3][3]` |

Python exposes `parse_recovering()` and `Parser.parse_recovering()`. Strict `parse()` remains fail-fast. C17 and self-host recovery are still top-level segment recovery; nested statement recovery is not claimed to be at parity yet.

The parser API is exported from the package root:

```python
from reaper import ParseReport, parse, parse_recovering
```

## Current implementation boundary

| Frontend | Contract integration | Remaining gap |
|---|---|---|
| Python | Generated v1/v2 precedence, associativity, depth and recovery limits; nested recovery; trailing commas | Full lowering/backend support still depends on semantic and runtime stages |
| C17 | Generated native v1/v2 precedence and associativity; generated depth bound; C tests check the common operator order | Program grammar/AST remains a smaller subset; recovery is top-level |
| Self-host | Shared generated operator/associativity module imported by expression and program parsers; bootstrap dependency closure updated | Bootstrap grammar and AST still cover a smaller subset; recovery is top-level |

## Verification

The Python regression suite checks generator freshness, table equality with the JSON source, common operator ordering, Pratt associativity, and the recovery-envelope schema:

```sh
python -m unittest tests.test_parser_contract tests.test_parser_recovery
```

The native C test suite checks the same common operator order through the generated C adapter. The bootstrap subset manifest includes the generated self-host contract module as an explicit dependency. The full parser-parity goal remains open until common golden programs are accepted with equivalent normalized ASTs by all three frontends.
