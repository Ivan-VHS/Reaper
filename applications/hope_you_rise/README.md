# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- \`../../hyr/\` — independently buildable C17 world, render and game-audio runtimes.
- \`combat.rpr\` — versioned command, attack-profile and trusted-contact policy.
- \`presentation_policy.rpr\` — bounded sprite/animation presentation policy.
- \`audio_policy.rpr\` — versioned game audio event, cue, bus and platform-profile validation.
- Native C17 libraries \`reaper_hope_you_rise_combat\` and \`reaper_hope_you_rise_presentation\` provide tested policy and presentation adapters.
- \`../../hyr/include/hyr/audio.h\` and \`../../hyr/src/audio.c\` provide the optional \`hyr_audio\` mixer library.

The game audio module is separate from the fixed-step simulation. It exposes PCM clip playback, a caller-owned music stream ring, eight mix buses, priority voice allocation, smooth per-voice gain/fade controls, a master peak guard and runtime sonic profiles. VentuSample remains the offline authoring/content pipeline. DAK or another host owns physical audio-device operations, decoding workers, callback scheduling and output conversion.

The game remains fully playable offline. No network audio service or server dependency is introduced. No game application or engine code is executed inside the DAK kernel.
