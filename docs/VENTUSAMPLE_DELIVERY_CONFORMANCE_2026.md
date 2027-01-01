# VentuSample Delivery Conformance 2026 — Reaper policy contract

**Policy:** `integrations/ventu_delivery_conformance_2026.rpr`  
**Fixture:** `tests/ventu_delivery_conformance_2026.rpr`  
**Contract IDs:** `ventu.delivery-profile.v1`, `ventu.delivery-evidence.v1`

## Responsibility

Reaper is the deterministic policy plane. VentuSample remains the owner of audio buffers, DSP, render, final WAV decoding, measurement, pack metadata and file hashes. Reaper receives only a versioned profile and a compact evidence record produced by VentuSample. It does not open files, run DSP, modify samples or claim a measurement it did not perform.

This extends the existing VentuSample audio-intelligence and quality-policy surfaces. It does not replace the existing Sample Quality Gate or create a second audio analyzer.

## Profile record layout

The current Reaper policy accepts a 14-field list:

| Index | Field |
|---:|---|
| 0 | `ventu.delivery-profile.v1` |
| 1 | Version (= 1) |
| 2 | Asset kind: `one_shot`, `loop`, `stem` |
| 3 | Required sample rate |
| 4 | Required bit depth (= 24) |
| 5 | Encoding (= `integer_pcm`) |
| 6 | True-peak ceiling in dBTP |
| 7 | Maximum absolute DC offset |
| 8 | Require SHA-256 verification |
| 9 | Require manifest metadata verification |
| 10 | Require human listening approval |
| 11 | Loudness policy |
| 12 | Destination: `universal` or `splice_sounds` |
| 13 | Forbid generative-AI-origin content |

## Evidence record layout

The 28-field evidence record is intentionally explicit and versioned. It carries the asset kind, decoded WAV container and encoding, sample rate, bit depth, channel count, frame count, sample peak, true peak and measurement method, DC offset, clipped-sample count, hash/metadata results, rights and provenance declarations, loop-grid/stem-alignment results, loudness mode, mono fold-down evidence, listening-review state and destination. The container is an explicit field and must equal `wav`.

Unknown or structurally invalid evidence fails closed. A true-peak estimate is not treated as a qualified measurement. Rights are accepted only when marked `original`, `licensed` or `public_domain` and both redistribution and derivative permissions are true.

## Decision semantics

- `READY_FOR_RELEASE`: mandatory technical, file-identity, rights, destination and human-review evidence passed.
- `HOLD_*`: evidence is incomplete or requires review; not publishable by default.
- `FAIL_*`: a hard requirement failed; export/package release is denied.

The function `delivery_release_decision(profile, evidence)` is deterministic and side-effect-free. A desktop/export adapter must consume its result and prevent a pack from entering the release path unless it is `READY_FOR_RELEASE`.

The module intentionally does not check a universal LUFS target. A separate broadcast-profile validator records the EBU R 128 -23 LUFS / -1 dBTP programme target and labels the scope as `full_programme_only`.

## Verification

The conformance fixture covers clean PCM24 delivery, estimated true-peak HOLD, clipping, rights rejection, missing listening approval, loop-grid failure, stem-alignment failure, Splice AI-origin rejection, and broadcast-profile scope. CI evaluates the same fixture in the Reaper reference runtime and bytecode VM.

A passing policy fixture proves only the policy's behavior on the supplied records. It does not prove that the native meter, WAV decoder, manifest producer or desktop export adapter are integrated. Those claims require VentuSample-side tests on real rendered files and platform builds.
