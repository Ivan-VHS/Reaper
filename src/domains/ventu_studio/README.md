# Ventu Studio contracts v1

Reaper owns only the shared admission and workflow policy in this directory.
VentuSample owns the audio graph, sample buffers, DSP, plug-in execution and
render/export implementation.

The executable contract provides three focused checks:

- **Quality advice:** validates a versioned measurement record and returns
  deterministic, read-only recommendations. It can suggest clipping review,
  DC removal, linked true-peak limiting, phase review, low-end masking review
  and transient review. It does not modify audio or claim a trained AI model.
- **VST3 admission:** reflects Ventu's current host boundary: operator trust,
  successful static binary audit, enabled Steinberg SDK host, one mono/stereo
  main input and output bus, Float32 processing and a bounded prepared block.
  It is not a plug-in loader or a substitute for Ventu's runtime checks.
- **Export admission:** permits offline PCM16, PCM24 and Float32 output while
  keeping external audio upload disabled and requiring an explicit true-peak
  ceiling and deterministic seed.

Run the conformance file with:

~~~sh
python -m reaper --check domains/ventu_studio/conformance.rpr
python -m reaper domains/ventu_studio/conformance.rpr
python -m reaper --engine vm domains/ventu_studio/conformance.rpr
~~~

Neural inference remains disabled in the current VentuSample contract. These
rules are advisory orchestration and validation, not neural inference, DAW
audio processing or a guarantee of subjective sound quality.
