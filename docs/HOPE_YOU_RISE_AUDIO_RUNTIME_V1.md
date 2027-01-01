# HopeYouRise gameplay sound-cue contract v1

**Policy module:** `applications/hope_you_rise/audio_policy.rpr`  
**Game runtime:** HYR (C17 deterministic simulation and presentation)  
**Audio module owner:** VentuSample  
**Physical device owner:** Duck  
**Game mode:** deterministic local/offline simulation; sound presentation never modifies combat state.

## Contract split

HopeYouRise emits versioned gameplay sound-cue intents. Reaper validates cue identity, event ordering, bounds and host capability admission. HYR does not load audio devices, decode PCM, render samples, own a DSP callback or mix audio. VentuSample owns audio authoring, rendering and processing modules; Duck owns physical audio-device lifecycle and trusted host I/O.

## Cue categories

| Category | Intended content |
|---|---|
| `music` | Main theme, stage loop, round intros and results |
| `sfx` | Hits, blocks, dashes, jumps, weapons and impact cues |
| `voice` | Fighter shouts, reactions and announcer cues |
| `ambience` | Stage beds, crowds, wind and environmental loops |
| `ui` | Menus, selection, confirmation and navigation |

The categories are metadata labels only. They are not mixer buses and do not implement gain, filters, compression, delay, reverb or device routing in HopeYouRise.

## Event flow

1. Combat/presentation code emits a cue intent associated with a deterministic event and simulation tick.
2. Reaper validates shape, ownership, monotonic sequence and declared host capability.
3. The host resolves an opaque cue key to an approved VentuSample-owned artifact.
4. VentuSample/approved host integration performs audio processing and playback through Duck's explicit device boundary.
5. Audio errors are recorded as presentation diagnostics and never change simulation state.

## Operational limits

This is a cue-intent and ownership contract, not an audio engine. It does not ship a PCM mixer, decoder, sample importer, stream manager, platform callback, audio driver or hardware-latency proof. These capabilities must be implemented and qualified in VentuSample and Duck, respectively.
