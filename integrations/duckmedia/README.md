# Reaper integration

`duckmedia_runtime.rpr` is a declarative validation/dispatch contract. It does not reimplement decode, encode, audio callbacks, or device handling in Reaper. A future native FFI binding may call the installed DuckMedia C ABI only when the host grants `media.*` capabilities.

This preserves `docs/AUDIO_DOMAIN_OWNERSHIP.md`: Reaper remains the language/toolchain; VentuSample keeps creative audio generation and DSP ownership; Duck owns system playback and the codec stack.
