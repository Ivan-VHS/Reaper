# Reaper Game Sound-Cue Policy v1

**Owner:** Reaper (game-event semantics and cue admission)  
**Creative production and DSP:** VentuSample  
**Platform PCM output:** DAK user space  
**Engine dependency:** none; HYR does not process audio

## Scope

This module validates deterministic game sound-cue intent only. It is not an audio device, decoder, mixer, DSP engine or asset store. Combat and presentation policies may emit a bounded cue record after a game event has been committed. Sound output remains independent from simulation state.

A missing asset, rejected cue, stale output generation or unavailable device degrades to silence. It must not modify hit resolution, stamina, match timing, state digests or replay records.

## Cue tuple

The normalized cue is:

```text
[schema, sequence, tick_index, asset_id, entity_index, entity_generation,
 volume_permille, pan_permille, priority, bus_id, loop]
```

The host revalidates every field and asset identity. An accepted cue is not a capability and does not grant file, device or process access.

## PCM path

1. Reaper validates event order and cue bounds.
2. The host resolves an opaque asset identity to immutable PCM exported by VentuSample.
3. DAK's PCM-output bridge streams the prepared source into the already-negotiated output format.
4. The bridge performs float32/S16 format conversion only. It does not mix, resample, decode or apply effects.

Device negotiation, callback scheduling and recovery belong to the DAK platform provider. VentuSample remains the only audio production/DSP owner.
