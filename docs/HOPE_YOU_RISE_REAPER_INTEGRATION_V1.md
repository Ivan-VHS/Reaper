# HopeYouRise / HYR engine integration v1

## Product decision

HopeYouRise is the game product and HYR is its standalone C17 runtime. Reaper owns game-domain policy; DAK owns privileged host/device services. HYR is an unprivileged user-space library.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World, entity lifecycle, fixed tick, AABB query, software rendering | HYR | Standalone C17 library API |
| Game music/SFX playback, voices, stream buffers, mix buses and sonic profiles | HYR Audio | Optional C17 \`hyr_audio\` library |
| Combat decisions, attack/cancel windows, contact adjudication and AI policy | Reaper | C17 policy library and \`.rpr\` contracts |
| Game audio cue/event policy | Reaper | \`applications/hope_you_rise/audio_policy.rpr\` |
| Offline music/SFX generation and DSP authoring | VentuSample | PCM-ready content/export pipeline |
| Audio device open/close, callback scheduling and output conversion | DAK/platform host | Capability-gated host adapter |
| Sprite atlas/clip timing and presentation policy | Reaper + HYR renderer | Bounded presentation adapter |
| Input, clock, windows, surfaces and session rights | DAK host services | Versioned user-space host ABI |

## Frame and audio flow

\`\`\`text
DAK input/clock -> Reaper policy -> HYR fixed tick -> Reaper combat -> HYR renderer -> DAK surface

Music/SFX events -> Reaper cue mapping -> HYR SPSC command queue -> HYR mixer/DSP
VentuSample assets -> host decode worker -> HYR SPSC stream ring -> float32 stereo -> DAK audio stream
\`\`\`

The simulation does not acquire input/audio devices, open files, create windows, allocate operating-system objects or make network requests. Audio callbacks do not read simulation state and do not allocate, lock, wait, log or invoke host services.

## Current delivery

- HYR and the Reaper combat/presentation adapters are separate C17 libraries.
- \`hyr_audio\` provides bounded game-time PCM playback and profile processing without owning device I/O.
- Reaper owns the event-to-cue contract; VentuSample remains the offline authoring project.
- DAK's host owns actual device providers and callback scheduling. No device backend is claimed by the engine library.
- The game remains offline-first. No network audio service or server dependency is introduced.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world, collision query and state hash | Implemented |
| CPU software renderer | Implemented; native GPU backend remains separate |
| Combat and sprite policy | Implemented as Reaper native adapters |
| Runtime game audio mixer and platform profiles | Implemented in optional \`hyr_audio\` library |
| WASAPI/ALSA/CoreAudio/DAK audio providers and codecs | Not included; host/asset pipeline work |
| Target callback deadline measurements and device-loss testing | Required per platform before production release |
