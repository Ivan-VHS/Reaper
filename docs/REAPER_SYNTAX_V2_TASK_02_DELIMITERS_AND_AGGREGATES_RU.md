# Reaper Syntax v2 — Task 02: delimiter forms and aggregates

**Status:** design proposal for reaper.syntax/expressive-v2; these forms are not all accepted by the current reference parser.
**Baseline:** preserve existing call parentheses, grouping, list/index brackets, map/block braces, and existing source semantics.

## Goal

Make delimiters carry one clear structural meaning in each grammar position. The same glyph may serve multiple roles only when the parser can distinguish them from surrounding syntax without guessing or backtracking into a different meaning.

## Delimiter contract

| Delimiter | Canonical role | Additional v2 role |
|---|---|---|
| ( ) | grouping and calls | tuple, unit, named arguments, lambda parameter list |
| [ ] | list and indexing | slicing, spread elements, typed list context |
| { } | statement block and map literal | record construction and block expression |
| < > | generic parameter/type delimiters | remain type-context-only; never general expression delimiters |
| : | declaration/type/map separator where grammar allows it | named call arguments and field labels in their own contexts |
| , | separator | optional trailing comma in multiline aggregates |
| ; | explicit statement separator | never a value separator inside an aggregate |

## Round parentheses

### Grouping

~~~reaper
make result := (first + second) * third
~~~

A single expression inside parentheses remains grouping and returns the expression's value and type.

### Unit and tuples

~~~reaper
make empty := ()
make point := (12, 24)
make rgb := (28, 90, 180,)
make nested := ((1, 2), (3, 4))
~~~

- () is the single Unit value.
- (value,) is a one-element tuple.
- (first, second, ...) is a tuple; a trailing comma is allowed.
- (value) is grouping, not a tuple.
- Tuple position and arity are part of the type.
- Tuple evaluation is left-to-right; each element is evaluated once.

### Calls with named arguments

~~~reaper
make window := create_window(
    title: "Mora",
    width: 1280,
    height: 800,
    resizable: true,
)
~~~

Named arguments are allowed only in calls. They do not create local declarations, assignments or implicit record fields. Positional arguments precede named arguments; duplicate names are rejected.

### Lambdas

~~~reaper
make double := craft (value) => value * 2
make add := craft (left, right) => left + right
make total := [1, 2, 3] :: map(craft (item) => item * 10) :: sum()
~~~

The first slice accepts expression-bodied lambdas. The inferred parameter and result types must be checked at the call site. Captures are lexical and read-only by default; mutation requires the existing explicit mutable binding rules. No textual macro expansion is implied.

## Square brackets

### Lists and spreads

~~~reaper
make base := [2, 4, 6]
make extended := [0, ...base, 8, 10]
make copied := [...extended]
~~~

Lists remain ordered mutable-or-immutable values according to their declared binding/type contract. Spread creates a new collection; it does not alias the source storage unless an explicit view/slice type is requested.

### Indexing and slices

~~~reaper
make first := values[0]
make middle := values[2..<6]
make through_last := values[2..=5]
make prefix := values[..<3]
make suffix := values[3..]
make every_second := values[0..=8:2]
~~~

- Indexing uses a single expression and performs bounds checks.
- A slice has optional start/end and an optional positive step.
- ..< excludes the upper endpoint; ..= includes it.
- An omitted start/end means the beginning/end of the collection.
- Negative indices are not assumed; support must be an explicit type/library contract.
- Slices are views only if their type says they are views; otherwise the result is a copy.
- Step zero is invalid. A negative step is a later extension and is not silently accepted.

### Typed collection constructor

~~~reaper
make samples := list[Float]([0.25, 0.5, 0.75])
make identifiers := list[Text](["alpha", "beta"])
~~~

The constructor is a normal typed standard-library call using existing generic type syntax, not a new bracket token. It performs element validation and respects the collection limit.

## Curly braces

### Statement blocks

~~~reaper
when ready {
    initialize()
    emit "ready"
}
~~~

The established block syntax remains unchanged. A block creates a lexical scope. Its value is Unit unless introduced through an explicit block-expression form.

### Map literals

~~~reaper
make settings := {
    "theme": "noir",
    "scale": 1.25,
    "enabled": true,
}
~~~

- Map keys and values are evaluated left-to-right.
- Duplicate literal keys are a compile-time diagnostic when statically equal; dynamic duplicates follow the documented last-write or rejection policy of the map type.
- The initial map profile supports text keys only.
- A map is not a block: it occurs only in an expression position.

### Named record construction

~~~reaper
make size := Size {
    width: 1280,
    height: 800,
}
~~~

- The type name selects a declared record/struct type.
- Each field is named, type-checked and supplied at most once.
- Missing required fields are errors unless the type defines a default.
- Unknown fields are errors.
- Record construction does not call an arbitrary function named after the type.
- Field evaluation is left-to-right, and each initializer is evaluated once.

### Record update

~~~reaper
make compact := Size {
    ...size,
    width: 640,
}
~~~

Record spread copies fields from a compatible value. Explicit fields override spread fields only when the type contract permits updates; duplicate explicit fields are rejected. This syntax never mutates size.

## Block expressions

~~~reaper
make answer := do {
    make subtotal := calculate()
    when subtotal > 100 {
        yield subtotal - 100
    }
    yield subtotal
}
~~~

A do block is an expression. It creates a lexical scope and must terminate on every reachable path with yield or a statically known non-returning operation. Falling through without a value is a compile-time error. A do block cannot hide asynchronous work, I/O or allocation; effects come from the statements it contains.

## Attributes and annotations

Candidate syntax:

~~~reaper
@[inline, cold, no_panic]
craft normalize(value) {
    yield value
}
~~~

- Attributes are metadata, not expressions.
- Every attribute has a registered schema, target kind, allowed arguments and validation rule.
- Unknown attributes are diagnostics; they are not ignored.
- An attribute cannot grant capabilities or weaken safety checks.
- Attributes that affect optimization must be treated as verified promises, with diagnostics when the promise cannot be established.
- The initial implementation should support documentation and tooling attributes before target-codegen attributes.

## Explicit precedence of delimiter interpretations

1. After a name and before a block body, braces form the block required by the statement/function production.
2. In expression position, braces form a map literal unless preceded by a declared type name, in which case they form a record constructor.
3. Parentheses after a callable expression form a call suffix.
4. Parentheses at the beginning of an expression form grouping, Unit or tuple according to the comma rule.
5. Square brackets after an expression form index/slice; at expression start they form a list.
6. Generic angle brackets are parsed only in declaration/type contexts with a known grammar production.

If a source can be parsed in two ways, the grammar must reject it or require a clarifying type/keyword. The parser must not use semantic guesswork to reinterpret an already consumed block as a map or vice versa.

## Acceptance gates

- Positive and negative tests for every delimiter position, including empty and trailing-comma cases.
- Round-trip formatter tests preserve tuple arity, map entries, record fields and block boundaries.
- Source spans include both opening and closing delimiters.
- Tests cover deep nesting and parser recursion limits.
- The AST has distinct node kinds for grouping, Unit, tuple, list, map, record construction, slice, do block, lambda and attribute.
- The canonical IR does not erase tuple arity, field identity, slice bounds or evaluation order.
- Resource checks apply before spread expansion or aggregate allocation.
- The old v1 parser remains unchanged for v1 projects.
