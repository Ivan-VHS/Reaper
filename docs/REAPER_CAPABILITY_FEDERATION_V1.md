# Reaper Unified Capability Federation v1

**Schema:** `reaper.capability-federation.v1`  
**Executable source:** `backend/capability_federation.rpr`  
**Smoke fixture:** `examples/capability_federation_smoke.rpr`  
**Status:** implemented registry and evidence-shape validator; no provider execution is added by this increment.

## Purpose

This registry gives Reaper one inspectable view of five capability domains: visual/design, games, audio, inter-project interoperability and controlled self-improvement. It joins existing Reaper modules and peer ownership records without copying specialist engines into the language runtime.

Every row contains a stable ID, domain, capability, owner, provider, maturity, contract ID/version, required host capabilities and evidence paths. The catalogue is additive; it does not change the language grammar, Semantic Core, bytecode format, DABI64 or any peer ABI.

## Maturity rules

| State | Meaning |
|---|---|
| `implemented_core` | The specifically named bounded operation exists in source and has a corresponding test. This does not mean the entire product domain is complete. |
| `partial` | Some descriptors, policy, deterministic algorithms or a narrow native slice exist; full application/provider parity is not established. |
| `delegated` | Another repository owns the real implementation. Reaper may validate metadata and plan a handoff, but this entry does not claim a live native adapter. |
| `planned` | No qualified implementation exists. A provider receipt cannot promote it to an available capability. |

A row's maturity is intentionally conservative. In particular, a renderer that produces deterministic SVG is not a full raster editor; a projection contract is not a GPU renderer; AABB contact selection is not a complete physics solver; MIDI event plans are not sound; and a provider manifest is not a running provider.

## Capability map

### Visual and design

- Deterministic glyph, icon, surface and diagram SVG generators are implemented in Reaper source.
- Font metrics, kerning, material and heightmap descriptors are partial.
- Font container/shaping, raster painting/retouch/codecs and full 3D/PBR/GPU rendering remain planned.
- GPU compilation, device access and display presentation require a qualified host provider and capability grant.

### Games

- HYR has a standalone C17 world/runtime foundation, CPU rectangle renderer, fixed-point scene/projection, AABB collision/contact selection and animation timeline.
- Those exact slices are recorded separately, so a passing test for one does not imply a universal 2D/2.5D/3D engine.
- Full physics response, continuous collision, navigation, asset decoding/cooking, GPU resource upload, production editor, saves, network/rollback and mod execution remain gated by native implementations and tests.
- Window/input/session/presentation belong to the Duck user-space host provider, not to the Reaper language runtime.

### Audio

- Reaper retains musical/session/timebase contracts and event planning.
- VentuSample remains the audio workstation and owns offline processing, DSP, sample rendering, audio export and plugin management.
- Realtime audio-device transport remains a host/provider responsibility. Reaper must not run interpreter work inside an audio callback.
- The current VentuSample row is delegated: the presence of a Reaper adapter module and a peer registry does not mean a live Reaper-to-VentuSample editing bridge or a complete DAW UI exists.

### Interoperability

- The repository federation contains nine peer entries and 774 Reaper reference-runtime contract records. That is a contract federation, not 774 live native integrations.
- Pytyliki, Duck and Framework Federation have explicit partial boundaries. Framework Federation v2 has a native C17 registry/callback bridge, but its own documentation records zero Reaper source-to-C ABI bindings and zero native domain handlers.
- Native calls remain behind versioned ABIs, trusted host callbacks, capability checks, explicit buffer ownership and bounded payloads.

### Controlled self-improvement

- Reaper's current evolution engine runs bounded syntax/test quality cycles and produces improvement proposals. It does not rewrite its own sources.
- AutoTeacher trains local CPU models on explicitly supplied data and writes checkpoints only when requested.
- A semantics-preserving optimizer, approved patch generator, isolated build/test runner and verified rollback workflow remain planned. No autonomous source mutation or privilege escalation is implied.

## Provider receipt validation

The Reaper module exports:

- `capability_catalog()`
- `capability_find(rows, id)`
- `capability_validate_catalog(rows)`
- `capability_domain_summary(rows, domain)`
- `capability_provider_receipt_shape_valid(id, receipt)`
- `capability_provider_receipt_status(id, receipt)`

A provider receipt is a nine-field record containing schema, capability ID, provider ID, contract ID/version, immutable source revision, passed/total test counts and declared host capabilities. Its tuple layout is also published in `schemas/reaper.capability-provider-receipt.v1.schema.json`. The Reaper function checks only the record shape and exact match to the catalogue. **It does not authenticate the receipt, execute provider code, prove the test run occurred, or grant a host capability.** A trusted host must verify provenance/signatures and authorization before dispatch.

## Verification

Run from the repository root:

```sh
python -m reaper --check examples/capability_federation_smoke.rpr
python -m reaper examples/capability_federation_smoke.rpr
python -m unittest tests.test_capability_federation -v
```

The fixture runs against both the tree-walk reference runtime and bytecode VM. The tests also verify that evidence paths in the catalogue exist. This increment validates the capability map and receipt schema; it does not create missing GPU, audio, physics or source-binding providers.
