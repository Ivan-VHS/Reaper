# Potreby voice-event handoff contract

This contract describes the boundary between a game's presentation events and an application-owned voice renderer. It does not add playback, DSP or an audio device service to Reaper's language runtime. Potreby owns its small host adapter; VentuSample remains the portfolio's audio-authoring and offline-DSP workstream.

## Event payload

Each request carries a monotonic source event sequence, a stable cue kind, an actor slot, a content-bank key and the match/ruleset context needed for diagnostics. The consumer may drop stale, muted, rate-limited or unsupported requests. It must never feed a result back into combat state.

## Required invariants

1. Event sequence is copied from the authoritative simulation event; it is not generated from render-frame time.
2. Cue routing is presentation-only and cannot read or advance combat RNG.
3. The application owns voice-profile selection; no profile is inferred from character names.
4. Stereo placement is explicitly centre_dual_mono for the Potreby pack.
5. Missing resources and unavailable output providers fail silent.
6. The cue consumer may coalesce or drop requests; it may not stall a deterministic tick.

## Canonical cue IDs

impact, counter, guard_break, signature, ultimate, victory, defeat.

This document is an interoperability contract only. It does not claim that Reaper emits audio or provides a playback backend.
