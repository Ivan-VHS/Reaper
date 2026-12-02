# Reaper language — expressive reference runtime

Reaper 0.2 is an expression-oriented language with a Python reference runtime and a verified stack-VM execution path. The C17 implementation remains a partial native track, not a complete compiler.

| Syntax | Meaning |
|---|---|
| `craft name(args) { ... }` | function |
| `make name := value` | immutable binding |
| `vary name := value` | mutable binding |
| `change name = value` | reassignment |
| `yield value` | function result |
| `emit value` | explicit console output |
| `attempt { ... } recover error { ... } finally { ... }` | recover language runtime errors and always run cleanup |
| `throw value` | raise a catchable language runtime error with the displayed value |
| `recover` or `finally` | either clause may be used alone; at least one is required |
| `value :: op(args)` | pass value as first argument |

Legacy forms remain accepted: `make`, `vary`, `change`, `craft`, `yield`, `when`, `otherwise`, `each`, and `loop while`.

```reaper
fn double(x) { return x * 2 }
let config = {"name": "Reaper"}
mut total = 0
for item in [1, 2, 3] {
    if item == 2 { continue }
    total = total + double(item)
}
emit config.name
emit total
```

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md).\n\n## Mixed syntax and locale profiles

A single .rpr file can switch between compatible `classic` and `flow` input
profiles and select English, Russian, Ukrainian or MOST diagnostics with
`@use`, `@mode` and `@locale`. Flow mode adds line-leading `->` and `|>`
continuations while preserving the canonical `::` composition model. See
[Mixed syntax and locale profiles](docs/POLYGLOT_SOURCE_PROFILES.md) for the
directive grammar, examples, source spans and compatibility rules.

## Static type analysis\n\nThe optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, and known call arity. Unknown values at module and host boundaries remain `Any`. This is a first semantic-analysis slice, not yet a complete sound type system with source annotations, user generics, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

The reference runtime provides bounded structural-map helpers: `duck_has`, `duck_supports`, `duck_require`, `duck_probe`, `duck_adapt`, `duck_inspect` and `duck_capabilities`. `runtime_stats()` exposes execution and resource counters. These are map contracts and safe metadata operations, not user-defined traits or arbitrary method dispatch. See [Duck language profile](docs/DUCK_LANGUAGE_PROFILE.md).

## Industrial Result and request context

Use `ok(value)` and `err(code, message)` to return explicit outcomes. Compose success paths with `result_map` or `result_and_then`, recover failures with `result_recover`, and preserve correlation metadata using `request_context`. The checker infers `Result[T]` for supported calls and diagnoses invalid unwrap/context contracts. This is synchronous value composition, not an async/network stack. See [Industrial backend profile](docs/INDUSTRIAL_BACKEND_PROFILE.md).

## Static type analysis\n\nThe optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, and known call arity. Unknown values at module and host boundaries remain `Any`. This is a first semantic-analysis slice, not yet a complete sound type system with source annotations, user generics, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

`recover` receives the runtime diagnostic as text. `finally` runs on success, recovery, uncaught language errors and early function return. The execution-budget error is deliberately not recoverable; `finally` code remains subject to the same step budget. This is implemented in the Python reference runtime and VM; native C17 parity is not claimed.

Lists, `each`, collection pipelines, closures, modules, decimals, `nothing`, dynamic dispatch, async/effects, and arbitrary FFI are deliberately outside this first native slice. The Python runtime remains authoritative for those constructs. The C17 MMIO adapter validates descriptors and capability grants through a host-supplied bus; it does not map physical memory. QCS remains a separate validation frontend. See [Native AOT Compiler](docs/NATIVE_COMPILER.md) and [Hardware Language](docs/HARDWARE_LANGUAGE.md).


## Map access and conversion helpers

| Builtin | Contract |
|---|---|
| `has_key(map, key)` | true when a map contains the text key; rejects non-maps and non-text keys |
| `get(map, key[, default])` | reads a text-keyed map entry or returns the explicit default (otherwise `nothing`) |
| `to_int(value)` | converts an integer, an integral finite number, or decimal integer text; rejects booleans and fractional values |
| `to_int(value, fallback)` | returns the converted integer, or converts the explicit fallback when conversion fails |
| `to_str(value)` | formats a Reaper value as text |
| `len(value)` | bounded length of text, lists, maps and ranges; `size(value)` remains available |

The reference runtime accepts JSON maps and plain host objects with an instance `__dict__`. Attribute inspection reads stored instance data only; it does not invoke computed properties or slot descriptors. The current source grammar does not yet include map literals, property access (`.field`) or arrow-function expressions. Use bracket indexing for known keys and `has_key`/`get` for optional fields.

## Duck pipeline example

`examples/duck_pipeline.rpr` demonstrates pure name normalization, map-based duck inspection, range validation, tagged success/error values, and `map`/`filter` composition. It reads its records from `examples/data/duck_pipeline_input.json`.

Run and validate it with:

```sh
python -m reaper --check examples/duck_pipeline.rpr
python -m reaper examples/duck_pipeline.rpr
python -m unittest tests.test_duck_pipeline -v
```

The example uses `[true, value]` and `[false, [code, message, details]]` as an explicit Result convention. It is a Python reference-runtime example; collection pipelines and dynamic map input are not part of the current native C17 AOT subset.
