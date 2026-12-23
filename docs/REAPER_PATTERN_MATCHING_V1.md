# Reaper pattern matching v1

**Feature ID:** `reaper.pattern-matching/v1`  
**Source:** canonical `.rpr`  
**Status:** enabled in the Python reference parser, tree-walk runtime and conservative static checker.  
**Backend scope:** bytecode VM and native C17 lowering are not claimed by this release.

## Why this extension exists

Reaper already had a structural pattern parser helper, a tree-walk evaluator for match nodes, and a type-checker branch for pattern bindings and exhaustiveness. The missing link was the public grammar dispatch: canonical `match`, `case` and `if` tokens were not connected to the statement parser, and the parser's pattern-depth counter was not initialized. This release connects those existing pieces instead of creating a parallel syntax or second runtime.

## Surface syntax

```reaper
craft classify(value) {
    match value {
        case 0 { yield "zero" }
        case amount if amount > 0 { yield "positive" }
        case _ { yield "negative" }
    }
}

emit classify(42)
```

The grammar is:

```ebnf
match-statement = "match", expression, "{",
                  { NEWLINE },
                  case-arm, { { NEWLINE }, case-arm },
                  { NEWLINE }, "}" ;

case-arm        = "case", pattern, [ "if", expression ], block ;
pattern         = literal
                | IDENT
                | "_"
                | variant-pattern
                | list-pattern
                | map-pattern ;

variant-pattern = IDENT, "(", [ pattern, { ",", pattern } ], ")" ;
list-pattern    = "[", [ pattern, { ",", pattern } ], "]" ;
map-pattern     = "{", [ map-entry, { ",", map-entry } ], "}" ;
map-entry       = ( IDENT | STRING ), ":", pattern ;
```

A pattern identifier binds a value in the selected arm. The single identifier `_` discards the value. A constructor pattern such as `Some(item)`, `None`, `Ok(value)` or `Err(problem)` checks a tagged runtime variant and binds its payload. List patterns require an exact list length. Map patterns require each named key but allow additional keys in the input map. Duplicate binding names inside one pattern are a parse error.

## Evaluation and scope

1. The subject expression is evaluated exactly once.
2. Arms are considered in source order.
3. A structural mismatch skips that arm without creating visible bindings.
4. On a structural match, the arm receives a fresh lexical scope containing immutable pattern bindings.
5. The optional guard is evaluated after those bindings exist. A false guard continues to the next arm.
6. The first arm whose pattern and guard both accept executes its block. There is no fallthrough.
7. If no arm accepts the value, the reference runtime raises a deterministic `no match case accepted the subject value` runtime error.

Guards are statically required to be `Bool` when the checker knows their type; unknown `Any` values retain the reference runtime's existing truthiness semantics.

## Static checking

The existing checker validates pattern-bound names, the known pattern shape, and Boolean guard types. The current exhaustiveness slice recognizes:
- `true` and `false` for a statically known `Bool`;
- `Some` and `None` for `Option<T>`;
- `Ok` and `Err` for `Result<T, E>`;
- a final unguarded binding or `_` as an explicit catch-all.

A guarded arm does not contribute to exhaustiveness, because its predicate may reject a value. The checker does not yet prove exhaustiveness for arbitrary user-defined closed unions or nested pattern combinations. Use an unguarded catch-all when the subject's complete value domain is not statically known.

## Runtime and backend boundary

This feature is executable through `Interpreter.run(..., engine="treewalk")` and can be checked through `reaper typecheck`. The parser and runtime support literal, binding, wildcard, list, map and built-in Result/Option variant patterns. The current release does not add a new bytecode opcode or native C17 lowering. Do not claim VM, native AOT, self-hosted parser or cross-backend parity until their implementations and differential fixtures exist.

The existing semantic-core v1 remains frozen. Pattern matching is an additive, separately versioned language extension, with its own feature contract and conformance tests.

## Verification commands

```sh
python -m unittest discover -s tests -p test_pattern_matching.py
python -m reaper typecheck examples/pattern_matching_workbench.rpr
python -m reaper run examples/pattern_matching_workbench.rpr
```

The test suite is the acceptance contract. A source file or token catalogue entry by itself is not implementation evidence.
