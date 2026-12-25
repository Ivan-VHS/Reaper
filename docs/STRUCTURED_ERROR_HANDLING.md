# Structured error handling

Reaper provides one structured error-handling construct: `attempt / recover / finally`.
A recovery clause may catch every language runtime failure or select one failure kind.

```reaper
attempt {
    glitch("temporary upstream timeout")
} recover bug bug_failure {
    emit "This handler is not selected for a glitch."
} recover glitch failure {
    emit error_kind(failure)
    emit error_code(failure)
    emit error_retryable(failure)
    emit error_action(failure)
} recover failure {
    emit "fallback for any other runtime failure"
} finally {
    emit "cleanup"
}
```

The first matching handler runs. A typed handler uses:

```reaper
recover glitch failure {
    # handle only transient failures
}
```

A catch-all handler retains the concise form:

```reaper
recover failure {
    # handle any remaining Reaper runtime failure
}
```

The catch-all form must be the final recovery clause. `finally` is optional and follows all `recover` clauses.

## Failure vocabulary

Each English term is an executable failure constructor and a distinct recovery filter. Calling one raises a catchable typed Reaper runtime failure; it is not a passive string label.

| Kind | Meaning | Retryable | Recommended action |
|---|---|---:|---|
| `error(message)` | Generic runtime failure | No | Inspect |
| `bug(message)` | Defect in program logic or implementation | No | Inspect source |
| `glitch(message)` | Temporary/transient interruption | Yes | Bounded backoff retry |
| `mistake(message)` | Invalid input or incorrect value | No | Correct input |
| `fault(message)` | Environment, dependency, or resource failure | Yes, after recovery | Restore resource/environment |
| `flaw(message)` | Broken design assumption or invariant | No | Review design/invariant |
| `defect(message)` | Component contract or implementation defect | No | Repair component contract |
| `blunder(message)` | Incorrect call order or API usage | No | Correct call sequence |
| `screwup(message)` | Operational or procedural mishap | No | Correct procedure |
| `issue(message)` | Warning-severity condition requiring triage | No | Triage condition |

Every kind has its own stable diagnostic code in the `RPR-*` namespace. The `retryable` flag is metadata, not an instruction to retry automatically. Reaper never retries user code implicitly. In particular, a retry should be bounded and controlled by the caller's policy.

## Inspecting a recovered failure

The recovery binding remains string-compatible for existing code, while exposing typed metadata through built-ins:

- `error_kind(failure)`
- `error_code(failure)`
- `error_retryable(failure)`
- `error_severity(failure)`
- `error_action(failure)`

The original failure can be rethrown with `throw failure`; its type and metadata are preserved.

## Throw spellings

`throw` is the canonical keyword. `raise` and `fail` are exact English aliases for the same operation:

```reaper
attempt {
    raise "manual failure"
} recover failure {
    emit error_kind(failure)
}
```

## Runtime contract

- `attempt` executes its body in a nested lexical scope.
- Recovery clauses are evaluated in source order; only the first matching typed clause runs.
- `recover name` catches any remaining language runtime failure and must be last.
- The recovery binding contains the diagnostic text and typed metadata.
- `finally` runs after normal completion, recovered or uncaught language failure, and early `yield`.
- At least one `recover` or `finally` clause is required.
- `ExecutionLimitError` is deliberately not recoverable. A program cannot catch its way out of the configured execution budget. A `finally` block is still entered, but its own instructions consume the same budget.
- `throw value` creates a catchable language error; it does not expose Python or host exception objects.
- Errors raised by arbitrary host callbacks are not converted into language exceptions by this statement.

## Russian aliases

The МОСТ lexical profile accepts exact aliases:

| Reaper | Russian alias |
|---|---|
| `attempt` | `попытка` |
| `recover` | `обработать` |
| `finally` | `наконец` |
| `throw` | `бросить` |

## Engines and limits

The reference tree-walk interpreter and canonical IR/stack VM share the same typed failure and selective-recovery contract. The native C17 parser/runtime, Node.js integration, and optional peer-project C ABI adapters are not claimed to support this feature until their conformance tests pass.

Run the example and tests with:

```sh
python -m reaper examples/error_handling.rpr
python -m unittest discover -s tests -p 'test_language.py' -v
```
