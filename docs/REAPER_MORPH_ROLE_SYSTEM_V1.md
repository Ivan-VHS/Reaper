# Reaper MORPH — Grammatical Role System v1

**Contract:** `reaper.morph/v1`
**Status:** implemented in the Python reference parser, tree-walk runtime and static type checker.
**Design rule:** one concept may expose several explicitly declared grammatical roles.

## 1. Semantic model

A concept is not permanently bound to one part of speech. It may expose a
noun/value role, adjective/predicate role, verb/operation role, adverb/modifier
role, participle/result-state role, gerund/action-value role, pronoun/reference
role, or numeral/measure role. The concept is the shared identity; the role
defines the value or behavior exposed by that identity.

MORPH is not a semantic guesser. The author supplies every role implementation.
An undeclared role is an error.

## 2. Syntax

```reaper
morph Lucifer {
    noun := "Lucifer"

    adjective(subject: Text) -> Bool {
        yield subject == "luciferian"
    }

    verb(agent: Text, target: Text) -> Text {
        yield agent ++ " transforms " ++ target
    }
}
```

Value roles use `role := expression`. Callable roles use `role(parameters)`
followed by an optional `-> Type`, optional `effects(...)`, and a block.
Parameters may carry ordinary Reaper type annotations.

## 3. Role vocabulary

| Role | Programming interpretation |
|---|---|
| `noun` | Value, archetype, entity or concept payload |
| `adjective` | Predicate or property-producing function/value |
| `verb` | Operation or state transformation |
| `adverb` | Execution modifier or policy |
| `participle` | Resulting state or value |
| `gerund` | Action represented as a value |
| `pronoun` | Reference or target-selection value |
| `numeral` | Measure, count or magnitude |

## 4. Selection and pipeline compatibility

`Concept::role` selects a role only when the left operand evaluates to a
`MorphConcept`. `Lucifer::noun` reads the noun value;
`Lucifer::adjective("luciferian")` invokes the adjective role;
`Lucifer::verb("I", "everyone")` invokes the verb role.
A selected callable role can be stored and called later:

```reaper
make transform := Lucifer::verb
emit transform("I", "everyone")
```

For ordinary left operands, `::` remains Reaper pipeline syntax and continues
to pass the left value as argument zero. Existing pipeline evaluation order
is unchanged.

## 5. Static checking

The reference type checker registers role signatures before visiting module
statements, infers value-role types, checks callable-role parameter and return
annotations, validates role existence and call arity, and checks argument
assignability. Declared effect requirements are checked at role-call sites.

| Code | Meaning |
|---|---|
| `RPR-M001` | Unknown concept or undeclared role |
| `RPR-M002` | Duplicate role; rejected by the parser |
| `RPR-M003` | Wrong callable-role arity |
| `RPR-M004` | Role parameter metadata or argument type mismatch |
| `RPR-M005` | Attempt to call a non-callable value role |

## 6. Runtime and compatibility

The tree-walk interpreter binds a concept before constructing its role closures.
Callable roles therefore capture the declaration environment and can refer
back to their own concept. Value roles are evaluated when the declaration runs.

No implicit conversion is performed merely because an expression is expected
to be a function. No role is inferred from the spelling or cultural meaning
of a name. Contextual inference and automatic derivation are reserved for a
separately versioned proposal.

## 7. Backend conformance boundary

| Frontend/backend | MORPH v1 status |
|---|---|
| Python parser | Implemented |
| Tree-walk runtime | Implemented |
| Static type checker | Implemented |
| Bytecode VM | Not yet implemented |
| Native C17 parser | Not yet implemented |
| Typed IR lowering | Not yet implemented |
| Self-hosted compiler | Not yet implemented |

Backends must implement equivalent parsing, role resolution, diagnostics and
conformance fixtures before claiming support. Unsupported backends must fail
closed rather than silently reinterpret a `morph` program.

## 8. Conformance

See `examples/morph_roles.rpr` and `tests/test_morph.py`
