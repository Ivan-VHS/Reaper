> Historical v1 design baseline. The current runtime contract is [HYR Engine v2](HYR_ENGINE_V2.md); use that document for the current API and supported capabilities.

# HopeYouRise / HYR engine integration v1 — historical

HopeYouRise is the game product and HYR is its standalone C17 runtime. HYR Audio is a separate optional game playback library; it does not change the deterministic simulation or grant HYR device access.

HopeYouRise is the game product. HYR is its standalone engine runtime. Reaper and DAK are consumers/providers around the engine, not owners of the HYR simulation core.

**HYR is only a game engine. It is not a standalone game and it does not own a game's roster, characters, moves, arenas, campaign, story, or game-specific balance.**

Games built with HYR own their domain data and gameplay. HYR supplies reusable world/runtime, simulation, scene, collision, rendering, presentation and tooling capabilities. Potreby is a separate consuming game, not a component or product mode of HYR.

The direction is one shared architecture for 2D, 2.5D and 3D: projection, camera, physics and render paths are selectable capabilities over common runtime contracts, not three unrelated engines.

## 2. Ownership and integration boundaries

| Area | Canonical owner | Responsibility |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB query, software rendering | HYR | Standalone C17 library API |
| Game audio voices, music PCM stream ring, buses and platform sonic profiles | HYR Audio | Optional C17 static library \`hyr_audio\` |
| Game cue rules and event-to-asset policy | Reaper | C17 policy library and \`.rpr\` contracts |
| Offline music/SFX creation, DSP authoring, pack cooking and loudness analysis | VentuSample | Offline content pipeline; supplies decoded/PCM-ready assets |
| Physical audio devices, callbacks, decode workers, output conversion and recovery | DAK/platform host | Capability-gated user-space adapter |
| Combat decisions, attack/cancel windows, contact adjudication and AI policy | Reaper | C17 policy library and \`.rpr\` contracts |
| Sprite atlas/clip timing, animation events and presentation policy | Reaper + HYR renderer | Bounded atlas/presentation adapter |
| Input, clock, windows, surface presentation and session rights | DAK host services | Versioned user-space host ABI |

## Runtime pipeline

\`\`\`text
Host clock/input -> Reaper policy -> HYR world -> Reaper combat -> HYR renderer -> DAK present

Game events -> Reaper cue policy -> bounded HYR audio command queue
PCM asset worker -> stream ring -> HYR voice mixer -> bus gain -> platform profile DSP
             -> float32 stereo block -> DAK/platform device callback
\`\`\`

The simulation must not acquire input or audio devices, open files, allocate operating-system objects, create windows or make network requests. The audio callback must not read simulation state, perform I/O, allocate, lock, wait, log or invoke host callbacks.

- HYR is independently buildable through its own CMake project and has a native C17 static-library target.
- HYR includes a bounded offline C17 technique pack for dirty-tile invalidation, grid DDA ray casting, BSP/PVS visibility, visplane merging, generation-aware resource caching, triangle-to-span conversion/fill, Bezier tessellation, fixed-point math, trig lookup and 2D light accumulation. See [HYR Carmack-era technique adoption v1](../hyr/docs/CARMACK_35_ENGINE_ADOPTION_V1.md) for all 35 decisions and their maturity.
- Reaper composes HYR with independently tested combat and sprite-presentation libraries and ships `.rpr` policy modules.
- The canonical state hash is a replay divergence diagnostic. It is not a cryptographic attestation or anti-cheat proof.
- Duck's adapter is a host-side contract; concrete input, window and present providers remain separate work.
- Engine source remains a user-space dependency. It is not copied into or loaded by the Duck kernel.

- HYR has an independently buildable C17 world/render static library.
- \`hyr_audio\` is an independently buildable optional C17 static library with a fixed voice pool, SPSC control queue, PCM clip playback, a caller-owned streaming ring, eight buses and runtime platform-character profiles.
- Reaper owns game event/cue policy; VentuSample owns offline audio authoring and content production.
- DAK owns the physical audio-device lifecycle and callback scheduler. HYR writes float32 stereo blocks only.
- The canonical simulation state hash does not include audio state or device output.

### Shared coordinate and mode model

- **2D:** orthographic projection; gameplay/collision in XY; Z can represent draw order.
- **2.5D:** deterministic 2D gameplay plane with perspective camera, depth layers, 3D scenery, lights and shadows.
- **3D:** 3D transforms, colliders, spatial queries, navigation, cameras, lighting and PBR materials.
- **Common presentation:** UI, SDF typography, world-space indicators and camera effects use shared versioned contracts.

The authoritative simulation must not depend on render FPS. Interpolation, camera shake, post-processing and visual effects never feed back into deterministic gameplay state.

## 4. Current native implementation

The standalone C17 target is built from hyr/ and does not require Python or a graphics SDK.

| Capability | Current implementation |
|---|---|
| Fixed-step world and entity lifecycle | Implemented in HYR |
| AABB candidate query | Implemented; no response solver |
| Software rectangle fallback renderer | Implemented; no texture backend |
| Bounded CPU scanline spans, span fill and technique kernels | Implemented as separate C17 APIs; not yet a full material/depth triangle renderer |
| Canonical world-state hash | Implemented |
| Combat decision/contact policy | Reaper native policy; trusted physics evidence is a host obligation |
| Sprite clip/presentation policy | Reaper native policy; decoded texture provider remains external |
| Game audio mixer, SPSC command queue, PCM stream ring, eight buses, sonic profile DSP | Implemented in \`hyr_audio\`; native device provider and asset decoder are external |
| Target deadline, underrun, device-loss and long-duration qualification | Per-platform acceptance work remains required |
| Native GPU, scene/save, asset manager, editor and rollback | Separate roadmap work |
