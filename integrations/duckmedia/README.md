# Reaper integration

`duckmedia_runtime.rpr` is a declarative validation/dispatch contract. It does not reimplement decode, encode, audio callbacks or device handling in Reaper. The minimum DuckMedia runtime is 0.1.1; a future native FFI binding may call the installed C ABI only when the host grants `media.*` capabilities.

The boundary includes strict container validation and monotonic clock-source updates, while keeping audio generation/DSP ownership with VentuSample and system playback/codec ownership with Duck.
