# Reaper Creative Platform v1

**Contract:** `reaper.creative-platform/v1`  
**Source:** `backend/creative_platform.rpr`  
**Fixture:** `tests/creative_platform.rpr`  
**Python parity test:** `tests/test_creative_platform.py`

## Goal

Reaper is the language, semantic core, creative orchestration layer and owner of its versioned contracts. This module gives one executable capability registry across advanced visual design, games, audio federation, cross-project interoperability and governed self-improvement. It is intentionally a contract/control-plane slice, not a claim that every native backend is already implemented.

## Ownership boundaries

| Domain | Contract / policy owner | Execution owner | Current maturity |
|---|---|---|---|
| Semantic visual scene | Reaper | Reaper C17 reference scene + renderer adapters | Partial: retained scene, deterministic layout, SVG reference renderer |
| Advanced visual/native rendering | Reaper | Qualified Pytyliki/native providers and Duck host surfaces | Delegated: clipping, shaping, vector paths, GPU and platform backends remain open |
| Game logic and deterministic policy | Reaper | Reaper source/runtime | Partial: bounded game logic, physics and game-native request validation |
| Game execution | Reaper contracts | HYR | Partial: standalone C17 runtime; not a universal 2D/2.5D/3D production engine |
| OS/device/session services | Reaper request contracts | Duck | Delegated to explicit host adapters |
| Audio production and sound editing | Reaper integration contract only | VentuSample | External owner: DAW, recording, editing, DSP, device runtime, rendering and codecs |
| Cross-project interoperability | Reaper ABI/schema ownership | Versioned native adapters | Specified |
| Local learning | Reaper | Existing CPU neural/AutoTeacher reference | Partial |
| Self-improvement governance | Reaper | Human-approved toolchain and CI workflow | Specified |

Audio ownership is intentionally exclusive: Reaper may describe an audio project, submit an approved handoff, carry asset references and consume exported metadata. It must not add a competing DSP, codec, DAW, audio callback or audio-device engine. The actual editing and processing workflow lives in [VentuSample](https://github.com/Ivan-VHS/VentuSample).

## Visual design capability ladder

The existing Reaper UI Runtime v1 already provides a bounded retained scene graph, layout, accessible semantic metadata, hit testing, focus traversal, renderer callbacks and an SVG reference renderer. It is a foundation for high-end design systems, not a finished universal renderer.

The next visual layers are:

1. Scene authoring from `.rpr`: components, tokens, constraints, variants, themes, responsive rules and reusable assets.
2. Text and layout: font metrics/shaping, fallback, wrapping, bidirectional text, intrinsic sizing and localization.
3. Composition: clipping, scroll/virtualization, docking/splitters, vector paths, gradients, shadows, masks, filters and animation timelines.
4. Asset pipeline: raster/vector decode, color management, image/video resources, atlases, fonts and deterministic build manifests.
5. Native presentation: one qualified GPU provider, host surfaces, input/event translation, accessibility bridge, DPI and frame pacing.
6. Verification: golden images, layout invariants, accessibility checks, device-loss recovery and measurable frame budgets.

No graphics feature is considered production-ready solely because a schema or SVG preview exists. Native output needs test captures from a named provider/target.

## Game capability ladder

Reaper keeps deterministic game semantics and contracts. HYR owns its standalone execution core. The combined platform must grow through independently verified vertical slices: resource/asset loading, renderer snapshots and host presentation, sprite/atlas/tilemap pipelines, animation graphs, collision response and broader physics, input/controller providers, AI/navigation, replay/save, networking, editor/profiler and packaging. Each slice needs a runnable sample plus positive, negative, boundary and replay tests. A roadmap or render-intent validator is not proof of device execution.

## Audio handoff

The intended integration boundary is a versioned, user-approved handoff:

`Reaper project/policy → VentuSample project session → edit/process/render → exported assets + manifest → Reaper consumer`

The bridge still needs a concrete schema, transport choice, idempotency rules, resource identity, cancellation/error mapping and integration tests in both repositories. Until those are implemented, the registry reports the bridge as `specified`, not `implemented`.

## Interoperability contract

Every cross-project call must declare schema/version, provider identity, capability/effect, caller-owned request ID, bounded payload size, resource generation, provenance digest, result status and failure semantics. No imported component receives ambient OS, GPU, audio, network or filesystem authority. Native adapters validate the live resource and capability again; a Reaper-side validator is not an authorization grant.

## Governed self-improvement

Reaper already has a local CPU neural framework and AutoTeacher. The next step is to connect this to engineering evidence, not to let a model rewrite its own compiler or merge code autonomously.

A proposal is admitted only with a registered target, baseline digest, objective, non-empty regression-test set, rollback digest, bounded training/evaluation budget and explicit human approval. Candidate changes are tested against the unchanged baseline and the appropriate tree-walk, VM, native and target-specific suites. Only a human-approved, green, reviewable change may be promoted. Training data is explicitly supplied and stays local unless separately authorized.

## Executable API

- `creative_platform_catalog()` — ten stable capability records.
- `creative_platform_find_in(rows, key)` — lookup by stable ID or module key.
- `creative_platform_dependency_order(rows)` — deterministic dependency-first ordering; an empty result signals a cycle or invalid graph.
- `creative_platform_validate_catalog(rows)` and `creative_platform_validate()` — validate shape, ownership, unique IDs, effects, evidence, dependencies and cycle-free ordering.
- `creative_platform_request_valid(request, granted_effects, rows)` — validate an explicit, bounded, approved request envelope; it does not dispatch.
- `creative_platform_improvement_proposal_valid(proposal, rows)` — validate baseline/tests/rollback/budget/human-approval requirements; it does not mutate source.

Run the parity test:

```sh
python -m unittest tests.test_creative_platform -v
python -m reaper tests/creative_platform.rpr
python -m reaper --engine vm tests/creative_platform.rpr
```

## Current gaps — not represented as completed

- Full design renderer, native windows, GPU backends, text shaping, clipping, gradients, filters, vector paths and animation host.
- Full cross-platform production game engine and qualified graphics/device providers.
- Concrete Reaper ↔ VentuSample bridge and end-to-end audio-editing handoff.
- Complete polyglot ABI generation, live native adapter qualification and cross-repository conformance automation.
- GPU/native/.rpr/Studio neural integration and automatic evidence capture for self-improvement.

These are implementation gates, not claims of present capability.
