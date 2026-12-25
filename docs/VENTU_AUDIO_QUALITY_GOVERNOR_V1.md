# Ventu Audio Quality Governor v1

Reaper owns generation policy, admission and cross-project orchestration. VentuSample owns the audio graph, DSP, local rendering and signal measurements.

## Quality feedback contract

The governor consumes a normalized report from VentuSample's read-only analyzeSampleQuality path. The transport shape is deliberately small and versioned:

- Profile: [schema, max_true_peak_dbtp, max_abs_dc, max_clipping_ratio, min_stereo_correlation, min_score, target_lufs, lufs_tolerance, require_lufs].
- Report: [schema, valid, passed, technical_score, true_peak_dbtp, dc_offset, clipping_ratio, stereo_correlation, has_lufs, integrated_lufs, frames].

The governor checks the input envelope, then returns one of:

- accept: retain the render as a candidate.
- adjust: make the named correction and render a new deterministic variation.
- defer: a requested measurement is not applicable (for example, integrated LUFS on a short one-shot).
- review / reject: the report or its quality evidence is insufficient.

The feedback path is intentionally non-destructive. It does not rewrite samples, alter a project, or silently change generator parameters. The host decides whether to apply a suggestion and asks VentuSample to render another candidate. This makes the self-improvement loop reproducible and reviewable instead of an unbounded autonomous mutation loop.

## Local neural-assist boundary

ventu_local_ai_admission accepts only a local model identifier, a caller-supplied model digest, an explicit user approval, a deterministic 32-bit seed and the offline_worker mode. Network and audio-callback execution are denied.

This is an admission contract, not a neural renderer. The trusted host must verify the model digest, locate the model, run an actual inference backend and return a result. No model provider or executable neural inference engine is added by this policy slice. The existing Ventu neural-audio contract likewise keeps inference outside the real-time callback and disallows external audio upload.

## VST3 boundary

ventu_vst3_insert_admission requires an available Steinberg SDK, local trust approval and user approval. It rejects requests that require sandboxing because the current Vst3AudioInsert executes native plug-in code in-process. Do not present this as an isolated plug-in sandbox.

VentuSample already has a VST3 host adapter source and an opt-in CMake switch VENTU_BUILD_VST3_HOST; the switch is OFF by default and requires an external Steinberg VST3 SDK checkout. This policy does not enable that switch or certify any third-party plug-in.

## Verification

Run the Reaper language checks from the repository root:

    python -m reaper --check reaper/ventu/audio_quality_governor_v1.rpr
    python -m reaper --check tests/ventu_audio_quality_governor_v1.rpr
    python -m reaper tests/ventu_audio_quality_governor_v1.rpr

The expected test marker is VENTU_AUDIO_QUALITY_GOVERNOR_V1:PASS.
