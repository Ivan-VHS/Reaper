# Retired: HopeYouRise audio runtime v1

The former HYR-owned mixer/DSP implementation is retired and is not part of the supported HopeYouRise engine build. It was removed so that audio production and DSP have one canonical owner: VentuSample.

Use [HYR PCM output boundary v2](./HYR_AUDIO_INTEGRATION_V1.md) for the current ownership contract. The supported DAK bridge accepts immutable PCM and performs only bounded output-format conversion and stream lifecycle handling. It does not mix, resample, decode or apply effects.
