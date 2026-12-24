# Reaper Game Audio Policy v1

**Contract:** `reaper.game-audio-cue/v1`  
**Owner:** Reaper (event semantics and admission policy)  
**Native runtime:** DAK user-space game-audio mixer  
**Creative production:** VentuSample  
**Status:** source contract and conformance fixture added; runtime/CI evidence pending

## Scope

This module is the game-domain audio director, not an audio device or DSP engine. Reaper owns cue validation, deterministic event order, priority classes, bus selection and ducking policy. DAK owns PCM clip registration, bounded voice mixing and host audio-output adapters. Potreby and the other games own their sound assets and decide when gameplay events occur. VentuSample remains the separate creative production and DSP workstation.

The cue path is deliberately outside combat-state mutation. Missing clips, a full audio queue or an unavailable output device must degrade to silence; they must never change hit resolution, stamina, match timing, state digests or replay records. This design is for offline games and does not add networking or matchmaking.

## Cue tuple

The normalized cue is:

```text
[schema, sequence, tick_index, asset_id, entity_index, entity_generation,
 volume_permille, pan_permille, priority, bus_id, loop]
```

| Field | Contract |
|---|---|
| schema | `reaper.game-audio-cue/v1` |
| sequence | Strictly increasing positive integer |
| tick_index | Nondecreasing game tick, within the safe integer range |
| asset_id | Positive host-registered asset identity |
| entity_index / generation | Valid generation-qualified entity, or `4294967295 / 0` for a global cue |
| volume_permille | 0–1000 |
| pan_permille | -1000–1000 |
| priority | 0–255; higher values may preempt lower-priority voices |
| bus_id | 0 music, 1 ambience, 2 combat, 3 UI |
| loop | 0 or 1 |

The host must revalidate every field and resource identity. An accepted Reaper cue is not a capability and does not grant file, device or process access.

## Event policy

| Event class | Priority | Bus | Default gain | Music duck | Ambience duck |
|---|---:|---|---:|---:|---:|
| music | 10 | music | 1000 | 1000 | 1000 |
| ambience | 20 | ambience | 850 | 1000 | 1000 |
| attack | 70 | combat | 820 | 820 | 950 |
| ui | 120 | UI | 850 | 1000 | 1000 |
| block | 130 | combat | 900 | 680 | 850 |
| damage | 180 | combat | 1000 | 420 | 700 |
| ko | 240 | combat | 1000 | 250 | 500 |

The batch validator enforces a bounded batch size, strictly increasing sequence values and nondecreasing tick indices. Cue order is independent from combat frame-resolution order after the cue is emitted.

## Native runtime contract

The DAK mixer uses immutable caller-owned PCM16 clips at one configured sample rate, a single-producer/single-consumer bounded command queue, fixed voice capacity, priority-based voice stealing, bus gains, stereo output, saturating mix accumulation and an allocation-free render callback. The callback does not decode files, allocate memory, lock a mutex or perform device I/O. A host adapter owns the device stream and must stop it before destroying the engine.

Unsupported codecs/sample rates are decoded or converted before registration. The mixer does not resample or decode MP3/FLAC/WAV containers. The game host is responsible for asset loading and output-device lifecycle.

## Verification

Run the conformance fixture with the installed Reaper runtime:

```sh
python -m reaper tests/game_audio_core.rpr
```

The fixture covers global/entity cues, cue bounds, unknown schema rejection, ordered batches, sequence/tick regression, event priorities, duck profiles and normalized cue construction. The DAK native tests separately cover PCM mixing, pan, bus gain, voice stealing, looping, stop, sequence ordering and bounded queue behaviour.
