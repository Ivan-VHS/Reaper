# HopeYouRise / HYR engine integration v1

## Decision

HopeYouRise is the game product and HYR is its standalone C17 runtime. HYR owns the bounded game audio mixer as a separate runtime library. Reaper owns game cue/trigger policy; VentuSample owns offline audio creation and DSP authoring; the platform host owns physical device I/O and callback scheduling.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB query and software fallback rendering | HYR | C17 library API |
| Game audio voices, music stream ring, buses, real-time mix and platform sonic profiles | HYR Audio | Optional C17 \`hyr_audio\` library; separate from the simulation tick |
| Game cue IDs, event sequencing and per-state music/SFX policy | Reaper | \`.rpr\` application policy |
| Offline music/SFX generation, sample authoring, pack metadata and loudness analysis | VentuSample | Offline build/content pipeline; produces PCM-ready assets and manifests |
| Audio device discovery/open/start/pause/submit/drain/close and callback scheduling | DAK or other trusted host | Capability-gated host adapter; never inside HYR |
| Combat decisions, attack/cancel windows, contact adjudication and AI policy | Reaper | C17 policy library and \`.rpr\` contracts |
| Sprite atlas/clip timing and presentation policy | Reaper + HYR renderer | Bounded presentation adapter |
| Input, clock, windows, surfaces, process/session rights and packaging | DAK host services | Versioned user-space ABI |

## Frame and audio pipelines

\`\`\`text
Host clock/input -> Reaper policy -> HYR world -> Reaper combat resolution -> HYR render -> host present

Game events / Reaper cue policy -> HYR audio command queue -> voice mixer -> profile DSP -> float32 stereo block -> host device callback
Worker thread / VentuSample asset export -> PCM decode/resample -> caller-owned stream ring ----^
\`\`\`

The simulation does not read input devices, open files, allocate OS objects, create windows or make network requests. The audio callback does not read simulation state, perform I/O, allocate, lock, wait, log or invoke host callbacks. The host owns both input acquisition and the physical audio device.

## Audio real-time boundary

The command queue and each stream ring are SPSC. There is one control producer and one audio consumer; each stream ring has one decoder producer and one active playback voice. The callback only reads prevalidated metadata and caller-owned PCM memory. Buffers remain alive and immutable for the duration of playback. Atomics on the callback path are checked for lock-free support during initialization. A target that cannot guarantee this is rejected instead of silently falling back to a blocking lock.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world, entities, AABB candidate query and canonical state hash | Implemented in HYR |
| CPU software rectangle renderer | Implemented in HYR; no GPU backend |
| Combat and sprite policy | Implemented as Reaper native adapters |
| Audio voice mixer, SPSC commands, PCM streaming ring, buses and profile DSP | Implemented in \`hyr_audio\`; native device provider is external |
| Audio codecs, asset cooking, device backends and deadline qualification per target | Host/asset-pipeline work; not claimed by this library |
| Native GPU, scene/save, editor, online PvP/rollback | Separate roadmap work |
