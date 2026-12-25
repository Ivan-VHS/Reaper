# Reaper consumer contract: Pytyliki EBU R128 v1

**Interface:** `pytyliki.audio-loudness.v1`  
**Producer:** Pytyliki C11 audio companion library  
**Consumer:** Reaper `.rpr` reference-runtime policy module  
**Status:** implemented reference-runtime consumer; native compiler/VM parity remains pending

## Ownership

Pytyliki measures the sample buffer and emits the versioned report. Reaper validates the report, applies target policy and computes an advisory gain delta. The shared envelope is defined by the mirrored Draft 2020-12 schema `schemas/pytyliki.audio-loudness.v1.schema.json`.

Reaper does not reimplement the sample-level K-weighting filters and does not read or mutate the audio buffer.

## Reaper API

Module: `stdlib/audio_loudness.rpr`

- `audio_loudness_report_valid(report)` checks the schema identity, algorithm, mode, 48 kHz mono/stereo shape, integer milli-LUFS values, window validity flags and integrated block counts.
- `audio_loudness_gain_plan(report, target_lufs_milli)` returns `[accepted, code, gain_milli_lu, safety_status]`.

The target is bounded to -36.000..0.000 LUFS. The gain delta is the requested target minus measured integrated loudness. A positive or negative estimate is still only a plan; it does not run a processor, write a file, alter samples or grant an effect capability.

## Safety and correctness

- Momentary and short-term values are ungated; integrated loudness is gated.
- Invalid/silent windows use explicit validity flags and zero sentinels, never NaN or infinity.
- A valid integrated result requires at least one accepted integrated block.
- Used blocks cannot exceed complete blocks.
- A report without integrated loudness cannot produce a gain plan.
- True peak is not present in this report. The gain plan always states `TRUE_PEAK_NOT_MEASURED`; it must not be treated as a clipping-safe normalization instruction.
- The fixture in `examples/audio_loudness_policy.rpr` is synthetic and is not a measurement of an actual audio file.

## Verification

Run:

```sh
python -m reaper --check examples/audio_loudness_policy.rpr
python -m reaper examples/audio_loudness_policy.rpr
```

The `Reaper audio loudness policy` GitHub Actions workflow executes this fixture on changes to the module, report schema or example.

## Reciprocal boundary

Pytyliki owns C11 measurement and deterministic JSON serialization. Reaper owns language-level validation and policy. The JSON file is an explicit offline interchange artifact, not a live audio bus or an implicit FFI call. A future real-time meter, true-peak guard, multichannel report or audio-processing graph requires a separate versioned contract and evidence.
