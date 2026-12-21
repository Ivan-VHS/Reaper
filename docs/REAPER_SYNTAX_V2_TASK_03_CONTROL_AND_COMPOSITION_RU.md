# Reaper Syntax v2 — Task 03: control flow and composition forms

**Status:** design proposal for reaper.syntax/expressive-v2. Some names may already be lexically reserved or implemented in narrower forms; a reserved word alone is not proof of executable support.
**Rule:** every construct must lower to ordinary typed control flow with explicit scopes, effects and failure behavior.

## Goal

Provide concise forms for branching, resource lifetime, error recovery and small embedded workflows. These are deliberately structural constructs rather than a large collection of new magic words.

## Match expressions

~~~reaper
make label := match (status) {
    case Ready => "ready"
    case Busy if retry_count < 3 => "retry"
    case Failed(message) => "failed: " ++ message
    case _ => "unknown"
}
~~~

Rules:

- The subject is evaluated exactly once.
- Patterns are tested in source order.
- A guard is evaluated only after its pattern matches.
- A guard must be pure in the initial profile; it cannot mutate state or perform I/O.
- The expression is exhaustive. The compiler reports missing variants or a missing wildcard.
- Unreachable or duplicate cases are diagnostics.
- A match used as an expression must return a common result type on every reachable arm.
- Pattern bindings are local to the arm body.

### Pattern forms

~~~reaper
case 0 => "zero"
case true => "yes"
case nothing => "empty"
case (x, y) => x + y
case [head, ...tail] => head
case {name: user_name, active: true} => user_name
case Some(value) => value
case Ready or Waiting => "available"
case 1..=10 => "small"
case _ => "other"
~~~

The first grammar slice supports literal patterns, wildcard, binding, tuple/list/map destructuring, declared variant patterns, range patterns and alternative patterns. Alternative branches must bind exactly the same names with compatible types. Open-ended patterns are not silently exhaustive.

## Guard statement

~~~reaper
craft load_config(path) {
    make exists := file_exists(path)
    guard exists else {
        yield err("configuration file does not exist")
    }

    yield read_config(path)
}
~~~

- The condition is evaluated once.
- If true, execution continues in the current scope.
- If false, the else block runs and must not fall through.
- The else block must exit the current function through yield/raise or another statically known terminating operation.
- A guard is not a hidden exception handler and does not suppress errors.
- Guard blocks do not create a scope that accidentally hides bindings from the success path.

## Scoped resource form: with

~~~reaper
with (open_file(path, ReadOnly) as file) {
    make header := file :: read_line()
    emit header
}
~~~

- The resource expression is evaluated once.
- Acquisition must return a typed resource/result contract; no ambient file or device access is introduced.
- The alias exists only inside the body.
- Cleanup is guaranteed on normal exit, yield, break/continue where permitted, and handled failure.
- Cleanup runs exactly once in reverse acquisition order.
- Cleanup failure is reported without silently replacing the original failure.
- A resource whose cleanup can fail must declare that behavior in its type/effect contract.
- Nested with forms are equivalent to nested scopes and have deterministic cleanup order.

## Defer form

~~~reaper
craft write_report(path) {
    make file := create_file(path)
    defer {
        close(file)
    }

    write(file, "complete")
    yield "done"
}
~~~

- defer registers a cleanup body for the nearest lexical function/block scope.
- Deferred bodies execute in last-in-first-out order when that scope exits.
- They execute on normal exit, early yield and propagated failure.
- A deferred body may not yield from the enclosing function or register another unbounded cleanup chain.
- The captured bindings and allowed effects are checked at the defer declaration site.
- If several deferred bodies fail, the runtime preserves the primary failure and attaches cleanup failures as ordered causes.

## Attempt / recover / finally

~~~reaper
attempt {
    make value := parse_number(source)
    emit value
}
recover (problem) {
    emit "parse failed: " ++ text(problem)
}
finally {
    emit "parse attempt finished"
}
~~~

- The attempt body is evaluated once.
- recover handles only failures explicitly declared as recoverable by the called operation or raised through the Reaper error mechanism.
- It does not catch process termination, memory corruption or host-fatal signals.
- The recover binding has a typed Error value and is scoped to the recovery body.
- finally executes exactly once whether the attempt succeeds or fails.
- If finally itself fails, the original failure remains primary and the finally failure is attached as a cause.
- A construct must contain recover, finally or both; an empty attempt-only construct is invalid.

## Pipeline blocks and named stages

~~~reaper
make report := source
    :: validate()
    :: do {
        make normalized := normalize(source)
        yield normalized
    }
    :: summarize()
~~~

The existing :: operator remains a first-argument flow operator. A do block may appear as one pipeline stage because it is an ordinary expression. Pipeline stages run left-to-right exactly once. They cannot hide effects or resource acquisition.

Named pipeline stage:

~~~reaper
craft clean_text(value) {
    yield value :: trim() :: normalize_spaces()
}

make result := raw_text :: clean_text() :: uppercase()
~~~

A stage that needs more context must receive explicit arguments. The pipeline never injects hidden state.

## Transaction form

~~~reaper
transaction (settings_store) {
    change settings_store.theme := "noir"
    change settings_store.scale := 1.0
}
~~~

This form is admitted only for types that explicitly implement the versioned Transaction contract. The contract must state snapshot isolation level, conflict behavior, commit point, rollback guarantee and resource bound. A generic block named transaction must not pretend to make arbitrary memory, files or remote systems atomic.

A transaction either commits all admitted changes or rolls them back according to its declared store contract. External side effects are prohibited inside the first transaction profile unless the contract explicitly supplies a reversible operation.

## Explicit scope form

~~~reaper
scope (temporary_arena) {
    make buffer := allocate(temporary_arena, 4096)
    process(buffer)
}
~~~

scope is a lexical lifetime boundary only when the bound value implements the scoped-resource contract. The compiler verifies that a borrowed value does not escape the scope. It is not a general-purpose hidden allocator.

## Branch / loop additions

Keep existing when / otherwise, each and loop while as the canonical simple control forms. Candidate additions are deliberately small:

~~~reaper
each item in values {
    when item < 0 {
        continue
    }
    consume(item)
}
~~~

- break exits the nearest loop.
- continue advances the nearest loop.
- Both are rejected outside loops.
- A labeled break/continue is postponed until nested-loop use cases justify the added syntax.
- Each range/collection iteration is bounded by runtime limits unless the source is an explicitly authorized stream.

## Expression-bodied lambda

~~~reaper
make is_even := craft (value) => value % 2 == 0
make evens := values :: keep(is_even)
~~~

A lambda is a value with a typed signature and lexical capture set. Captures are immutable by default. A mutable capture requires an explicit borrow/ownership contract; no implicit shared mutable closure state is allowed.

## Semantic lowering

| Source construct | Required canonical lowering |
|---|---|
| match | decision tree with ordered tests and explicit exhaustiveness evidence |
| guard | conditional branch with a non-fallthrough failure block |
| with | acquisition result + scoped cleanup edges |
| defer | cleanup stack entries attached to lexical exits |
| attempt/recover/finally | explicit success/error edges and one finally cleanup path |
| transaction | typed begin/change/commit/rollback operations for the declared store |
| scope | lifetime region with checked escape constraints |
| lambda | closure environment + typed function signature |

## Required diagnostics

- RPR-SYN-V2-101: non-exhaustive match.
- RPR-SYN-V2-102: unreachable or duplicate match case.
- RPR-SYN-V2-103: alternative patterns bind different names or incompatible types.
- RPR-SYN-V2-104: guard failure block can fall through.
- RPR-SYN-V2-105: resource cleanup is not guaranteed on a control-flow exit.
- RPR-SYN-V2-106: deferred cleanup violates scope/effect rules.
- RPR-SYN-V2-107: transaction target lacks the Transaction contract.
- RPR-SYN-V2-108: borrowed value escapes its scope.

## Acceptance gates

- Golden positive/negative parser fixtures for every form.
- Match tests cover all pattern classes, exhaustiveness, alternatives and guard ordering.
- Runtime tests prove receiver/resource/body evaluation counts and cleanup ordering.
- Failure-injection tests prove recover/finally/defer behavior without losing the original error.
- Transaction tests use a deterministic in-memory reference store and verify commit/rollback.
- Typed AST and canonical IR encode scopes, cleanup edges and source spans.
- VM and native execution agree before any construct is marked cross-backend implemented.
