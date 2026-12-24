# Native parser M1

**Status:** implemented slice, not a complete language parser.

| Included | Excluded |
|---|---|
| C17 Pratt parser for one expression | declaration/block grammar |
| owned flat AST, 32-bit node indices | name/type resolution |
| source line/column per node | runtime execution |
| literals, Unicode identifiers, operators | native code generation |
| bounded nesting depth 256 | complete language implementation |

Malformed grouping and trailing tokens fail explicitly. MOST exact aliases canonicalize to REAPER tokens before this parser. CMake/CTest verifies the supported slice.

The parser itself still accepts one expression, not a complete program. A separate, limited backend now lowers signed i64 expressions (integer literals, unary signs and binary `+`, `-`, `*`, `/`) through verified IR to x86-64 System V ELF assembly. This does not expand the parser grammar to declarations or blocks. See [Native compiler](NATIVE_COMPILER.md) for the backend contract and target limits.

## Operator collision contract

The native lexer and expression parser preserve Reaper's existing operator ownership:

- `::` remains the canonical pipeline operator; `:::` is a reserved catalogue token.
- `#` begins a line comment, so `::#name` is not a metadata-tag token.
- `::bus` is tokenized as the pipeline operator followed by the identifier `bus`; domain tags are not introduced by the bootstrap example.
- `|>`, `|>>`, `|=>` and `-+` fail as complete unsupported sequences instead of fragmenting into misleading shorter tokens.
- ZDMO's executable infix tokens `+-`, `--`, `=+` and `=$=` remain atomic. The Pratt parser keeps `=+` and `=$=` right-associative, matching the reference grammar.

The C17 lexer still owns token text allocations. The parser can build its AST in a caller-owned arena, but this is not a fully zero-allocation frontend. Token source spans and the existing allocation/ownership APIs remain unchanged. The Python reference and Reaper-authored bootstrap frontends receive matching prefix-collision fixtures; their complete language coverage is still governed by the existing parity gates.
