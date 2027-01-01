# Reaper Portfolio Execution v1

**Status:** initial shared execution slice; migration remains `IN_PROGRESS`.

## Ownership

Reaper owns task identity, routing, budgets, handler invocation, result envelopes and sequential cross-repository state transfer. Each product repository owns its domain-specific Reaper handler. C/C++/Rust/C#/Zig/ASM components remain bounded implementation providers behind their existing or future versioned ABIs; they are not silently reclassified as Reaper logic.

## Task contract

`reaper.portfolio-task.v1` is a seven-item Reaper list:

```text
[schema, repository, task_id, budget_ms, memory_bytes, arguments, state]
```

The central registry admits exactly the 13 portfolio repositories. Task IDs are 1–128 characters, time budgets are 1–120000 ms, tracked-memory budgets are 1–16777216 bytes, and argument lists are limited to 256 values. Invalid schemas, repositories and budgets fail closed with stable `RPR-E72xx` codes.

## Reaper API

- `portfolio_task_validate_v1(task)` validates a task envelope.
- `portfolio_task_execute_v1(task, handler)` invokes a Reaper `craft` handler through `system_worker_budget`.
- `portfolio_pipeline_execute_v1([[task, handler], ...], initial_state)` runs stages in order, appends the previous stage value to the next handler's arguments, and stops on the first rejected or halted stage.

Each repository exposes `src/reaper/portfolio_execution_v1.rpr` with `repository_execution_profile_v1()` and `execute_repository_task_v1(task, handler)`. The corresponding smoke test is `tests/portfolio_execution_v1.rpr`.

## Runtime and security boundary

The current worker uses Reaper's cooperative **reference runtime**. The returned `isolation` value is `cooperative_reference_runtime`: this is not an OS process sandbox, hard CPU scheduler, hard RSS limit or pre-emption of blocking host calls. The module does not grant filesystem, network, process, device, kernel, audio or GPU capabilities. Those effects still require a separately granted, operation-specific host adapter.

Native execution remains qualified only for the currently supported compiler/runtime subset. The current `reaper-exec` path still performs a native program check rather than general-purpose execution. This PR therefore adds a real Reaper-handler execution path and portfolio entrypoints; it does **not** claim that every legacy implementation, native backend or application UI has already been migrated.

## Rollout gate

The entrypoint is the common invocation contract, not the end of migration. Each repository still needs its production call sites connected to the handler boundary, behavior-by-behavior golden parity, host adapter qualification, Python-free build/test/release evidence, and retirement of legacy code only after those checks pass.
