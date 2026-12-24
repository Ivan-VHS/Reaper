# HopeYouRise Audio Runtime v1

**Policy module:** `applications/hope_you_rise/audio_policy.rpr`  
**Native mixer owner:** DAK user-space `dak_game_audio` C17 library  
**Policy owner:** Reaper  
**Device mechanism owner:** trusted DAK host / Pytyliki provider  
**Game mode:** deterministic local/offline simulation; audio presentation does not modify combat state.

## Contract split

HopeYouRise and Reaper describe what should be heard. They validate scenes, platform profiles, five bus assignments, asset handles, command ordering, gameplay cue metadata and the `audio.stream.submit` host capability. Reaper does not load audio devices, own a DSP callback, decode assets or render samples. The DAK mixer executes admitted commands against decoded PCM data in user space. The qualified host provider owns device lifecycle and physical PCM transport.

## Audio buses

| Bus | Intended content |
|---|---|
| `music` | Main theme, stage loop, round intros and results |
| `sfx` | Hits, blocks, dashes, jumps, weapon and impact cues |
| `voice` | Fighter shouts, reactions and announcer cues |
| `ambience` | Stage beds, crowds, wind and environmental loops |
| `ui` | Menus, selection, confirmation and navigation |

Bus parameters are bounded and validated by Reaper before host admission, then validated again by DAK: gain, low/high-pass, saturation, compressor threshold/ratio, delay, feedback, delay wet, reverb wet and reverb decay. The sum of delay and reverb wet values may not exceed 100%.

## Platform profiles

| Profile ID | Emulation target | Rate | Layout | Effective depth |
|---:|---|---:|---|---:|
| 1 | Arcade 8-bit | 22.05 kHz | Mono | 8-bit |
| 2 | Handheld | 32 kHz | Stereo | 16-bit |
| 3 | Disc-era console | 32 kHz | Stereo | 16-bit |
| 4 | CD-era console | 44.1 kHz | Stereo | 16-bit |
| 5 | Early 3D console/PC | 48 kHz | Stereo | 16-bit |
| 6 | Modern console | 48 kHz | 5.1 | 24-bit |
| 7 | Modern PC | 96 kHz | Stereo | 24-bit |
| 8 | Studio/native | 96 kHz | Stereo | 32-bit float |

These are deliberate output-render profiles, not claims that a particular historical machine used exactly this configuration. The physical stream must still be negotiated and converted by the host.

## Event flow

1. Combat/presentation code emits a versioned cue intent with world/entity identity, asset handle, volume, pan, loop flag and bus.
2. Reaper checks bounds, monotonic command sequence, scene profile and capability admission.
3. The trusted host resolves the opaque asset handle to a retained, immutable decoded PCM clip.
4. DAK's fixed voice pool mixes music, SFX and other buses on the audio callback.
5. The callback submits interleaved float PCM to the trusted device provider.

Audio playback, mix automation and profile effects are presentation-only. A failed audio command never rewinds, skips or mutates a simulation tick.

## Operational limits

This v1 delivers the versioned Reaper policy and DAK real-time PCM mixer core. It does not ship an HDA/AC'97/USB Audio driver, OS-specific audio stream provider, automatic codec decoder, music-file importer, asset streaming/cache manager, or target-specific latency proof. Those are distinct release gates and must be qualified per host/driver.
