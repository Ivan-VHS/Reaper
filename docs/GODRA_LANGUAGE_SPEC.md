# GodRa - keyboard-first mathematical source language

Version: 0.2.0  
Source extension: .gdr  
Status: experimental native front-end; syntax validation only

GodRa is a source language for mathematical models and explicit proof obligations. Its source syntax is ASCII-only so it can be entered on desktop and phone keyboards without a special mathematical keyboard. Mathematical notation may still be rendered in documentation and IDE views.

## Input rules

1. Keywords, identifiers and syntax tokens use ASCII only.
2. Identifiers match [A-Za-z_][A-Za-z0-9_]*.
3. Canonical keywords are lower-case English words: section, make, check, repeat.
4. Bindings use make; proof obligations use check; bounded blocks use repeat.
5. Operator lambdas use braces and the ASCII word maps_to.
6. Use ordinary operators: +, -, *, /, %, **, ==, !=, <= and >=.
7. Use named calls for operations that would otherwise need special glyphs: compose(a, b), tensor_product(a, b), direct_sum(a, b), compatible(a, b).
8. UTF-8 is allowed inside quoted strings and comments; non-ASCII source syntax is rejected.
9. There are no transliteration aliases, Unicode identifiers, visual sigils or alternate spellings.

## Canonical example

    section nijenhuis.geometry
    make M : SmoothManifold := manifold(4)
    make N : End(T(M)) := op{ X maps_to A * X }
    check torsion(N) == 0
    make P(lambda) := N - lambda * I
    make Ldot := comm(P(lambda), L)
    check compatible(P, pi)

This is syntax only. The names do not prove that the corresponding mathematical identities are valid.

## Grammar

    program        = { separator }, statement, { separator, statement }, { separator } ;
    separator      = newline | ";" ;
    statement      = section | binding | assertion | repeat ;
    section        = "section", qualified_name ;
    binding        = "make", identifier, [ parameters ], [ ":", type_expr ], ":=", expr ;
    parameters     = "(", [ identifier, { ",", identifier } ], ")" ;
    assertion      = "check", expr ;
    repeat         = "repeat", integer, block ;
    block          = "{", { separator }, [ statement, { separator, statement }, { separator } ], "}" ;
    qualified_name = identifier, { ".", identifier } ;
    identifier     = ( "A"..."Z" | "a"..."z" | "_" ), { "A"..."Z" | "a"..."z" | "0"..."9" | "_" } ;
    operator_lambda= "{", identifier, "maps_to", expr, "}" ;

Newlines terminate statements. Unknown forms are rejected, not guessed.

## Operator precedence

| Precedence | Operators | Associativity |
|---:|---|---|
| 1 | implies | right |
| 2 | compatible | left |
| 3 | == != = | left |
| 4 | < > <= >= | left |
| 5 | + - | left |
| 6 | * / % | left |
| 7 | ** | right |

Composition, tensor products and direct sums are named calls, not additional symbolic operators.

## UTF-8 boundary

UTF-8 remains valid inside single-line quoted strings and comments. Identifiers, keywords and operators are ASCII-only. Invalid UTF-8 is rejected. Comments start with # or // and run to the end of the line.

## Mathematical status and safety

A statement beginning with check records a proof obligation; it is not a proof certificate. Finite tests cannot certify universal identities. GodRa v0.2 is a bounded static front-end and performs no file, network, clock, process or device operations. No evaluator, VM, symbolic algebra engine or automatic theorem prover is claimed.

The .gdx exchange envelope may transport UTF-8 comments and string contents, but syntax tokens and identifiers remain ASCII. Symbolic v0.1 source forms must be migrated; the parser does not silently translate them.
