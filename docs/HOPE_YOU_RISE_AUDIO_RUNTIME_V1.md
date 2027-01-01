# Retired: HopeYouRise audio runtime v1

The previous game-owned mixer/DSP runtime is retired. VentuSample is now the only audio production and DSP owner in the portfolio.

The current platform integration is documented in [HYR PCM output boundary v2](HYR_AUDIO_INTEGRATION_V1.md). DAK accepts immutable prepared PCM and performs bounded output-format conversion and stream lifecycle handling only. It does not decode, resample, mix or apply effects.
