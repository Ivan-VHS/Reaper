# VentuSample Generation & Quality Assistant v1

**Policy and local model owner:** Reaper  
**Audio algorithms and rendering owner:** VentuSample  
**Measurement interop:** VentuSample diagnostics/mastering plus the versioned Pytyliki EBU R128 report  
**Execution:** bounded, local reference-runtime work; never an audio callback

## What is implemented

### 1. Local style-to-controls advisor

The module at federation/ventusample/generation_assistant_v1.rpr uses the existing stdlib/neural_systems.rpr dense-network runtime. It accepts five normalized genre coordinates:

1. Tempo normalized from 60–190 BPM.
2. Swing.
3. Energy.
4. Brightness.
5. Sample affinity.

It returns five normalized starting-point controls: density, grit, saturation, stereo width and transient punch. The seed model is deterministic and is trained from eight explicit, curated fixture examples in a fixed 64-epoch / 512-update budget. The model is deliberately small: this is a local parameter adviser, not a neural audio generator, source separator, text-to-music model or claim of trained production-grade musical intelligence.

All suggestions carry human_review_required. They are not sent directly into the DSP engine. A caller may apply chosen values to VentuSample's existing generator and Ventu Audio Script workflow after review.

### 2. Human-reviewed self-improvement

generation_learn_from_feedback(...) performs one bounded training step only when the caller explicitly sets human_approved = true. It accepts normalized genre features and the five controls selected by the reviewer. The updated model is returned to the caller in memory. Persistence is deliberately explicit; there is no hidden file write, external upload, background training, or audio mutation.

This is feedback-based adaptation over the caller-provided model, not autonomous online learning.

### 3. Audio quality advisor

The module at federation/ventusample/audio_quality_advisor_v1.rpr consumes a versioned summary that can be assembled from the existing VentuSample measurement APIs:

- Sample peak and clipped-sample count from analyzeAudio / assessAudioQuality.
- Crest factor, DC offset and stereo correlation from AudioDiagnostics.
- True peak from MasteringReport.
- Integrated loudness from the Pytyliki EBU R128 report validated by stdlib/audio_loudness.rpr.

The advisor checks the chosen delivery policy for sample peak, clipping, DC offset, true-peak ceiling, user-selected crest range and minimum stereo correlation. An LUFS gain estimate is capped to the currently measured true-peak headroom and always marked ADVISORY_ONLY_RENDER_AGAIN_AND_REMEASURE.

The advisor never reads a sample buffer, applies gain, inserts a limiter, changes stereo width, edits a project or writes an export. A new render must be measured again; the estimate is not a guarantee that the next render will meet its ceiling.

## How this joins the existing VentuSample audio path

The existing audio chain remains the single owner of audio processing:

~~~text
generator → Quantum / Audio Suite / Humanizer rack
          → optional stochastic route
          → optional Living Audio Enhancer
          → optional mastering
          → diagnostics / loudness / stereo-phase report
          → export
~~~

VentuSample already contains 133 Quantum modules, 66 Audio Suite processors and 133 Humanizer modules. The advisor proposes normalized settings; VentuSample retains all audio-domain execution. The existing .vas language remains the deterministic offline DSP-chain surface.

The optional VST3 host is a separate, user-enabled build requiring the official local Steinberg SDK. Its current v1 surface is an effect host for Float32 mono/stereo blocks. It does not imply instrument/MIDI hosting, plugin state recall, editor embedding, multi-bus processing or automatic PDC.

## Language and repository boundaries

- Reaper .rpr: genre-to-control suggestions, local training admission, quality policy and cross-project contracts.
- VentuSample .vas and its preserved audio engine: audio-domain chain and rendering.
- Pytyliki: existing bounded native-mechanism and EBU R128 interchange contracts. The current Pytyliki function-first .ptl frontend is a parser/type/effect checker; it does not yet emit or execute native code, so this change does not pretend it is a new DSP backend.
- OPlague / OPL / OPLAG: read-only device and package evidence. They do not load VST3 modules or execute audio plugins and are not placed in the render path.

No new C++, C, Python product logic, plugin binary or audio runtime is introduced by this Reaper feature.

## Verification

Run from the Reaper repository root:

~~~sh
python -m reaper --check examples/ventusample/audio_assistant_v1.rpr
python -m reaper examples/ventusample/audio_assistant_v1.rpr
python -m reaper --engine vm examples/ventusample/audio_assistant_v1.rpr
~~~

The fixture covers deterministic suggestions, bounded controls, invalid genre input, explicit feedback approval, model update output, quality policy failures, loudness/true-peak headroom limiting and metadata mismatch rejection. It uses synthetic metrics; it does not certify a real audio file or replace listening tests.
