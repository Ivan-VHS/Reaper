# Reaper Semantic Novelty Engine — SNE-12 v1

**Schema:** reaper.semantic-novelty.v1  
**Primary language:** Reaper (.rpr)  
**Native implementation anchor:** C17  
**Status:** Reaper reference-runtime contracts plus a bounded C17 scoring library. Native compiler parity is not implied.

SNE-12 makes twelve unconventional ideas available as explicit, versioned Reaper operations. It is deliberately a small semantic library rather than twelve new reserved words: source remains readable, each contract can be imported independently, and the language grammar does not gain ambiguous keyword collisions.

## Language surface

Import stdlib/semantic_novelty.rpr as sne. Exported operations are called through the module namespace, for example sne["pain_score"](impact, recurrence, repair_cost).

| ID | Feature | Contract and behavior |
|---|---|---|
| SNE-01 | Workframe | Delegates to the existing frameworks/workframe_autoscaling.rpr; exposes its deterministic create and autoscale planners without duplicating the 60-kind registry. |
| SNE-02 | Native window | Validates a declarative window request and advances a versioned lifecycle (created, visible, hidden, closed). Real creation requires DAK desktop.window.create and a host adapter. |
| SNE-03 | Service | Validates a service descriptor and transitions (stopped, starting, running, stopping, failed). The declaration must request service.manager.control; only the host service manager can start or stop a process. |
| SNE-04 | Pain | Produces a prioritisation score from impact, recurrence and repair cost using a 50/30/20 weighted model. It measures work-item friction, not a person's psychological state. |
| SNE-05 | Zero | Creates a typed additive identity descriptor. A zero value is not nothing, missing data, an uninitialised pointer or an error. The initial arithmetic helper supports numeric addition. |
| SNE-06 | Concept prediction | Returns a hypothesis confidence, evidence count and admission label. Support is discounted by contradiction and insufficient evidence; admission is never proof of truth. |
| SNE-07 | Predicate | Exposes explicit equality and numeric comparison predicates, plus all, any and not. Unsupported type/operator combinations fail closed with nothing. |
| SNE-08 | Duplicate | Finds the first structural match, removes repeated values while preserving first-seen order, and counts removed duplicates. Inputs are bounded to 256 items. |
| SNE-09 | Suslik | A bounded, generation-scoped cache for results already supplied by the caller. It supports offer, take and prune with logical expiry; it never executes code speculatively. |
| SNE-10 | Personality grooming | Blends a base presentation profile with caller-supplied preferences across warmth, directness, formality, playfulness and detail. It does not infer identity, protected traits or personality from telemetry. |
| SNE-11 | Taste enhancer | Computes an explainable weighted mean of explicit preference scores. It does not claim to discover an objective or universal taste. |
| SNE-12 | Price durability | Stress-tests a price against a discount, unit-cost shock and minimum margin. Amounts use the smallest currency unit; stressed-cost rounding is conservative (ceiling). |

## Numeric conventions

Scores and percentages use basis points (bps): 10,000 represents 100%. Inputs must be integers in the range 0–10,000 unless a more restrictive rule is stated.

### Pain score

P = round-half-up(0.50 × impact + 0.30 × recurrence + 0.20 × repair_cost)

The result is a ranking aid; callers retain the raw components for explanation.

### Concept prediction

supported = round-half-up(support × (10,000 − contradiction) / 10,000)

confidence = floor(supported × min(evidence_count, minimum_evidence) / minimum_evidence)

The result is insufficient-evidence while evidence count is below the minimum; otherwise it is candidate only when confidence meets the caller's threshold. A candidate is a prioritised hypothesis, not a factual assertion.

### Taste enhancement

taste = round-half-up(sum(score[i] × weight[i]) / sum(weight[i]))

The arrays must have equal non-zero length (at most 16), each score and weight must be in range, and total weight must be non-zero.

### Price durability

net_price = floor(price × (10,000 − discount) / 10,000)

stressed_cost = ceil(unit_cost × (10,000 + cost_shock) / 10,000)

stressed_margin = clamp((net_price − stressed_cost) × 10,000 / net_price, −10,000, 10,000)

resilient is true only when stressed margin meets the caller's minimum margin. durability normalises the headroom above that minimum to 0–10,000. Inputs are positive minor currency units, each at most 1,000,000,000,000; discount and minimum margin must be below 10,000.

## Host and security boundaries

- A native-window value is a request/state contract. It does not create a window, own a framebuffer, access input devices or become a window manager.
- A service value is a lifecycle contract. It does not spawn, detach, signal or supervise processes by itself.
- DAK must independently check caller identity, object ownership, declared effects, granted capability, resource budget and target support before acting on either request.
- The Suslik cache stores data only. Cache contents are never interpreted as source, commands, paths or executable bytecode.
- Personality grooming and taste enhancement consume explicit user/application inputs; neither infers personal or sensitive attributes.
- Rejection uses nothing in the Reaper reference module; no partial mutation or hidden host effect is performed.

## Implementation maturity

- The existing Workframe module is reused by direct module delegation; SNE does not fork its catalogue or scaling algorithm.
- stdlib/semantic_novelty.rpr is an executable reference-runtime implementation of SNE contracts.
- src/semantic_features.c and include/reaper/semantic_features.h provide a bounded C17 library for window/service lifecycle validation, typed zero, pain scoring, concept confidence, numeric predicates, stable integer deduplication, the fixed-size Suslik result-handle cache, explicit presentation-profile blending, taste scoring and price-durability arithmetic. Workframe remains implemented by its existing Reaper module. The C library is a native API; it is not evidence that all Reaper .rpr constructs are lowered into native code or automatically bound to these C functions.
- Native window creation and process service control remain host-adapter responsibilities. No native GUI, service manager or kernel operation is claimed by this package.

## Example and tests

See examples/semantic_novelty_engine.rpr, tests/test_semantic_novelty.py and tests/test_semantic_features.c.
