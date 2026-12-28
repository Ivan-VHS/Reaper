# FrameForge Studio — ecosystem adoption v1

**Product:** FrameForge Studio  
**Canonical policy and orchestration:** Reaper (.rpr)  
**Native frame renderer and desktop app:** DAK user space (C11 core + Qt 6)  
**Project interchange:** dak.frameforge.project.v1  
**Status:** initial native authoring/rendering slice; codec and domain adapters remain separately qualified.

## Ownership

- **Reaper:** project policy, versioned interchange semantics, workflow orchestration, deterministic validation and adapter contracts.
- **Pytyliki:** future bounded host characterization and optional native mechanisms only after an explicit ABI and conformance evidence. It is not a second renderer in this increment.
- **DAK / Duck:** native desktop application, C11 timeline/keyframe evaluator, user-space image composition, file dialogs, process supervision and optional local FFmpeg invocation. The app is not kernel code and receives no privileged capability.
- **Potreby:** domain-owned fighting-game motion data and 60 Hz combat truth. FrameForge may import/export presentation clips; it cannot change hitboxes, fighter identity, timing or simulation state.
- **VentuSample:** optional offline soundtrack and final audio asset production. FrameForge itself is silent and owns no audio engine.
- **Kaskad:** research-only reference for deterministic timing/interpolation analysis. Visual output is not mathematical proof and must not alter research claims.
- **OPlague:** read-only host evidence about installed codec executables if a separate inspector adapter is later approved. It does not install codecs or alter drivers.
- **SAM:** repository delivery/CI evidence and approved release coordination. It does not bypass required checks or auto-merge its own change.
- **Kungen:** optional karate-specific instructional storyboard/export profile. Technical correctness, consent and instructor review remain human responsibilities.

## Project contract

A project declares positive width/height, an integer FPS, a bounded frame count and up to 64 layers. Each layer owns ordered transform keyframes and optional PNG cels keyed by frame index. The C ABI evaluator is allocation-free and does not perform file I/O, decode images or submit GPU commands.

Keyframes carry position, rotation, scale, opacity and outgoing easing (linear, smooth, step). Frames outside a track's key range hold its nearest endpoint. Duplicate or unordered frames, non-finite transforms, invalid scales and out-of-range frames are rejected.

## Rendering and codec policy

- PNG sequence is the lossless interchange baseline.
- MP4 is an optional offline user-space export through an explicitly selected local FFmpeg executable, launched without a shell.
- The v1 MP4 preset uses H.264/AVC, yuv420p, CRF 15 and fast-start metadata. It is not a claim of visually lossless output.
- Soundtrack creation stays in VentuSample. Audio muxing is a later adapter with a versioned timing contract.
- No remote inference, cloud rendering, telemetry, audio-device capture, privileged device access or automatic codec installation is part of v1.

## Maturity gates

A file-format validator passing is not proof that a native editor was built. A C core test passing is not proof that Qt, FFmpeg, GPU acceleration or Duck kernel integration works on every host. Keep source, build, host test, native packaging, codec and domain-adapter evidence separate.
