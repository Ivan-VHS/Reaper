# Potreby soundtrack semantics v1

**Policy owner:** Reaper  
**Runtime selection and UI:** Potreby native host  
**Audio production, mastering and DSP:** VentuSample  
**Engine boundary:** HopeYouRise remains audio-agnostic  
**Platform output:** DAK user space

## Intent

This contract assigns a stable presentation theme to an active Potreby gameplay match by arena and campaign state. It explicitly excludes menu and transition screens. It does not schedule combat events, add a second simulation clock, or create an audio-processing subsystem in Reaper.

## Canonical routing

| State | Theme ID |
|---|---|
| Training match only | `sambo_arcade_fighting_anthem` |
| Factory Yard | `boss_stage_protocol` |
| Night Bridge, Tower Rooftop | `slavic_raijin` |
| Arcade Hall, Neon Dock | `sambo_arcade_fighting_anthem` |
| Harbor Crane | `boss_stage_protocol_2` |
| Underground Ring, 16-Bit Rooftop | `terminal_knockout` |
| Metro Depot — final Arcade node | `terminal_knockout_2` |

The selected arena theme stays stable through fighter selection, round planning, fight and result. Training mode keeps the SAMBO practice theme throughout the training flow. Versus mode does not take the Arcade campaign-finale branch.

## Determinism boundary

A theme selection is active-gameplay presentation metadata only. Missing assets, process failure, a muted setting or an unavailable output device must not change:

- the authoritative 60 Hz combat tick;
- plan validation, hit confirmation, damage or round state;
- replay inputs, sequence numbers, checksums or outcome;
- CPU planning or campaign progression.

Reaper may validate the theme ID and routing contract. It must not decode MP3, render PCM, create a mixer, open an audio device or spawn an operating-system process.

## Asset identity and release

The six runtime assets use normalized lowercase filenames and a SHA-256 manifest. The duplicate Terminal Knockout 2 upload is represented once. User-supplied MP3 files remain local-import assets until redistribution rights are independently cleared.