# Reaper — VentuSample Industry Delivery Assurance 2026

**Policy plane:** `integrations/ventu_release_admission_2026.rpr`  
**Native ABI:** `include/reaper/ventu_delivery.h`  
**Native implementation:** `src/ventu_delivery.c` (C17)  
**Tests:** `tests/test_ventu_delivery.c`, `tests/ventu_release_admission_2026.rpr`  
**Schemas:** `schemas/ventu.delivery-profile.v1.schema.json`, `schemas/reaper.ventu-native-delivery-report.v1.schema.json`, `schemas/ventusample.quality-receipt.v1.schema.json`

## Purpose and ownership

This is the Reaper implementation of the policy, evidence validation and release-admission side of IDA-26. It deliberately does not create another audio engine.

- **VentuSample** owns rendering, DSP, re-opening and decoding its exported WAV, PCM measurements, the true-peak meter implementation and calculation of per-file SHA-256.
- **Reaper C17** validates the returned native evidence, independently recomputes SHA-256 when the host supplies the re-opened byte buffer, verifies the true-peak meter attestation, checks manifest and pack invariants, and writes the deterministic receipt JSON payload.
- **Reaper .rpr policy** validates the fixed-size policy envelope and returns an explicit admission token.
- **The desktop/export host** owns file opening, writing, replacement policy, receipt persistence and receipt read-back. It must call the C17 verifier and the Reaper admission policy before publishing a pack.
- **The human reviewer** auditions sound quality, loop seams, stem balance and pack coherence. Technical measurements cannot certify artistic readiness.

This preserves the existing domain rule in `docs/AUDIO_DOMAIN_OWNERSHIP.md`: general offline audio authoring and DSP stay in VentuSample; Reaper owns policy and orchestration.

## Native C17 API

The public header exposes a bounded, allocation-independent report surface:

- `reaper_ventu_valid_relative_path` rejects absolute paths, drive prefixes, empty path segments, dot segments and parent traversal.
- `reaper_ventu_valid_sha256` and `reaper_ventu_sha256_buffer_matches` validate digest shape and recompute SHA-256 for a byte buffer using the existing Reaper SHA-256 primitive.
- `reaper_ventu_qualify_true_peak` checks a meter attestation against the current ITU-R BS.1770-6 Annex 2 profile and EBU Tech 3341 minimum test cases.
- `reaper_ventu_calculate_loop_frames` calculates the expected number of frames from sample rate, tempo, time signature and bar count, with integer overflow checks.
- `reaper_ventu_validate_pack` checks manifest read-back, manifest digest, unique asset IDs/paths, contained paths, per-file read-back metadata, size/frame agreement, file hashes, sample format, signal limits, source rights, destination restrictions, loop-grid and stem-bundle invariants.
- `reaper_ventu_write_receipt_json` writes a deterministic, caller-buffer-owned JSON receipt. It does not write to disk.
- `reaper_ventu_build_policy_evidence` aggregates the native report and host attestations into the typed envelope consumed by the Reaper policy.

All output and asset counts are bounded. The host owns the original byte buffers and filesystem access. For a large WAV, it should stream the reopened bytes through `reaper_sha256_init/update/final` rather than allocate a second whole-file buffer.

## True-peak qualification: ITU-R BS.1770-6

The current standard revision is **ITU-R BS.1770-6**, approved in December 2026. Reaper requires the adapter's meter evidence to declare:

- `standard_id = "ITU-R BS.1770-6 Annex 2"`;
- a versioned meter build identifier;
- four-phase FIR interpolation;
- oversampling ratio of at least 4×;
- an effective oversampled rate of at least 192 kHz;
- all nine applicable minimum test cases from EBU Tech 3341 v4, cases 15–23;
- minimum error not below -0.4 dB and maximum error not above +0.2 dB;
- evidence that the exact current meter build passed those vectors.

Consequences for the project's supported sample-rate set:

| Source rate | Minimum oversampling accepted by this profile | Meter rate |
|---:|---:|---:|
| 44.1 kHz | 5× | 220.5 kHz |
| 48 kHz | 4× | 192 kHz |
| 88.2 kHz | 4× | 352.8 kHz |
| 96 kHz | 4× | 384 kHz |

This is an intentionally conservative project qualification rule: the meter rate cannot fall below 192 kHz. Reaper validates an attestation; it does not claim to execute the meter or analyze the PCM samples. A meter which only reports an estimated inter-sample peak, without the qualification evidence above, yields HOLD and cannot authorize commercial release.

References: [ITU-R BS.1770-6](https://www.itu.int/rec/R-REC-BS.1770-6-202512-I/en) and [EBU Tech 3341](https://tech.ebu.ch/publications/tech3341).

## Manifest and SHA-256 validation

Pack and asset records are checked separately:

1. Re-open the manifest after export and validate its schema.
2. Re-open every WAV through the VentuSample host adapter.
3. Compare the manifest's byte size, frame count, sample rate, channel count and bit depth with the decoded file.
4. Compare the manifest SHA-256 with a digest computed from the actual reopened file bytes.
5. Reject duplicate asset IDs, duplicate paths, absolute paths, `..` traversal and paths outside the selected pack root.
6. Require a consistent render ID and project seed across the pack.

The current Reaper C17 API can independently recompute a digest from a supplied byte buffer. It does not open a path or follow symlinks: the trusted host must resolve a file inside the pack root, open it safely, read it, and provide the resulting evidence. A caller must not use a manifest-supplied digest as proof of the actual file's contents.

## Loop and stem conformance

**Loops:** the profile binds tempo, time-signature numerator/denominator and bar count. Expected frame count is calculated from those values and the actual sample rate. A tolerance of one frame is allowed for integer rounding. Metadata must be verified; listening to the loop seam remains a separate human review.

**Stem bundles:** every stem must share sample rate, channel count, bit depth, encoding, exact frame count, start frame, render ID and project seed. Relative stem balance must be preserved; independent per-stem loudness normalization is not accepted as a default delivery operation.

## Evidence Receipt

`reaper_ventu_write_receipt_json` emits `ventusample.quality-receipt.v1` with:

- selected 2026 standard and profile;
- pack identity, seed, render ID and manifest SHA-256;
- application, renderer, resampler and policy versions;
- human reviewer ID and UTC timestamp;
- per-asset SHA-256, file size, frame count, duration, format, sample peak, RMS, integrated LUFS where meaningful, true peak, meter build, oversampling rate, EBU test result, DC offset and clipping count;
- rights, provenance, loop metadata and stem alignment fields;
- stable issue codes and asset indexes;
- explicit `receipt_signature = null` and `signature_status = "unsigned_not_implemented"`.

The receipt is intentionally **not described as signed**. The C17 function writes a JSON payload into a caller-owned buffer. The host must persist it as `ventusample_quality_receipt.json`, reopen it, validate the schema and then set the corresponding host-attestation flags. Signing and independent signature verification are a later security milestone.

## Reaper release admission envelope

The fixed 16-field array consumed by `delivery_release_decision(profile, report)` is:

| Index | Field | Meaning |
|---:|---|---|
| 0 | schema | `reaper.ventu-native-delivery-report.v1` |
| 1 | version | `1` |
| 2 | result | `PASS`, `HOLD` or `FAIL` |
| 3 | assets_checked | Checked asset count |
| 4 | error_count | Hard failures |
| 5 | hold_count | Incomplete evidence/review count |
| 6 | wav_readback_complete | Every exported WAV was reopened |
| 7 | manifest_sha256_valid | Reopened manifest hash and schema validated |
| 8 | all_asset_sha256_valid | Every file hash matches actual bytes |
| 9 | all_true_peak_qualified | All meters pass the versioned qualification |
| 10 | format_and_metadata_match | Reopened format matches the profile/manifest |
| 11 | kind_specific_structure_valid | Loop grid or stem bundle invariants pass |
| 12 | rights_and_destination_valid | Redistribution rights and destination rules pass |
| 13 | human_review_complete | Required audition approval recorded |
| 14 | receipt_persisted | Host saved the receipt |
| 15 | receipt_readback_valid | Host reopened and schema-validated the receipt |

The C17 `ReaperVentuPolicyEvidence` struct has the same fields after the schema/version prefix. The host adapter serializes it into this 16-field contract. The policy fails closed: only `READY_FOR_RELEASE` produces `["ADMIT_EXPORT", "evidence-complete"]`. Every other state produces `["BLOCK_EXPORT", reason]`.

The actual Desktop Export callback is a host integration point; this repository increment supplies the native verifier, adapter evidence struct and Reaper admission contract. Until the VentuSample Desktop Export host calls them and blocks file publication on the returned token, do not claim that the graphical export button is already physically wired to this policy.

## Verification

Run from the Reaper repository root:

```sh
python -m pip install "jsonschema>=4.23,<5"
python -m unittest discover -s tests -p 'test_ventu_delivery_schemas.py' -v
cmake -S . -B build -DREAPER_BUILD_TESTS=ON -DREAPER_BUILD_FUZZERS=OFF
cmake --build build --target reaper-ventu-delivery-tests --parallel 2
ctest --test-dir build --output-on-failure -R '^native-ventusample-delivery-assurance-v1$'
python -m reaper --check integrations/ventu_release_admission_2026.rpr
python -m reaper tests/ventu_release_admission_2026.rpr
python -m reaper --engine vm tests/ventu_release_admission_2026.rpr
```

GitHub Actions repeats the native C17 tests, all three JSON Schema meta-validation and fixtures, and both Reaper execution engines. A green policy fixture verifies policy behavior on synthetic records; it is not a measurement of a production WAV file. Actual meter qualification requires the VentuSample implementation to run the EBU vectors and emit attestation for that exact meter build.
