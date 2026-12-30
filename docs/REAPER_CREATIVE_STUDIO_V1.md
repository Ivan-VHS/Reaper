# Reaper Creative Studio Forge v1

**Contract:** reaper.creative-studio-forge/v1  
**Owner:** Reaper  
**Executable source:** backend/creative_studio_forge.rpr  
**Conformance:** tests/test_creative_studio_forge.py  
**Status:** project-admission and capability-planning slice; specialist engines retain implementation ownership.

## 1. Objective

Creative Studio Forge is the cross-domain control plane for projects combining advanced application design, graphics, games, sound and controlled learning workflows.

Reaper owns canonical project contracts, stable capability identities, dependency resolution, declared effects, least-privilege admission, versioned adapter requirements and deterministic maturity reporting.

Reaper does not absorb specialist implementations. A design contract is not a renderer, a GPU request is not a driver, a game audio cue is not a mixer, and a peer-adapter record is not proof that another executable can be invoked.

## 2. Current implementation truth

### Visual design and rendering

The repository contains three separate layers:

1. **UI Builder** — an AST-backed design model and Studio editing surface. Its v1 component set and canvas remain deliberately limited.
2. **UI Runtime** — a native C17 retained-mode scene core with bounded nodes, deterministic layout, a generic renderer ABI, an SVG reference renderer, hit testing, focus traversal and accessibility metadata.
3. **GUI Builder core** — a bounded native component catalogue and layout resolver for absolute, flex, grid, dock and flow layouts.

These are real foundations, but they do not yet provide a universal application generator or a complete native platform host. Window creation, OS input, text shaping, clipboard, drag-and-drop, platform accessibility publication and GPU/device presentation remain adapter work. Advanced shader rendering, PBR, HDR and post-processing must be qualified on a real target.

### Games

HYR is the shared game-engine owner. Its C17 runtime includes bounded world storage, generation-qualified entities, fixed-step advancement, scene hierarchy, fixed-point foundations, animation-timeline work and a CPU ARGB8888 rectangle renderer. Reaper owns game semantics, deterministic policy, source contracts and request validation.

Existing Reaper-side slices include a bounded 2D oriented-box physics solver, render/GPU request validation, game-audio cue policy, network/session envelopes and transactional save/replay contracts. These do not certify a production GPU backend, a complete 3D physics engine, real socket transport, hardware audio callbacks or durable target storage.

### Audio

VentuSample is the only owner of creative audio generation, offline DSP, sample processing, loudness analysis and audio assets. MIDI arrangement, waveform editing, recording, mixing and creative audio project workflows belong to VentuSample.

Reaper may own musical/gameplay semantics, cue ordering, project requirements and typed handoff contracts. Its game-audio device module validates stream and buffer requests; it is not a creative audio engine, DAW, plugin host or real-time callback.

The current repository documentation contains conflicting statements about the maturity of the VentuSample peer interface. Creative Studio Forge therefore marks live session/project handoff **blocked**. Reconcile the canonical federation contract and prove the exchange with tests before enabling a live runtime adapter.

### Self-improvement

Reaper has an offline CPU neural reference engine with eight model families and an AutoTeacher that performs explicit dataset preflight, bounded training, deterministic validation, early stopping and opt-in checkpoints.

This is controlled local learning, not autonomous source rewriting. Any proposed code or architecture change must remain a reviewable patch, pass deterministic tests and be accepted through ordinary repository review. No model receives ambient filesystem, network, device or publishing authority.

## 3. Capability records

The registry contains 33 stable records across six domains: integration, design, graphics, game, audio and learning.

Every record has eleven fields:

| Field | Meaning |
|---|---|
| Stable ID | Permanent RPR-CSF identifier |
| Module | Canonical capability key |
| Title | Human-readable responsibility |
| Domain | One of six controlled domains |
| Contract owner | Always Reaper |
| Mechanism owner | Reaper, HYR, VentuSample, Pytyliki, DAK or a trusted platform host |
| Maturity | Evidence-backed state |
| Contract | Observable responsibility and boundary |
| Dependencies | Required capabilities |
| Effects | Exact project or host effects required |
| Evidence | Source and documentation anchors |

Maturity states are deliberately conservative:

- **partial** — a bounded implementation exists, but the complete capability is not qualified;
- **specified** — the contract or roadmap exists, but the mechanism is not established;
- **delegated** — a specialist runtime or host must provide the mechanism;
- **blocked** — a known contract conflict prevents enabling the handoff;
- **reference_policy** — a policy reference exists without a target mechanism.

There is no blanket "complete" state. Each real backend must qualify independently.

## 4. Project envelope and admission

A project envelope is an ordinary Reaper list:

~~~reaper
make project := [
    "reaper.creative-project/v1",
    "my-game",
    "desktop",
    ["game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch",
     "game.world.step", "scene.validate", "gpu.submit",
     "surface.present"],
    [1024, 4096, 67108864, 0]
]
~~~

The six fields are:

1. schema identifier;
2. bounded project ID;
3. target: desktop, mobile, web or headless;
4. requested capability modules;
5. exact effect grants;
6. resource envelope: entity capacity, render-command capacity, asset-byte budget and audio-channel budget.

Admission expands the complete dependency closure, validates every capability and computes a deterministic dependency order. The effect list must exactly match the union of required effects. Missing grants and unnecessary ambient permissions are both rejected.

The project assessor reports one of:

- **partial** — the plan depends on bounded but incomplete capabilities;
- **adapter_required** — one or more native or specialist providers still need qualification;
- **blocked** — at least one selected capability is explicitly blocked;
- **reference_only** — only reference-policy evidence is present;
- **ERR** — the project envelope or capability graph is invalid.

An accepted envelope means only that the plan is structurally and contractually admissible. It does not claim that a host device, GPU, audio engine, network or external process is available.

## 5. Verification

From the repository root:

~~~sh
python -m unittest tests.test_creative_studio_forge -v
~~~

The tests run the same Reaper source through both tree-walk and bytecode VM engines. They cover:

- all 33 registry rows and deterministic dependency order;
- valid project closure and exact effect admission;
- missing and excessive effects;
- unknown and duplicate capabilities;
- invalid resource limits;
- explicit blocked VentuSample handoff;
- partial AutoTeacher maturity;
- duplicate IDs, unresolved dependencies, cyclic graphs, wrong owners and missing evidence.

This is a Reaper reference-runtime/VM conformance suite. It does not qualify GPU drivers, native windows, audio hardware, external transports or peer-repository execution.

## 6. Implementation sequence

1. **Visual host:** qualify a real native renderer, GPU compositor, input/event lifecycle, font shaping and accessibility publication against the existing UI Runtime ABI.
2. **Graphics pipeline:** implement shader/pipeline compilation, resource upload, synchronization, surfaces, device-loss recovery and measured PBR/HDR/post-processing on supported targets.
3. **Game authoring:** complete scene editor, asset import/cooking, animation authoring, 3D physics, profiler, replay and target-specific online transport.
4. **Audio federation:** reconcile the VentuSample adapter contract, then qualify versioned session, MIDI, DSP graph, project and asset exchange. Keep all creative DSP and audio editing in VentuSample.
5. **Learning loop:** connect explicit test/quality/performance evidence to change proposals, reviewable Reaper patches, regression execution and reproducible before/after measurements.

Each stage advances only when source, tests, documentation and CI evidence exist for that exact capability.
