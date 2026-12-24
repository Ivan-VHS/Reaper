# Reaper frontend operator collision contract — 2027

**Contract:** `reaper.frontend.operator-collisions/2027`  
**Compatibility:** additive frontend hardening; existing `.rpr` meanings remain unchanged.  
**Authority:** `selfhost/frontend_operator_contract_2027.rpr` is the Reaper-native policy oracle. The C17 native lexer, Python reference lexer and Reaper-written bootstrap lexer must conform to the same cases. The Reaper-native contract invokes the actual bootstrap lexer for accepted and rejected spellings.

## Decisions

| Spelling | Required interpretation |
|---|---|
| `:::` | One reserved catalogue token; not an executable operator |
| `::` | Canonical flow/pipeline operator |
| `::#quote` | `::` followed by a line comment; not a metadata-tag token |
| `::bus` | `::` followed by the identifier `bus` |
| `+-`, `--`, `-` | Distinct existing operator spellings |
| `|>`, `|>>`, `|=>`, `-+` | Reject the complete unsupported spelling; never split it into shorter operators |

## Implementation requirements

1. Check forbidden compound prefixes before pair and single-character fallback.
2. On a lexical error, release already-emitted tokens and return an empty token array.
3. Preserve UTF-8 byte spans, one-based source coordinates, existing token kinds and the public lexer ABI.
4. Keep catalogue reservations distinct from executable operators. A reserved token has no executable semantics until parser, AST, type rules and runtime semantics are explicitly registered.
5. Keep `.rpr` v1 behavior stable. New operator families require an opt-in grammar profile and conformance fixtures before activation.
6. Run native C17 lexer tests and the Reaper self-hosted contract runner. Source review alone is not a test pass.

## Scope boundary

This increment repairs a concrete C17/reference parity defect and installs the language-owned contract. It does **not** implement metadata tags, a new pipeline operator family, arbitrary operator overloading, or the full proposed v2 grammar.
