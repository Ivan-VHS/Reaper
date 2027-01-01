# Reaper .rpr syntax — implemented grammar profile v1

**Profile:** `reaper.syntax/implemented-v1`  
**Normative semantics:** [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md)  
**Status:** describes the grammar accepted by the current reference lexer/parser, not every reserved token or proposed Reaper syntax.

## 1. Conformance boundary

This grammar is intentionally narrower than the token catalog. A word may be reserved by the lexer without having an executable parser production. In particular, catalog-only operators are emitted as `CATALOG_OPERATOR` and rejected by the parser. The implemented profile includes `match`/`case` with optional boolean guards, loop-local `break`/`continue`, and structured `attempt`/`recover`/`finally`. The `if` token is valid as a match guard, not as a standalone conditional statement. Reserved words such as `module`, `pub`, `fn`, `struct`, `enum`, `trait`, `impl`, `type`, `const`, `let`, `mut`, `return`, `else`, `region`, `raw`, `arena`, `signal`, `async`, `await`, `test`, `comptime`, `requires`, `ensures`, `unsafe`, `extern`, `where`, `drop`, `for` and `defer` do not become valid .rpr statements merely by being present in the alias/catalog registry.

A single `=` token is lexed but is not an assignment production. Reaper assignment syntax in this profile is `:=`.

## 2. EBNF

The grammar below is expressed over lexer tokens. `NEWLINE` is a real token for LF; spaces, tabs and carriage returns are skipped.

```ebnf
program             = { NEWLINE }, [ statement, { statement-separator, statement } ],
                      { NEWLINE }, EOF ;

statement-separator = NEWLINE, { NEWLINE } ;

statement           = import-statement
                    | export-statement
                    | morph-declaration
                    | declaration
                    | reassignment
                    | emit-statement
                    | yield-statement
                    | function-declaration
                    | when-statement
                    | match-statement
                    | each-statement
                    | while-statement
                    | loop-control-statement
                    | attempt-statement
                    | throw-statement
                    | expression-statement ;

import-statement    = "import", STRING, [ "as", IDENT ] ;

export-statement    = "export", ( declaration | "craft", IDENT, "(", [ parameters ], ")", block
                                | IDENT ) ;

declaration         = ( "make" | "vary" ), IDENT, [ ":", fixed-width-type ], ":=", expression ;
fixed-width-type    = "i8" | "u8" | "i16" | "u16" | "i32" | "u32" | "i64" | "u64" ;
type-expression     = [ "&", [ "mut" ] ], IDENT,
                      [ "<", type-expression, { ",", type-expression }, ">" ] ;
reassignment        = "change", IDENT, ":=", expression ;
emit-statement      = "emit", expression ;
yield-statement     = "yield", [ expression ] ;

function-declaration
                    = "craft", IDENT, "(", [ parameters ], ")", block ;

morph-declaration  = "morph", IDENT, "{", { morph-role }, "}" ;
morph-role         = ROLE, (":=", expression
                    | "(", [ typed-parameters ], ")", [ "->", type ],
                      [ "effects", "(", [ IDENT, { ",", IDENT } ], ")" ], block) ;
typed-parameters   = IDENT, [ ":", type ], { ",", IDENT, [ ":", type ] } ;
ROLE               = "noun" | "adjective" | "verb" | "adverb"
                    | "participle" | "gerund" | "pronoun" | "numeral" ;
parameters          = IDENT, { ",", IDENT } ;

when-statement      = "when", expression, block, [ "otherwise", block ] ;
match-statement     = "match", expression, "{", { NEWLINE }, case-clause,
                      { { NEWLINE }, case-clause }, { NEWLINE }, "}" ;
case-clause         = "case", pattern, [ "if", expression ], block ;
pattern             = literal | IDENT | "_"
                    | IDENT, "(", [ pattern-list ], ")"
                    | "[", [ pattern-list ], "]"
                    | "{", [ map-pattern-list ], "}" ;
pattern-list        = pattern, { ",", pattern } ;
map-pattern-list    = (IDENT | STRING), ":", pattern,
                      { ",", (IDENT | STRING), ":", pattern } ;
each-statement      = "each", IDENT, "in", expression, block ;
while-statement     = "loop", "while", expression, block ;
loop-control-statement = "break" | "continue" ;
attempt-statement   = "attempt", block, { "recover", IDENT, [ IDENT ], block },
                      [ "finally", block ] ;
throw-statement     = "throw", expression ;

block               = "{", { NEWLINE }, [ statement,
                      { statement-separator, statement }, { NEWLINE } ], "}" ;

expression-statement = expression ;

expression          = pipeline ;
pipeline            = option-fallback, { "::", option-fallback } ;
option-fallback     = disjunction, [ "??", option-fallback ] ;
disjunction         = conjunction, { "or", conjunction } ;
conjunction         = comparison, { "and", comparison } ;
comparison          = range, { ("==" | "!=" | "<" | "<=" | ">" | ">=" | "in"), range } ;
range               = concatenation, [ (".." | "..=" | "..<"), concatenation ] ;
concatenation       = sum, { "++", sum } ;
sum                 = product, { ("+" | "-"), product } ;
product             = exponent, { ("*" | "/" | "//" | "%"), exponent } ;
exponent            = unary, [ "**", exponent ] ;
unary               = ("not" | "-"), unary | postfix ;
postfix             = primary, { call-suffix | index-suffix | member-suffix
                               | safe-member-suffix | safe-index-suffix } ;
call-suffix         = "(", [ arguments ], ")" ;
arguments           = expression, { ",", expression } ;
index-suffix        = "[", expression, "]" ;
member-suffix       = ".", IDENT ;
safe-member-suffix  = "?.", IDENT ;
safe-index-suffix   = "?.", "[", expression, "]" ;

primary             = NUMBER
                    | STRING
                    | "true"
                    | "false"
                    | "nothing"
                    | IDENT
                    | "(", expression, ")"
                    | "[", [ arguments ], "]" ;
```

The parser has a few context-sensitive details that EBNF does not express:
- A statement must end at a newline, closing brace or end of file.
- Newlines are allowed after an infix operator and around call/list separators where the parser explicitly skips them.
- A newline may separate a `when` block from `otherwise`; the parser consumes that newline only when `otherwise` follows.
- A `match` statement checks cases in source order. A guard is introduced by `if`; classic syntax profiles that map `if` to `when` use the same guard position.
- Match patterns may bind names, inspect literals, lists, maps and named variants. The conservative checker enforces exhaustiveness for booleans, `Option` and `Result` only where it can establish coverage.
- `attempt` accepts typed `recover kind name` clauses and a final catch-all `recover name`; catch-all recovery must be last. `finally` is optional and follows all recovery clauses.
- `break` and `continue` are valid only inside `each` and `loop while` bodies.
- Inline `export` currently accepts only `make`, `vary` or `craft` declarations; an export by name accepts one identifier.
- `yield` without an expression is syntactically valid and represents `nothing`; it is only executable inside a craft function.

## 3. Operator precedence and associativity

Higher numbers bind more tightly. Calls, indexing and member access are postfix forms and bind more tightly than every infix operator.

| Precedence | Operators | Associativity |
|---:|---|---|
| 1 | `::` | left |
| 2 | `??` | right |
| 3 | `or` | left |
| 4 | `and` | left |
| 5 | `== != < <= > >= in` | left |
| 6 | `.. ..= ..<` | non-associative |
| 7 | `++` | left |
| 8 | `+ -` | left |
| 9 | `* / // %` | left |
| 10 | `**` | right |
| 11 | prefix `not -` | prefix; binds tighter than `**` |

The current parser therefore parses `-2 ** 2` as `(-2) ** 2`. `?.`, `?.[index]`, calls and ordinary indexing bind more tightly than infix operators. The legacy `..` range remains inclusive; `..=` is the explicit inclusive spelling and `..<` is half-open.

## 4. Lexical rules

### Whitespace and comments

- Space, tab and carriage return are skipped.
- LF emits a `NEWLINE` token and advances the line counter.
- CRLF is therefore one logical newline (CR is skipped, LF is emitted).
- A standalone CR is whitespace, not a statement separator.
- `#` begins a line comment; the LF terminating the comment is processed normally.

### Names and numbers

- An identifier starts with an ASCII letter or underscore and continues only with ASCII letters, digits or underscore. The exact form is `[A-Za-z_][A-Za-z0-9_]*`. A non-ASCII character outside a string, comment or explicitly selected alias adapter is rejected; it must not be absorbed into an identifier.
- Numeric literals use ASCII digits only. A number is a digit sequence, optionally followed by a dot and a non-empty ASCII digit sequence. Exponent notation, leading-dot decimals and trailing-dot decimals are not part of this grammar profile. Negative values are unary-minus expressions, not signed number tokens.
- The compatibility lexer enforces ASCII at both the first and continuation character of identifiers and numbers. Localized keyword adapters are explicit source-profile transformations; they do not broaden canonical identifier syntax.

### Strings

Strings use double quotes and cannot cross a physical LF. The supported escapes are:

| Escape | Value |
|---|---|
| `\\n` | line feed character in the value |
| `\\r` | carriage return |
| `\\t` | horizontal tab |
| `\\"` | double quote |
| `\\\\` | backslash |

Unknown escapes and unterminated strings are lexical errors.

### Punctuation and operators

Longest-match scanning runs before shorter punctuation tokens. Active compound forms include `?.`, `??`, `..=` and `..<`; `::` remains the only canonical pipeline operator. Two-character tokens also include `:=`, `==`, `!=`, `<=`, `>=`, `//`, `**` and `++`. Single-character tokens include `.`, `:` and `&` for member/type/reference punctuation, arithmetic/comparison punctuation, delimiters, comma and `=`. The `->` spelling is a function return-type separator after a `craft` signature and is not a pipeline alias.

The lexer recognizes `::#name` and registered `::domain` tags as distinct contextual tokens; until directive productions are registered, the parser rejects them with a contextual-tag diagnostic. The lexer preserves `...`, `=>`, `|>>`, `|=>`, `-+`, `--`, `&&&`, `|||`, `<<<`, `>>>`, `::@`, `::*`, `::?` and `::!` as complete reserved tokens. The existing `:::` catalogue operator is also reserved. Reserved tokens are not executable merely because the lexer recognizes them.

The lexer limits source input to 4,000,000 host-language characters and the token stream to 1,000,000 tokens.

## 5. Executable localized aliases

These exact spellings map to the canonical executable keywords:

| Alias | Canonical keyword |
|---|---|
| `пусть` | `make` |
| `переменная` | `vary` |
| `изменить` | `change` |
| `функция` | `craft` |
| `вернуть` | `yield` |
| `вывести` | `emit` |
| `если` | `when` |
| `иначе` | `otherwise` |
| `для` | `each` |
| `в` | `in` |
| `цикл` | `loop` |
| `пока` | `while` |
| `истина` | `true` |
| `ложь` | `false` |
| `ничего` | `nothing` |
| `и` | `and` |
| `или` | `or` |
| `не` | `not` |
| `импорт` | `import` |
| `экспорт` | `export` |
| `как` | `as` |

Other localized spellings in the lexer are reserved aliases only. They do not have executable productions in this grammar profile.

## 6. Source positions and implementation gaps

The current compatibility lexer records half-open source ranges in both host code-point coordinates (`start`/`end`) and UTF-8 byte coordinates (`byte_start`/`byte_end`), together with one-based line/column positions. `reaper.source.LineIndex` provides byte-offset-to-line/code-point lookup. The Reaper-authored bootstrap Span and SourceMap modules still use code-point offsets only. The language does not yet have one end-to-end, versioned SourceMap contract shared by the reference lexer, self-hosted compiler, every IR stage and the LSP UTF-16 projection; this remains a compiler conformance gate.

The parser stores typed local declarations as `declare` AST nodes with a third `declared_type` field. The executable fixed-width types are `i8`, `u8`, `i16`, `u16`, `i32`, `u32`, `i64` and `u64`. Their range is checked by the type checker and both reference execution engines; arithmetic on a fixed-width value rejects mixed fixed-width types and overflow. Generic/reference type expressions in function signatures are preserved for static checking; this does not activate user-defined structs/enums/traits, general borrow checking or native AOT parity.

The grammar profile also does not imply that all parsed constructs have identical maturity in every backend. Module loading, dynamic values, effects, resource limits, and host functions have separate semantic and capability contracts. Native support is declared per conformance fixture and remains deliberately narrower than the language grammar.

Any syntax change must update this document, the lexer/parser, localized alias mappings, Semantic Core contract, golden fixtures, formatter, LSP and all backends claiming support.


## 8. Specified backend structural markers — not part of profile v1

The following extension is documented separately in [Backend Structural Markers v1](BACKEND_STRUCTURAL_MARKERS_V1.md):

- `-` is reserved in a function-declaration suffix for explicit backend implementation binding; expression subtraction and unary negation are unchanged.
- `:` in expression-prefix position before `[` or `{` introduces a typed sequence aggregate or named cluster; existing type annotations and map separators are unchanged.
- `--` is a dedicated future prefix for an ordered, statically resolved class-composition stack; it is not two unary-minus tokens.

These rules have status `specified`, not `implemented`. They are not productions of `reaper.syntax/implemented-v1`; the current lexer/parser and reference runtime do not accept them as executable constructs. A future versioned profile must add the grammar, source-span diagnostics, canonical typed-IR nodes, verifier and backend conformance tests together.


## 9. Self-hosted execution-kernel extension v2

The following extension is implemented in the Reaper-authored `lexer_core.rpr`, `program_parser_core.rpr`, `compiler.rpr`, and the shared IR/VM/native-backend path on branch `feat/selfhost-execution-kernel-v1`. It is an experimental executable subset, **not** a change to the compatibility profile `reaper.syntax/implemented-v1` or a claim that every Reaper frontend accepts it.

```ebnf
function-declaration = "craft", IDENT, "(", [ parameters ], ")", block ;
each-statement       = "each", IDENT, "in", expression, block ;
defer-statement      = "defer", block ;
match-statement      = "match", expression, "{",
                         { "case", scalar-literal, block },
                         [ "otherwise", block ],
                       "}" ;
scalar-literal       = NUMBER | "true" | "false" ;
```

The executable subset is narrower than these productions: `each` accepts homogeneous fixed `Array<i64>` literals; `match` accepts only `i64`/boolean scalar literals and at most one final `otherwise`; `craft` accepts up to six `i64` parameters and an `i64` result, with direct statically resolved calls; and deferred blocks cannot transfer control using `yield`, `break` or `continue`. Deferred blocks execute in LIFO order during lexical exits and loop/function transfers.

These nodes are semantically checked and lowered to the same verified `reaper.ir.v1` module consumed by the Reaper-written VM and x86-64 System V native assembly emitter. Backend parity remains feature-scoped; this extension does not add function values, closures, generic signatures, ranges, general iterators, match guards, destructuring, text/aggregate lowering or additional native targets.

The conformance entry points are `selfhost/execution_kernel_v2_tests.rpr` and `selfhost/execution_kernel_native_smoke_v2.rpr`. See [Self-hosted Execution Kernel v2](SELFHOST_EXECUTION_KERNEL_V2.md) for IR, runtime and native target boundaries.
