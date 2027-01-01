# HopeYouRise audio boundary v1

**Product:** HopeYouRise  
**Gameplay policy:** Reaper `audio_policy.rpr`  
**Audio authoring/rendering/processing:** VentuSample  
**Physical device and process lifecycle:** Duck host services

## Contract split

HopeYouRise emits a bounded, versioned sound-cue intent containing a gameplay event identity, cue/asset key, bounded gain/pan metadata and simulation tick. Reaper validates cue shape, ownership, ordering and the rule that audio failures never affect combat state.

HopeYouRise and HYR do not contain or package an audio mixer, DSP graph, PCM decoder, stream ring, sample-rate converter, audio callback or device driver. Audio creation, offline rendering, processing, sample-pack management and supported playback-engine modules remain in VentuSample. Duck supplies the platform device lifecycle and any explicitly qualified host adapter.

## Required behavior

- Cue production is deterministic with respect to the identified simulation event.
- Dropped, delayed, unavailable or rejected cues never roll back, pause or mutate a simulation tick.
- The game passes asset keys and bounded metadata, not raw device handles or ambient filesystem paths.
- Audio execution is an explicit host capability; no device access is implied by a Reaper policy.
- Audio modules are not part of the HYR CMake target, installed headers or game-runtime package.

## Qualification boundary

This document defines the game-to-audio ownership contract. It does not claim a Duck hardware provider, low-latency device callback, codec support or physical latency qualification. Those require a separately tested Duck host integration and VentuSample audio artifacts.
