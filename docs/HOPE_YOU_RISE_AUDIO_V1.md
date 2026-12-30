# HopeYouRise Game Audio Integration v1

HopeYouRise links \`hyr_audio\` alongside the existing \`hyr\` world/render library. Game-state code emits audio events through \`applications/hope_you_rise/audio_policy.rpr\`; the host initializes the C17 audio runtime and translates those events into \`hyr_audio_*\` calls.

## Runtime flow

1. Reaper policy maps game events (music start/stop, attack, impact, block, parry, fighter voice, UI, ambience and cinematic cues) to a cue, bus, priority, gain and pan.
2. The host resolves cue IDs to immutable PCM clips or to a stream object created for longer music.
3. \`hyr_audio_play\` submits a clip command. \`hyr_audio_play_stream\` claims a caller-owned stream ring. Commands are applied at the next render-block boundary.
4. \`hyr_audio_render_f32\` mixes the voices, applies bus gains and the selected platform profile, and writes interleaved stereo float32 frames.
5. The platform provider converts/submits those frames to its device stream.

## Ownership

- HopeYouRise / HYR: voice lifecycle, priority policy, mix, buses, PCM streaming consumption and profile DSP.
- Reaper: event-to-cue rules and content selection policy.
- VentuSample: offline composition, SFX authoring, sound design, pack metadata and PCM-ready exports.
- DAK/platform host: PCM decoding/resampling worker, audio-device lifecycle, real-time callback scheduling, output conversion and device-loss handling.

The game is fully usable offline. No network transport, remote audio service or server dependency is introduced.

## First integration example

\`\`\`c
HyrAudio audio;
HyrAudioProfile profile;
uint64_t music_id;

if (hyr_audio_init(&audio, (HyrAudioConfig){48000u, 256u}) != HYR_AUDIO_OK) {
    return ENGINE_AUDIO_INIT_FAILED;
}
if (hyr_audio_profile_preset(HYR_AUDIO_PROFILE_MODERN, 48000u, &profile) != HYR_AUDIO_OK ||
    hyr_audio_set_profile(&audio, profile) != HYR_AUDIO_OK) {
    return ENGINE_AUDIO_PROFILE_FAILED;
}

/* music_pcm is decoded/prepared by the asset worker and stays immutable. */
HyrAudioPlayDesc music = {
    .clip = {music_pcm, music_frames, 48000u, 2u, HYR_AUDIO_PCM_F32, 0u},
    .pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16,
    .gain = 0.85f,
    .pan = 0.0f,
    .bus = HYR_AUDIO_BUS_MUSIC,
    .priority = 200u,
    .loop = 1u
};
if (hyr_audio_play(&audio, music, &music_id) != HYR_AUDIO_OK) {
    return ENGINE_AUDIO_QUEUE_FULL;
}

/* In the host-owned device callback: */
/* hyr_audio_render_f32(&audio, interleaved_stereo_f32, frames); */
\`\`\`

This example demonstrates the contract; it does not claim that a native hardware device provider or an asset decoder is included in HYR.
