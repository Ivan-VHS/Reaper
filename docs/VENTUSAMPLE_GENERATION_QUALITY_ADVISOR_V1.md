# VentuSample generation quality advisor v1

**Owner:** Reaper policy and orchestration  
**Audio authority:** VentuSample  
**Execution:** deterministic, local and offline  
**Status:** source-level Reaper policy with a conformance fixture; no trained model or DSP backend is claimed.

## Purpose

The advisor turns a completed Ventu analysis into a reproducible review decision. It combines existing Ventu measurements rather than copying or reimplementing audio algorithms:

- SoundCompletionAnalysis.truePeakDbtp — estimated inter-sample peak;
- AudioDiagnostics.rms, crestDb, dcOffset and clippedSamples;
- StereoPhaseReport.phaseRisk;
- SoundBandMetrics.lowSideToMidRatio, lowToMidDb and highToMidDb;
- source sample rate, channel count, frame count and silence state.

The host projects those facts into the versioned ventusample.audio-quality-receipt.v1 record. The Reaper module validates the record and a selected target, builds ten transparent findings and calculates a weighted diagnostic-readiness index.

## Flag order

1. True peak above the selected ceiling.
2. Clipped sample count above the profile allowance.
3. DC offset outside the allowed magnitude.
4. Stereo phase risk reported by Ventu.
5. Excess low-frequency side energy.
6. Low-to-mid energy above the target.
7. High-frequency detail below the target.
8. Crest factor below the target minimum.
9. Crest factor above the target maximum.
10. Silent material.

The readiness index starts at 100 and applies fixed penalties to those ten findings. It is a triage aid for repeatable review, **not** a psychoacoustic score, loudness target, genre verdict or guarantee of subjective quality. The advisor never silently changes audio, normalizes a signal, widens stereo or inserts a plug-in.

## Feedback-driven generation

A feedback receipt binds an explicit rating and accepted/rejected decision to the generation profile, seed, variation and source fingerprint. It is accepted only in offline_worker scope and after explicit user confirmation. Positive feedback retains the selected variation; negative feedback proposes the next deterministic variation within a bounded range.

The source module does not persist feedback, train model weights or change a user's settings. A Ventu host may store the returned receipt locally through its existing project/preset workflow. No inferred mood, hidden telemetry, remote model, credit service or network fallback is permitted.

## Execution boundary

Generation and analysis run in bounded offline workers. The module rejects audio-callback scope, remote-model requests, network access and credit-consuming requests. It only evaluates numeric metadata and returns a decision record; it does not load audio, open devices, load VST/VST3 binaries or access files.

## Verification

Run the Reaper conformance fixture with the repository's standard Reaper source runner:

~~~sh
python -m reaper tests/ventu_generation_quality_advisor.rpr
~~~

The fixture covers valid and invalid profiles, channel bounds, deterministic score calculation, remote/network rejection, callback isolation and explicit feedback admission.
