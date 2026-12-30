# VentuSample Delivery Assurance Contract v1

**Owner:** Reaper policy and orchestration.  
**Native evidence owner:** VentuSample.  
**Contract:** federation/ventusample/delivery_assurance_v1.rpr.  
**Conformance:** tests/ventusample_delivery_assurance_v1.rpr.

## Responsibility boundary

VentuSample opens the physical pack files, probes RIFF/WAVE structure, checks actual byte counts and SHA-256 values, decodes PCM, measures signal quality and writes the deterministic delivery receipt.

Reaper does not open WAV files, decode audio, run DSP, modify samples, calculate hashes or create export artifacts. It validates the structured receipt and decides whether the receipt matches the pinned release profile. This keeps the language policy layer independent from VentuSample's native audio implementation.

## Receipt contract

Schema: ventusample.delivery-assurance.v1.  
Profile: ventusample.production-sample-pack.2026.

The contract requires the complete eight-field receipt envelope, pack identity, the full 23-field effective policy snapshot, one or more asset records, explicit rights evidence, and clear findings. Audio assets must provide PCM24 WAV metadata and a converged, passing signal-quality record. Every asset must have a non-empty SHA-256-shaped digest, a safe local relative path and an explicit redistribution grant.

The Reaper policy is deliberately exact for this profile: supported sample rates are 44.1, 48, 88.2, 96, 176.4 and 192 kHz; channel count is mono or stereo; integer PCM24 is required; Float32 is rejected; and no integrated-LUFS target is imposed on isolated samples. Any profile change requires a new versioned policy identifier and corresponding fixture update.

## Admission result

- RPR-VS-1100 — receipt accepted for release admission.
- RPR-VS-1101 — receipt envelope invalid or incomplete.
- RPR-VS-1102 — receipt schema/profile mismatch.
- RPR-VS-1103 — effective policy differs from the pinned profile.
- RPR-VS-1104 — pack identity invalid.
- RPR-VS-1105 — native audit failed or contains a blocking finding.
- RPR-VS-1106 — asset count does not match.
- RPR-VS-1107 — an asset, rights record, digest or signal measurement is invalid.

A successful Reaper admission is not an external certification and does not prove artistic quality. It confirms that VentuSample's completed native audit receipt conforms to the named, versioned technical profile. Reaper validates the receipt contract; it does not reopen the WAV files or cryptographically sign the receipt. The native audit must therefore be rerun immediately before publication if any asset may have changed, and the distributed bytes must match the receipt's per-asset SHA-256 values.

## Verification

The conformance fixture runs on both Reaper's reference evaluator and bytecode VM. It covers a passing PCM24 receipt, rights rejection, blocking findings, incorrect policy and truncated/old schemas.
