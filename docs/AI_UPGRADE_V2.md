# Reaper AI Runtime Upgrade v2

**Role:** canonical language-facing AI contract, orchestration and adapter semantics. This document is an implementation target, not a claim that a general model runtime is already bundled.

## Current baseline

The repository contains versioned neural contract material, `integrations/vhs-agent/agent/agent_runtime.rpr`, a native assistant guard, and Kontexa deterministic cognition. The contract documentation explicitly distinguishes these foundations from a trained model runtime. Kontexa signals and prompt planning must not be described as model inference.

## Target architecture

Reaper should expose a small typed surface over a vendor-neutral execution boundary:

1. Typed model, prompt, message, tool, memory, embedding, generation and result values.
2. Explicit `model_id + version + artifact_digest + runtime` resolution.
3. Task contracts with schema, token/input/output limits, deadlines, cancellation and resource budgets.
4. Provider-neutral request/response adapters, with local CPU/GPU as first-class backends.
5. Tool-call plans represented as data; a host policy decides whether an action is permitted.
6. Structured diagnostics for timeout, provider failure, invalid output, refusal, budget exhaustion and cancellation.
7. Reproducible traces with redacted payload digests and model provenance.

## Language and runtime principles

- Keep AI values typed; do not use positional untyped lists for new public APIs.
- Keep inference outside the compiler, parser and kernel/runtime critical paths.
- Keep provider SDKs outside the language core. Reaper owns stable semantics; adapters own transport.
- Make streaming explicit and cancellation-safe. Partial output is never silently promoted to a complete result.
- Validate structured outputs against declared schemas before returning them to callers.
- Treat prompt text, retrieved documents, tool output and model output as untrusted data.
- Separate semantic memory from raw transcript storage. Memory writes need explicit scope and provenance.
- Make remote execution opt-in and disallow authenticated redirects.
- Keep all side effects behind capability-checked host calls.

## Agent lifecycle strengthening

The current event lifecycle already describes validation, context inspection, planning, branch implementation, CI, repair, PR updates and evidence reporting. Upgrade it with explicit gates:

- event authenticity and replay protection;
- repository identity and trusted actor check;
- tool capability allowlist per task;
- immutable task budget and wall-clock deadline;
- prompt-injection boundary for repository content and issue comments;
- read-only planning before writes;
- patch allowlist, diff-size budget and protected-path policy;
- independent test/CI evidence before a PR is marked ready;
- human approval before auto-merge or any production deployment;
- append-only decision receipt and rollback reference.

## Conformance requirements

Create cross-backend vectors for valid/invalid requests, unsupported schemas, malformed tool arguments, untrusted context, oversized payloads, timeouts, cancellation, partial streams, schema-invalid responses, redirect attempts and stale model digests. The same vector must have the same policy result across local and remote adapters.

## Delivery order

**R1 — Typed foundation:** public request/result schemas, structured diagnostics and schema conformance tests.

**R2 — Safe runtime adapters:** local process worker, OpenAI-compatible transport, redirect denial, secret handling, streaming and cancellation.

**R3 — Memory and retrieval:** chunking, source spans, hybrid search, embedding provider contract, provenance-preserving citations and explicit retention.

**R4 — Tool execution:** deterministic host dispatcher, JSON-schema argument validation, capability scoping, idempotency and human approval gates.

**R5 — Quality:** golden prompt suites, injection tests, provider contract tests, latency/resource budgets and regression reports.

## Acceptance bar

A feature is “implemented” only when executable code and tests exist. It is “verified” only when tests have run against the named runtime/backend. A prompt file, catalog entry, contract or workflow alone is not a production AI feature.