# Diptera Syntax Runtime v1

**Owner:** Reaper language runtime  
**Primary workstream:** Language Engineering  
**Status:** implemented in the Python reference runtime; bounded C17 companion API is available. Native C17 source lowering and threaded execution are not included.

## Purpose

Diptera Runtime turns the seven communication patterns into deterministic, bounded primitives for incident triage, engineering updates and structured technical discussion. The biological names are mnemonic API names, not claims that the runtime models insect physiology.

All seven operations are side-effect-free. They do not access the clock, network, filesystem, operating system, or thread scheduler. Every collection and text operation observes the active Interpreter limits.

## Reaper API

| Function | Signature | Contract |
|---|---|---|
| ommatidator | ommatidator(value, facet_count) | Split a list, tuple or string-keyed map into balanced, contiguous facets. Facet order follows input order; empty facets are allowed when facet_count exceeds item count. |
| saccadator | saccadator(current, candidate, reason) | Record an explicit hypothesis transition. The result contains changed, from, to and a sanitized reason. |
| tarsator | tarsator(text) | Convert CRLF/CR to LF, remove ASCII C0 and DEL controls except TAB/LF, and trim trailing spaces/tabs per line. Unicode bytes/code points are preserved. |
| halterator | halterator(goal, observed, tolerance) | Compare finite numeric values and return absolute drift plus a stable flag. Tolerance must be finite and non-negative. |
| proboscidator | proboscidator(value, path, default) | Resolve a dotted path through mappings and numeric list/tuple indexes. Missing or incompatible path segments return default; object attributes are never read. |
| refluxator | refluxator(attempt, base_delay_ms, max_delay_ms) | Return zero-based exponential retry delay, bounded by max_delay_ms and the uint32 range. |
| dipteral_pool | dipteral_pool(values, worker_count) | Produce a deterministic contiguous work-distribution plan with balanced counts. It never starts workers or claims parallel execution. |

### Examples

    make metrics := [0.73, 0.84, 0.45]
    make facets := ommatidator(metrics, 2)
    emit facets[0]["count"]

    make next := saccadator("connection_pool", "dns_timeout", "pool metrics did not reproduce")
    emit next["changed"]

    emit tarsator("incident summary   \r\np99 increased")
    emit halterator(100, 102, 2)["stable"]
    emit proboscidator([10, 20, 30], "1", -1)
    emit refluxator(3, 100, 2000)
    emit dipteral_pool(["parse_trace", "check_dns", "inspect_gc"], 2)

A runnable fixture is available at examples/diptera_runtime.rpr.

## Bounds and failure behavior

- facet_count and worker_count must be positive whole numbers and cannot exceed the active collection limit.
- Input sequences/maps cannot exceed the active collection limit.
- Map keys passed to ommatidator must be non-empty text.
- saccadator requires non-empty hypotheses and a non-empty reason.
- halterator rejects booleans, non-numeric values, NaN, infinity and negative tolerance.
- refluxator rejects booleans, negative attempts, zero base delay, cap values below the base, and values outside uint32.
- proboscidator accepts data access only; it does not evaluate expressions, call functions, or traverse object attributes.
- Invalid arguments become ordinary Reaper runtime diagnostics through the existing builtin call boundary.

## Native C17 companion API

include/reaper/diptera_runtime.h and src/diptera_runtime.c provide allocation-free helpers for facet ranges, worker plans, retry delay, numeric drift, hypothesis-change detection and bounded text sanitation. The APIs use caller-owned storage, explicit capacities and typed status results. They do not create threads, perform I/O, or access privileged resources.

The Python reference runtime and C17 helper library intentionally remain separate implementations with matching contracts. The current native Reaper C17 compiler does not lower these new source builtins to the C helper API; no native AOT parity claim is made.

## Non-goals

- No implicit interrupts, signals or task preemption.
- No thread creation, shared mutable worker state or lock-free queue.
- No automatic retry of a callback and no hidden sleep/backoff.
- No inferred goal changes or autonomous scope mutation.
- No filesystem, network, telemetry upload or host I/O.
