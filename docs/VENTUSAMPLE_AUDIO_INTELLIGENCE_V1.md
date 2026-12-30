# VentuSample Audio Intelligence Policy v1

This module is the canonical Reaper policy plane for VentuSample audio quality, generation assistance, offline export admission and human-reviewed improvement.

## Ownership

- **Reaper** owns the versioned snapshot/intent contracts, measurement-based recommendations, render comparison and explicit action admission.
- **VentuSample** owns the native audio buffers, generation, DSP, VAS execution, mastering and export.
- The assistant never reads audio files, opens devices or performs DSP. It receives only validated numeric measurements produced by VentuSample.
- Neural inference, paid APIs, remote uploads and background audio collection are not part of this module.

## Runtime

- Main module: `ecosystem/ventusample/audio_intelligence_v1.rpr`
- Conformance fixture: `tests/ventusample_audio_intelligence_v1.rpr`
- Target engine: Reaper language runtime and bytecode VM.
- The module emits admission decisions, not side effects. A VentuSample native adapter must consume an approved profile.

The schema and field layout are defined in the source module and fixture. The canonical module can be imported by VentuSample integration code; VentuSample must not maintain a second, divergent copy of this policy.

## Profile semantics

The derived profile maps to VentuSample's existing `LivingAudioOptions`:

- `warmth`, `transientPunch`, `stereoWidth`, `deHarsh` and linear `outputCeiling`;
- a reproducible unsigned 32-bit seed;
- separate mastering trim, offline VAS preset location and local PCM24 export profile.

Recommendations are derived deterministically from the actual input snapshot and declared creative intent. Mono material always receives zero stereo width. Phase-unsafe material receives a conservative width recommendation. A hot source receives a separate mastering trim, not automatic loudness maximization.

## Self-improvement semantics

A render candidate must match the baseline in sample rate, channel count, frame count and deterministic seed. The quality gate rejects clipping, excessive estimated true peak, unsafe DC offset, severe phase inversion and signal-level regression. A safe candidate is only marked ready for A/B audition. Promotion requires explicit human listening approval.

## Current integration boundary

This policy is implemented and covered by a Reaper conformance fixture. The native bridge from the approved profile to `LivingAudioEnhancer`, `MasteringOptions`, and the desktop export service remains a separate VentuSample task. This module does not claim a trained AI model or automatic DAW self-modification.
