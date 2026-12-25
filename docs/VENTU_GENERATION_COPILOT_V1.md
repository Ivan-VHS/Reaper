# VentuSample Generation Copilot v1

**Owner:** Reaper (composition policy, local neural model and feedback training)  
**Audio owner:** VentuSample (generation, sample buffers, DSP, render and export)  
**Execution:** deterministic local inference and bounded offline training only

## What this adds

- A typed preflight request matching the current Ventu generator limits: BPM 60–190, 1–16 bars, 1–32 variations, swing 50–68%, density/grit/saturation/stereo 0–100, supported sample rates, filter constraints and a 32-bit deterministic seed.
- A reproducible Harlem Dip-Trap / Neo-Dipset starter request at 93 BPM, 58% swing, 48 kHz, four bars and eight variations.
- A six-value quality review adapter for Ventu measurements: sample peak, estimated true peak, crest factor, stereo correlation, low-end side-to-mid ratio and high-to-mid balance.
- A small Reaper neural network that predicts five normalized finishing controls from five normalized measurement features. The model uses the existing Reaper neural runtime rather than an invented AI API.
- A bounded feedback-training entry point. The user supplies pairs of normalized measurement features and preferred finishing controls; at most 32 samples and 16 epochs are admitted, with a 512-step model budget.

## Model boundaries

Input feature order is: low-end side risk, normalized crest factor, normalized stereo correlation, high-frequency balance, and normalized true-peak risk. Output order is: low-end centering, transient punch, warmth, stereo width and de-harshing. Feature and control values are normalized to 0..1. The feature normalization step belongs to the Ventu diagnostics adapter and must use a versioned unit mapping; raw LUFS, dBTP or correlation values must not be passed as normalized features.

The initial weights are conservative starting values, not a trained commercial model. The two-sample training data in the regression fixture is synthetic and exists only to exercise the update path. Useful personalization requires user-labelled examples from reviewed renders. The trained model is returned to the caller; this v1 source does not persist model weights or silently rewrite presets.

The assistant never processes audio samples. It does not run inside the realtime callback, write files, upload audio, call external services, or change source code. All generated suggestions remain reviewable. VentuSample validates the final request again in its native generator before rendering.

## Existing audio engine capabilities used

VentuSample already owns the 332-module unified Quantum / Audio Suite / Live Humanizer catalogue, .vas offline processor chains, multitrack DAW graph, live transport/device adapters, optional VST3 effect host, Sound Completion analysis/planning, Living Audio Enhancement, deterministic generation, mastering and PCM export. This Reaper module supplies policy and learning assistance; it does not duplicate those DSP implementations.

## Current DAW/VST3 gaps remain explicit

The current optional VST3 adapter hosts mono/stereo Float32 audio effects after an explicit user load. VST3 instruments/MIDI event buses, sidechain and multi-bus layouts, vendor editor embedding, persistent plug-in state/presets, automatic plug-in delay compensation and broad third-party qualification are not claimed by this module. Neural inference and training are offline and are not a realtime instrument or audio plug-in.
