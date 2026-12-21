# Hollow Flow: the practical Reaper style

Hollow Flow is a small set of idioms built on Reaper's existing language features.
It does not add a second syntax or create new meanings for zero, null, and errors.

## Use the language's real building blocks

| Intent | Reaper construct |
|---|---|
| Handle a runtime failure | `attempt { ... } recover error { ... } finally { ... }` |
| Represent a value that may be absent | `some(value)` and `none()` |
| Represent success or failure | `ok(value)` and `err(error)` |
| Transform a present value | `option_map(option, transform)` |
| Chain an Option-returning operation | `option_and_then(option, next)` |
| Compute a fallback only when absent | `option_or_else(option, fallback)` |
| Chain a Result-returning operation | `result_and_then(result, next)` |
| Recover an error into another Result | `result_recover(result, recover)` |
| Route a value through operations | `value :: transform() :: validate()` |
| Name a reusable scenario | `scenario name(args) { ... }` |

## Important distinctions

- `0`, `false`, `""`, and `[]` are ordinary values. None of them means “missing”.
- `nothing` is the null-like value; `none()` is an explicit empty Option.
- `some(nothing)` is still a present Option containing a null-like value.
- `Err` is data. `attempt/recover` handles runtime exceptions. Use each for its own job.
- A pipeline stage is a normal function call. No hidden scheduler, scene jump, or implicit retry is created.

## Example

```reaper
craft validate_positive(value) {
    when value > 0 {
        yield ok(value)
    } otherwise {
        yield err("value must be positive")
    }
}

craft recover_value(message) {
    yield ok(42)
}

make result := ok(-1)
    :: result_and_then(validate_positive)
    :: result_recover(recover_value)

emit result_value(result)
```

The `::` operator passes the value on its left as the first argument to the function
on its right. Each helper short-circuits: `None` skips Option callbacks and `Err`
skips the success callback. Recovery runs only for `Err`.

## Added standard helpers

`option_map`, `option_and_then`, `option_or_else`, `result_and_then`, and
`result_recover` are built-ins available to both the tree-walk interpreter and
the bytecode VM. Their return types are checked at runtime: callbacks used by
`option_and_then` must return an Option; callbacks used by Result chaining or
recovery must return a Result.

Run the executable sample with:

```sh
python -m reaper examples/hollow_flow.rpr
python -m unittest tests.test_hollow_flow -v
```
