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

Russian exact aliases: `попытка` → `attempt`, `обработать` → `recover`, `наконец` → `finally`, `бросить` → `throw`.

`recover` receives the runtime diagnostic as text. `finally` runs on success, recovery, uncaught language errors and early function return. The execution-budget error is deliberately not recoverable; `finally` code remains subject to the same step budget. This is implemented in the Python reference runtime and VM; native C17 parity is not claimed.

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md) and [structured error handling](docs/STRUCTURED_ERROR_HANDLING.md).

See [Language Reference 0.2](docs/LANGUAGE_REFERENCE_0.2.md) and [runtime limits](docs/RUNTIME_PLATFORM.md).
