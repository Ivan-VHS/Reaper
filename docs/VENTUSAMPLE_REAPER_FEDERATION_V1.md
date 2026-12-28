# VentuSample offline pipeline federation v1

Reaper is the canonical owner of this orchestration contract. VentuSample remains the owner of its C++20/C11 generator, DSP graph, native processors, WAV/FLAC implementation, preset persistence and desktop/device adapters. The integration is local-first and offline-only.

## Contract surface

Source: `federation/ventusample/offline_pipeline_v1.rpr`
Conformance: `federation/ventusample/offline_pipeline_tests_v1.rpr`
Binding: `RPR-FED-005` / `ventusample.audio` in `backend/federation.v1.rpr`.

The `.rpr` module validates a 23-field render request, deterministic built-in effect chain, acyclic ordered routing graph, local output path, output format, frame/sample-rate/channel limits, memory estimate, worker count, deadline, queue pressure and explicit confirmation. It also owns job-state transitions, cooperative cancellation decisions, bounded retry admission, monotonic deadline checks, idempotent operation replay and optimistic generation checks.

## Render request layout

| Index | Field | Bound |
|---:|---|---|
| 0 | Schema | `ventusample.offline-render.v2` |
| 1 | Request ID | Non-empty text, max 128 |
| 2 | Expected generation | Integer 1–1,000,000 |
| 3–4 | Project and preset IDs | Non-empty text, max 128 each |
| 5 | Sample rate | 22,050; 44,100; 48,000; 88,200; 96,000; 176,400; 192,000 Hz |
| 6 | Channels | 1–8 |
| 7 | Format | PCM16/PCM24/Float32 WAV or PCM24 FLAC |
| 8 | Frames | 1–345,600,000 |
| 9 | Seed | Integer 0–2,147,483,647 |
| 10 | Tempo | 30,000–300,000 milli-BPM |
| 11–14 | Worker, memory, queue and timeout budgets | Bounded positive integers |
| 15–16 | Destination scope and relative path | Local project only; traversal and absolute paths rejected |
| 17–20 | Overwrite, callback, confirmation, determinism | Overwrite=false, callback=false, deterministic=true; mutations require confirmation |
| 21–22 | Effect chain and routing graph | Bounded lists with allowlisted, deterministic local effects and acyclic node ordering |

The memory admission estimate is `frames × channels × 12 + effect_memory_mib × 1 MiB + 1 MiB`, representing three float32 working planes, the sum of declared per-effect working-memory reservations and a fixed reserve. The complete effect chain is bounded to 2,048 MiB declared working memory and 600,000 ms cumulative tail. These are admission estimates, not measurements of the native renderer's actual peak RSS or processor tail. Queue admission considers both the requested job and already-reserved memory, preventing declared-budget overcommit.

## Lifecycle and safety

Allowed transitions are `draft → previewed → queued → rendering → completed|failed|cancelled`; queued work may be cancelled, and failed work may only be re-queued through the bounded retry rule. Retry is allowed for a small transient-error allowlist and at most twice. Cancellation is cooperative: this contract does not asynchronously terminate a native worker.

The module rejects audio-callback execution, remote destinations, arbitrary/unregistered effect types, non-deterministic or untrusted effects, overwrite requests, invalid route edges and invalid/stale mutation generations. It does not load plugins, open media, create files, start workers, schedule audio devices or execute DSP. Those mechanisms stay in their existing VentuSample owners.

## Verification

The Reaper CI workflow parses and runs the conformance fixture (including cumulative effect-memory and effect-tail rejection cases) in both the tree-walk reference runtime and bytecode VM. VentuSample's `reaper-language.yml` additionally imports this exact Reaper-owned file from its pinned Reaper checkout, proving the cross-repository binding. The tests establish policy behavior only; they do not claim native worker throughput, DAW real-time safety, VST3 host behavior or a completed persistent job queue.

Stable diagnostics:

- `RPR-VS-1001` — invalid or over-budget render request.
- `RPR-VS-1002` — invalid operation value.
- `RPR-VS-1003` — unsupported operation.
- `RPR-VS-1004` — missing explicit user confirmation.
