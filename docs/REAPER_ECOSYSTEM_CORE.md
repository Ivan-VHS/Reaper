# Reaper Unified Ecosystem Core v2

The Reaper ecosystem core has a **13-repository catalogue**: Reaper plus 12 domain repositories. Reaper is the single language-level entry point and native dispatch coordinator. Domain implementations remain owned by their repositories; this is a modular monolith with versioned native boundaries, not a source-code flattening exercise.

## Core ownership map

| Repository | Reaper core role | Authoritative implementation owner |
|---|---|---|
| Reaper | Language semantics, compiler, typed FlowIR, verifier, lowering, Studio and orchestration | Reaper |
| DAK | OS kernel, DABI64, processes, memory, syscalls, VFS, devices and desktop | DAK |
| Pytyliki | Processor/hardware discovery, bounded measurements, native ABI and low-level IR | Pytyliki |
| OPlague | Device inventory, package evidence, driver compatibility and guarded lifecycle | OPlague |
| VentuSample | Sample generation, arrangement, audio DSP, mastering, offline render and playback | VentuSample |
| Kaskad | Exact mathematics, research definitions, proof obligations, counterexamples and reproducible experiments | Kaskad |
| SAM | Merge eligibility, queues, decision receipts, GitHub actuation and reconciliation | SAM |
| Kungen | Curriculum, training methodology, safeguarding, assessment and publishing | Kungen |
| Potreby | Deterministic fighting-game rules, round plans, hitboxes, roster and assets | Potreby |
| DIND | Creative briefs, storyboards, shots, timelines, production jobs and media delivery | DIND |
| Noi | Local media playback/review, LUTs, lens profiles, motion and visual workflows | Noi |
| Builder-UPT | Toolchain discovery, build plans, guarded execution and artifact packaging | Builder-UPT |
| HopeYouRise | Reusable deterministic game engine, simulation, state hash, CPU renderer, input and replay | HopeYouRise |

## Native kernel entry point

- C17 API: `include/reaper/repository_kernel.h`, `src/repository_kernel.c`.
- Dispatch: `reaper_repository_call_v1`.
- Provider registration: `reaper_repository_provider_register_v1`.
- Native CMake target: `reaper_repository_kernel`.
- Native test: `tests/test_repository_kernel.c`, CTest name `native-reaper-repository-kernel-v1`.
- Reaper language catalogue: `core/repository_kernel.rpr`.
- Machine catalogue: `core/repository_kernel.v1.json`.
- Add-on catalogue v2: `addons/ecosystem/registry.v2.json`.

The call path is: Reaper program/policy → typed repository and operation request → C17 kernel → registered owner provider → bounded response. A provider can be registered only for a known repository and versioned operation table. Operation effects must fit that repository's allowlist and the caller's explicit grant. Input and output buffers are bounded. Unknown repositories, unknown operations, missing providers, version mismatches and ungranted effects fail closed.

## Maturity and truthfulness

The dispatcher and 13-entry core catalogue are implemented in this branch. The 12 peer repositories now carry their own versioned Reaper provider contracts and local conformance fixtures. **Those contracts are not native runtime providers.** At this point the peer callback count is zero; a peer returns `provider-unavailable` until its owner-side native callback is linked, registered and verified. The native callback is trusted host code, not a sandbox. Imported source is never auto-executed. Mutating operations continue to require the owner repository's approval and recovery rules.

The next required implementation step is one native adapter per peer, bound to its actual native runtime and tested against the v1 operation contract. A descriptor, syntax check, or successful registry lookup is not evidence that the remote engine executed. Full federation is not complete until all 12 provider callbacks are registered, runtime smoke tests pass, and per-repository parity/security gates are green.

The v1 add-on/catalogue artifacts remain available for compatibility and historical reference; v2 is the current 13-repository core view.
