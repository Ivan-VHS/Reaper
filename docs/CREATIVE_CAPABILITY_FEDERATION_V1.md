# Reaper Creative Capability Federation v1

**Contract:** reaper.creative-capability-federation/v1  
**Source:** federation/creative_capability_federation.v1.rpr  
**Conformance:** tests/creative_capability_federation.v1.rpr  
**Workflow:** .github/workflows/creative-capability-federation.yml  
**Owner:** Reaper  
**Purpose:** one evidence-based admission surface for UI, visual design, game runtime, audio providers, repository integration and bounded evolution.

## 1. Outcome

Reaper becomes the shared control plane for creative and interactive work. It owns stable capability identities, contracts, provider selection, compatibility checks, effect admission, budgets, diagnostics and the orchestration record.

It does not absorb domain engines or device authority. Each operation remains implemented by its actual owner and is enabled only when that provider, contract version, operation and required effects are verified.

The registry is deliberately evidence-based. A planned feature, an open pull request or a validated descriptor is not treated as a working renderer, game runtime, audio editor or hardware provider.

## 2. Capability map

| Area | Existing implementation | Remaining provider work |
|---|---|---|
| Interface scene | C17 retained scene, layout, focus, hit testing, accessibility, SVG reference output | Native platform hosts, full input, font shaping and GPU surface |
| Advanced appearance | CPU compositor and advanced paint compositor are proposed in open PRs | Merge, full repository CI, .rpr binding and qualified host rendering |
| Display lifecycle | Fractional DPI and damage-region work is proposed in an open PR | Merge, native display discovery and partial-frame presentation |
| Graphics and 3D content | Scene and renderer contracts exist | Layered raster editor, advanced vector tooling, 3D model/render workflow and asset codecs |
| Games | Game Forge contracts, fixed-point OBB solver, game logic policies, HYR C17 foundation | More physics shapes/CCD/3D, asset pipeline, authoring tools, complete runtime and host qualification |
| GPU | Bounded GPU device/resource/frame/command admission contracts | Real device, driver, shader, submission, synchronization, presentation and recovery adapters |
| Audio | Device request and game-audio intent contracts; VentuSample federation binding | Full session editing, waveform, MIDI, routing, effects, offline render and hardware streaming through VentuSample |
| Integration | Versioned backend federation with stable provider identities | Individually verified adapters and cross-repository conformance |
| Self-improvement | Evidence ledgers and bounded disposable-worktree candidate testing | Configured proposal provider, independent review, reproducible CI and staged promotion |

## 3. Ownership rules

- **Reaper:** language semantics, domain policy, stable IDs, deterministic planning, compatibility checks, capability admission, evidence and orchestration.
- **HYR:** standalone C17 game-runtime mechanisms.
- **DAK:** operating-system services, windows, input, GPU/device lifecycle, surfaces and privileged host capabilities.
- **Pytyliki:** bounded native mechanisms, memory, CPU/SIMD and native ABI services where assigned.
- **VentuSample:** audio project, graph, synthesis, DSP, media processing and audio-device runtime.
- **Platform hosts:** target-specific font shaping, codec and platform presentation providers where no single repository owns that mechanism.

No peer repository's private implementation is copied into Reaper. Cross-project calls use versioned contracts and explicit transports. A valid Reaper descriptor is not a host permission.

## 4. Maturity meanings

| State | Admission behavior |
|---|---|
| implemented | Admit only the operations listed in the registry when the binding is verified |
| partial | Admit only the listed subset and label the result limited |
| delegated | Require a verified external provider and exact contract match |
| specified | Deny execution; a contract or design exists without a qualifying implementation |
| pending_merge | Deny execution from main until the implementation is merged and re-audited |
| planned | Deny execution; the implementation has not been delivered |
| policy_denied | Always deny, regardless of a supplied provider binding |

The catalogue currently distinguishes 32 capability records. These are inventory entries, not 32 completed features.

## 5. Provider binding and admission

A provider binding uses the positional record:

    [schema, capability_key, provider_id, contract_id, contract_version, transport, provider_status, operations, granted_effects, payload_bytes, timeout_ms, expected_generation]

The validator checks:

- exact capability/provider/contract/version identity;
- allowlisted transport and provider evidence state;
- non-empty operation subset declared by the selected capability;
- every required effect is explicitly included and no undeclared effect is granted;
- unique operations/effects and bounded payload, timeout and generation values.

Batch admission is atomic: one invalid or unavailable operation rejects the entire batch. Admission returns a decision record only. It does not dispatch a process, load a library, open a file, access a device, submit GPU work or write audio.

Host-issued capabilities remain mandatory at the actual mechanism boundary. A provider must validate its own inputs, resource ownership, ABI and generation again.

Stable diagnostics include:

- RPR-CR-0001 — invalid or over-limit binding batch;
- RPR-CR-0002 — provider binding validation failed;
- RPR-CR-0003 — duplicate capability in one admission batch;
- RPR-CR-0004 — atomic batch rejected;
- RPR-CR-0010 — incomplete evolution proposal evidence;
- RPR-CR-0020…0023 — capability, backend, game or audio-provider preflight failure.

## 6. Current visual and gaming layers

The existing retained UI runtime is the canonical scene model. The SVG renderer is a concrete reference output path, not a native GPU window.

The following workstreams are already open as separate PRs and are represented as pending until integrated and verified:

- Reaper CPU reference render pipeline v1 — https://github.com/Ivan-VHS/Reaper/pull/1218
- Advanced retained-mode compositor v2 — https://github.com/Ivan-VHS/Reaper/pull/1219
- Fractional DPI and bounded damage tracking — https://github.com/Ivan-VHS/Reaper/pull/1216

The game capability surface builds on Game Forge, the Reaper fixed-point physics solver, deterministic game logic and HYR. It does not yet establish a full universal 2D/2.5D/3D game engine. Actual GPU and platform input remain host operations. HYR remains a standalone runtime, not a second application-level authority.

## 7. Audio integration

VentuSample remains the only owner of audio processing and editing. Reaper owns the audio-facing capability contract, request validation, bounded planning, provider identity, queue policy and evidence. DSP, synthesis, media codecs, offline audio rendering and device callbacks execute only in VentuSample's qualified mechanisms.

The VentuSample offline pipeline is proposed in https://github.com/Ivan-VHS/Reaper/pull/1200. Its operations remain pending on Reaper main until that change is merged and revalidated. This federation does not introduce a second WAV renderer, DAW, audio callback or DSP implementation in Reaper.

Full multitrack project editing, waveform manipulation, MIDI editing, routing UI, automation lanes, plugin hosting and media import/export are not claimed complete by the current Reaper main branch.

## 8. Self-improvement and governance

Reaper already has a bounded source-evolution host adapter that tests provider-generated .rpr patches in a disposable Git worktree. Candidate limits, regression requirements and review output are defined in docs/SELF_IMPROVEMENT_LOOP_V1.md.

This federation adds an evidence envelope for an evolution proposal. A proposal must carry source and regression paths confined to selfhost/ (with .rpr and _tests.rpr suffixes), valid 64-character hexadecimal SHA-256 base and patch digests, seven successful gate results, different author/reviewer identities, bounded file/line/cycle counts and a rollback reference before it is marked READY_FOR_HUMAN_REVIEW.

This is not automatic self-modification or merge authority. It does not invent a model provider or credentials. No self-approval, automatic protected-branch merge, test bypass, untrusted code execution in privileged CI or unbounded recursive generation is permitted. Independent review and normal repository CI remain mandatory.

## 9. Verification

Run from the repository root:

~~~sh
python -m reaper --check federation/creative_capability_federation.v1.rpr
python -m reaper --check tests/creative_capability_federation.v1.rpr
python -m reaper tests/creative_capability_federation.v1.rpr
python -m reaper --engine vm tests/creative_capability_federation.v1.rpr
~~~

The GitHub workflow executes both the tree-walk reference runtime and bytecode VM. CI must pass on the exact pull-request head before merge.

A passing registry test verifies contract validation and admission policy. It does not certify that GPU hardware, audio hardware, an OS host, a native game renderer or a full multimedia editor is installed or qualified.
