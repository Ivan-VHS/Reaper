# NEXT-10: Diptera Syntax Runtime v1

## Outcome

Deliver seven deterministic Reaper builtins for structured engineering communication, a bounded C17 companion API, regression coverage and an explicit native-backend maturity boundary.

## Forecast and evidence

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Confirm Reaper ownership and runtime surface | Inspect local workstream map, language profile, Interpreter, VM, CMake and tests | No repository access would block implementation | High | Verified |
| 2 | Freeze seven builtin contracts and limits | Function signatures, data shapes, bounds and negative behavior documented | Avoid pretending planning is execution | High | Verified |
| 3 | Implement reference-runtime primitives | Source module added; focused unit tests and error cases must pass | Preserve collection/text quotas | High | In progress |
| 4 | Register builtins for both execution engines | Shared Interpreter builtin table changed; tree-walk/VM parity test must pass | Native AOT is outside the reference runtime | High | In progress |
| 5 | Implement bounded C17 companion helpers | Caller-owned buffers, checked capacities, typed status and no hidden allocation; native test must compile and pass | Keep the API separate from unimplemented native lowering | High | In progress |
| 6 | Integrate C17 build and regression target | CMake target and CTest entry added; configure/build/CTest still required | Compiler availability may limit local execution | High | In progress |
| 7 | Add runnable Reaper fixture and API documentation | Example, feature-matrix row and API document added; run fixture with CLI | Keep claims tied to implementation | High | In progress |
| 8 | Run Python + C17 suites and inspect complete diff | pytest focused tests, CMake build, CTest and format/static checks | CI is authoritative if local toolchain unavailable | Medium | Ready |
| 9 | Verify branch CI and review native maturity boundary | Required workflow results; source-to-C lowering remains explicitly unclaimed | Backend parity requires a separate task and conformance suite | Medium | Predicted |
| 10 | Identify the next source-lowering or concurrency contract | New design must specify typed IR, effects, host capabilities, cancellation and resource limits | Do not add threads or privileged actions to pure builtins | Medium | Predicted |

## Known / Inferred / Unknown

**Known:** Reaper owns grammar, compiler policy, reference runtime and language-level semantics. The Python Interpreter is the compatibility baseline; tree-walk and VM share the builtin environment. The native C17 track is a bounded partial implementation. The repository requires a meaningful C17 implementation anchor and a task manifest for executable-source changes.

**Inferred:** The seven supplied names are intended as Reaper source-level primitives for engineering communication and triage, not literal biological simulation or OS interrupt handlers.

**Unknown:** The current native compiler has no source lowering for these seven builtins. No threaded worker pool, preemptive interrupt mechanism or privileged host adapter is implied by this task.

## Delivery notes

The requested behavior is scoped to deterministic data transformations and planning. The follow-up native lowering work must add typed IR contracts and differential fixtures before the source builtins are advertised as native C17 features.
