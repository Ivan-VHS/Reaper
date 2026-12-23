# HopeYouRise / HYR engine integration v1

## Product decision

HopeYouRise is the game product and HYR is its standalone C17 runtime. HYR Audio is a separate optional game playback library; it does not change the deterministic simulation or grant HYR device access.

## Responsibility map

| Layer | Canonical owner | Contract |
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

## Current delivery

- HYR has an independently buildable C17 world/render static library.
- \`hyr_audio\` is an independently buildable optional C17 static library with a fixed voice pool, SPSC control queue, PCM clip playback, a caller-owned streaming ring, eight buses and runtime platform-character profiles.
- Reaper owns game event/cue policy; VentuSample owns offline audio authoring and content production.
- DAK owns the physical audio-device lifecycle and callback scheduler. HYR writes float32 stereo blocks only.
- The canonical simulation state hash does not include audio state or device output.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world and entity lifecycle | Implemented in HYR |
| AABB candidate query | Implemented; no response solver |
| Software rectangle fallback renderer | Implemented; no texture/GPU backend |
| Canonical world-state hash | Implemented |
| Combat decision/contact policy | Reaper native policy; trusted physics evidence is a host obligation |
| Sprite clip/presentation policy | Reaper native policy; decoded texture provider remains external |
| Game audio mixer, SPSC command queue, PCM stream ring, eight buses, sonic profile DSP | Implemented in \`hyr_audio\`; native device provider and asset decoder are external |
| Target deadline, underrun, device-loss and long-duration qualification | Per-platform acceptance work remains required |
| Native GPU, scene/save, asset manager, editor and rollback | Separate roadmap work |
