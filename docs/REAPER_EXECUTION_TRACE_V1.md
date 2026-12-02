# Reaper Execution Trace v1

**Status:** native C17 bounded trace component implemented; compiler, VM and native-backend emission hooks are not yet connected.

## Purpose

Execution Trace is a source-mapped evidence stream for the Reaper toolchain. It can represent lexer, parser, type-checker, lowering, verifier, VM, native-backend and diagnostic events in deterministic sequence order. It complements data lineage: lineage answers where a value came from; execution trace answers which toolchain stage reported an event and where.

## Contract

- Caller-owned storage with a hard limit of 2048 events.
- No heap allocation, wall-clock timestamps, filesystem access, runtime execution or global state.
- Sequence numbers are assigned by the trace and start at 1.
- Every event has a non-zero code, source line/column, known stage and severity.
- Source paths are bounded relative paths; empty, absolute, drive-qualified, backslash and parent-traversal paths are rejected.
- Symbol identifiers are bounded ASCII tokens. Human-readable messages are bounded printable ASCII.
- Full traces reject new events without overwriting existing records.

## API

\`reaper_execution_trace_init\`, \`reaper_execution_trace_append\` and \`reaper_execution_trace_read\` are declared in \`include/reaper/execution_trace.h\`. The module is independently linkable as \`reaper_execution_trace\` and is also part of the \`reaper_core\` public link surface.

## Current boundary

The data structure and native tests are complete. The frontend, VM, LSP and C17 backend do not yet emit into this trace automatically. It is not a substitute for Semantic Core conformance, a proof of backend parity, or a trusted execution attestation. Event source coordinates are supplied by the caller and must refer to the exact source revision being processed.

## Verification

\`native-execution-trace\` tests monotonic sequence assignment, indexed readback, full-capacity behavior, relative-path traversal rejection, symbol validation and source-coordinate requirements.
