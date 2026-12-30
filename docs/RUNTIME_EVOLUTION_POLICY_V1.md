# Runtime Evolution Policy v1

**Source language:** Reaper (`.rpr`)  
**Native anchor:** C17 policy helpers  
**Status:** implementation slice; host execution and native parity remain separately gated.

## Corrected terminology

The request's approximate terms are normalized as:

| Original wording | Correct technical English |
|---|---|
| “poetry capability” | **Portability capabilities** |
| “addiction runtamer” | **Additive runtime management** |
| “best-friend-help” | **Best-effort fallback** |
| “empty poice” | **Empty-policy guard** |
| “policy of update beams” | **Update-stream policy** |
| “sharping of gtouh” | **Growth shaping** |

The interpretations above are best-effort corrections from context, not a claim that the original phrases had only one possible meaning.

## Implementation

- **Portability capabilities — Portable Bortable.** Validates capability lists, rejects duplicate or malformed feature names and audits multiple candidate targets against a required profile.
- **Additive runtime management — Porteo.** Adds a component to a new registry snapshot only when the record is valid, the ID is unique, capacity remains available and the dependency graph is valid. It does not load or start the component.
- **Best-effort fallback — So Sweetie.** Selects the first successful precomputed Result, retains earlier failures for diagnostics and uses the supplied fallback only after every candidate fails. It does not invoke callbacks or retry side effects.
- **Empty-policy guard — Beppo Grillo.** Rejects an empty update policy, malformed rules and duplicate topics. An absent policy never means allow-all.
- **Update-stream policy — Beppo Grillo.** Applies per-topic pending limits and produces explicit accept, drop-new, reject or backpressure decisions for best-effort, at-most-once and at-least-once delivery modes.
- **Growth shaping — HlopCHINSO.** Limits requested queue growth to available capacity and rounds admitted growth down to a configured quantum. It returns an admission recommendation; it does not allocate or move data.

## Native boundary

`include/reaper/runtime_policy.h` and `src/runtime_policy.c` provide bounded C17 primitives for trusted host adapters. The Reaper modules remain the canonical application/policy surface. The C helpers are tested independently; this change does not claim they are bound into every Reaper execution backend or that native AOT parity exists.

No module in this slice opens a stream, downloads an update, starts a thread, loads a runtime extension, allocates queue payloads or performs a privileged host action. Those effects require a separate versioned adapter, capability grant and host-side verification.

## Verification

- Reaper reference-runtime smoke: `python -m unittest tests.test_runtime_evolution_policy -v`
- Native C17 policy tests: CMake target `reaper-runtime-policy-tests`, CTest name `native-runtime-evolution-policy`

Positive, negative, duplicate-ID/topic, empty-policy, missing-dependency, capacity and fallback cases are included. CI results are authoritative for repository integration.
