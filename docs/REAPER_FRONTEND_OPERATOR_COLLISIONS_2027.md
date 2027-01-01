# Reaper frontend operator collision contract — 2027

**Contract:** `reaper.frontend.operator-collisions/2027`  
**Compatibility:** additive frontend hardening; established `.rpr` meanings remain unchanged.  
**Authority:** `selfhost/frontend_operator_contract_2027.rpr` is the Reaper-native policy oracle. The Python reference lexer, C17 native lexer and Reaper-written bootstrap lexer must conform to the same cases.

## Decisions

| Spelling | Required interpretation |
|---|---|
| `:::` | One reserved catalogue token; not an executable operator |
| `::` | Canonical flow/pipeline operator; an indented line-leading form is the pipeline continuation token |
| `::#quote` | One metadata tag, recognized before `#` can begin a comment |
| `::bus` | A registered domain tag only at statement start; the parser rejects it until a directive production exists |
| `value::bus` | Ordinary `::` pipeline followed by identifier `bus` |
| `+-`, `-` | Existing distinct operator spellings |
| `--`, `-+`, `...`, `=>`, `|>>`, `|=>`, `&&&`, `|||`, `<<<`, `>>>`, `::@`, `::*`, `::?`, `::!` | Preserved as complete reserved tokens; parser rejects them until semantics are registered |
| `|>` | Rejected as one unsupported spelling; never split into shorter operators |
| `?.`, `??`, `..=`, `..<` | Recognized compound operators in the reference grammar |

## Implementation requirements

1. Check forbidden compound prefixes using longest-match scanning before pair and single-character fallback.
2. On a lexical error, release already-emitted tokens and return an empty token array.
3. Preserve UTF-8 byte spans, one-based source coordinates, existing token kinds and the public lexer ABI.
4. Keep catalogue reservations distinct from executable operators. A reserved token has no executable semantics until parser, AST, type rules and runtime semantics are explicitly registered.
5. Keep the Reaper reference lexer, native C17 lexer and self-hosted conformance fixtures aligned. New operator families require an explicit compatibility decision and executable tests.
6. Run Python language tests, native C17 lexer tests and the Reaper self-hosted contract runner. Source review alone is not a test pass.

## Scope boundary

This contract repairs lexical ambiguity and token preservation. It does **not** implement metadata directives, domain-tag productions, arbitrary operator overloading, or an OS/hardware execution backend.
