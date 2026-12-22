#include "hyr/audio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_presets(void) {
    HyrAudioProfile profile;
    assert(hyr_audio_profile_preset(HYR_AUDIO_PROFILE_HANDHELD_8BIT, 48000u, &profile) == HYR_AUDIO_OK);
    assert(profile.virtual_rate_hz == 11025u && profile.bit_depth == 8u && profile.channels == 1u);
    assert(hyr_audio_profile_preset(HYR_AUDIO_PROFILE_NEXTGEN, 48000u, &profile) == HYR_AUDIO_OK);
    assert(profile.virtual_rate_hz == 96000u && profile.lowpass_hz < 24000u);
    assert(hyr_audio_profile_preset((HyrAudioProfileId)99, 48000u, &profile) == HYR_AUDIO_INVALID);
}

static void test_playback_and_commands(void) {
    HyrAudio audio;
    HyrAudioConfig config = {48000u, 512u};
    HyrAudioPlayDesc desc;
    HyrAudioStats stats;
    float pcm[128];
    float output[512u * 2u];
    uint64_t request_id = 0u;
    for (size_t i = 0u; i < 128u; ++i) pcm[i] = 0.25f;
    assert(hyr_audio_init(&audio, config) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 128u, 48000u, 1u, HYR_AUDIO_PCM_F32, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 1.0f;
    desc.pan = 0.0f;
    desc.bus = HYR_AUDIO_BUS_SFX;
    desc.priority = 10u;
    assert(hyr_audio_play(&audio, desc, &request_id) == HYR_AUDIO_OK && request_id != 0u);
    assert(hyr_audio_render_f32(&audio, output, 128u) == HYR_AUDIO_OK);
    assert(output[0] > 0.15f && output[0] < 0.30f);
    hyr_audio_stats_read(&audio, &stats);
    assert(stats.rendered_frames == 128u && stats.active_voices == 0u);
    assert(hyr_audio_stop(&audio, request_id) == HYR_AUDIO_OK);
    assert(hyr_audio_pause(&audio, request_id, 0u) == HYR_AUDIO_OK);
    assert(hyr_audio_stop_all(&audio) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 64u) == HYR_AUDIO_OK);
    assert(hyr_audio_set_bus(&audio, HYR_AUDIO_BUS_MUSIC, 0.5f, 1u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 64u) == HYR_AUDIO_OK);
    assert(hyr_audio_set_bus(&audio, HYR_AUDIO_BUS_MUSIC, 1.0f, 0u) == HYR_AUDIO_OK);
}

static void test_loop_pause_stop_and_profile(void) {
    HyrAudio audio;
    HyrAudioProfile profile;
    HyrAudioPlayDesc desc;
    float pcm[16];
    float output[32u * 2u];
    uint64_t id;
    for (size_t i = 0u; i < 16u; ++i) pcm[i] = 0.4f;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 32u}) == HYR_AUDIO_OK);
    assert(hyr_audio_profile_preset(HYR_AUDIO_PROFILE_HANDHELD_8BIT, 48000u, &profile) == HYR_AUDIO_OK);
    assert(hyr_audio_set_profile(&audio, profile) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 16u, 48000u, 1u, HYR_AUDIO_PCM_F32, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 1.0f;
    desc.pan = 0.0f;
    desc.bus = HYR_AUDIO_BUS_MUSIC;
    desc.priority = 1u;
    desc.loop = 1u;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 32u) == HYR_AUDIO_OK);
    assert(atomic_load(&audio.active_voice_count) == 1u);
    assert(hyr_audio_pause(&audio, id, 1u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 32u) == HYR_AUDIO_OK);
    assert(hyr_audio_stop(&audio, id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 32u) == HYR_AUDIO_OK);
    assert(atomic_load(&audio.active_voice_count) == 0u);
}

static void test_streaming(void) {
    HyrAudio audio;
    HyrAudioStream stream;
    float storage[16u * 2u];
    float input[8u * 2u];
    float output[16u * 2u];
    uint32_t written = 0u;
    uint64_t id;
    for (size_t i = 0u; i < 16u; ++i) input[i] = 0.2f;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 16u}) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_init(&stream, storage, 16u, 2u) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_push(&stream, input, 8u, &written) == HYR_AUDIO_OK && written == 8u);
    assert(hyr_audio_play_stream(&audio, &stream, HYR_AUDIO_BUS_MUSIC, 20u, 1.0f, 0.0f, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    assert(output[0] > 0.15f && output[1] > 0.15f);
    assert(hyr_audio_stream_finish(&stream) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    assert(atomic_load(&audio.active_voice_count) == 0u);
    assert(hyr_audio_play_stream(&audio, &stream, HYR_AUDIO_BUS_MUSIC, 20u, 1.0f, 0.0f, &id) == HYR_AUDIO_INVALID);
}

static void test_capacity_and_validation(void) {
    HyrAudio audio;
    HyrAudioPlayDesc desc;
    float pcm[8] = {0};
    float output[64u * 2u];
    uint64_t id;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 64u}) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 8u, 48000u, 1u, HYR_AUDIO_PCM_F32, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 1.0f;
    desc.bus = HYR_AUDIO_BUS_SFX;
    for (uint32_t i = 0u; i < HYR_AUDIO_MAX_COMMANDS; ++i) assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_CAPACITY);
    assert(hyr_audio_render_f32(&audio, output, 64u) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    desc.pan = 2.0f;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_INVALID);
    assert(hyr_audio_render_f32(&audio, output, 65u) == HYR_AUDIO_INVALID);
}

static void test_voice_gain_ramp_and_fade_out(void) {
    HyrAudio audio;
    HyrAudioPlayDesc desc;
    float pcm[512];
    float output[32u * 2u];
    uint64_t id;
    for (size_t i = 0u; i < 512u; ++i) pcm[i] = 0.5f;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 32u}) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 512u, 48000u, 1u, HYR_AUDIO_PCM_F32, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 1.0f;
    desc.bus = HYR_AUDIO_BUS_MUSIC;
    desc.loop = 1u;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    assert(output[0] > 0.45f);
    assert(hyr_audio_set_voice_gain(&audio, id, 0.25f, 8u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    assert(output[0] > output[14]);
    assert(output[14] > 0.12f && output[14] < 0.25f);
    assert(hyr_audio_fade_out(&audio, id, 16u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 16u) == HYR_AUDIO_OK);
    assert(output[0] > output[30]);
    assert(output[30] > -0.00001f && output[30] < 0.00001f);
    assert(atomic_load(&audio.active_voice_count) == 0u);
}


static void test_master_peak_limiter(void) {
    HyrAudio audio;
    HyrAudioPlayDesc desc;
    HyrAudioStats stats;
    float pcm[64];
    float output[64u * 2u];
    uint64_t id;
    for (size_t i = 0u; i < 64u; ++i) pcm[i] = 4.0f;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 64u}) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 64u, 48000u, 1u, HYR_AUDIO_PCM_F32, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 1.0f;
    desc.bus = HYR_AUDIO_BUS_SFX;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 64u) == HYR_AUDIO_OK);
    for (size_t i = 0u; i < 128u; ++i) {
        assert(output[i] <= 0.951f && output[i] >= -0.951f);
    }
    hyr_audio_stats_read(&audio, &stats);
    assert(stats.clipped_samples == 0u);
}


static void test_s16_pcm_and_priority_stealing(void) {
    HyrAudio audio;
    HyrAudioPlayDesc desc;
    HyrAudioStats stats;
    int16_t pcm[1024];
    float output[16u * 2u];
    uint64_t id;
    for (size_t i = 0u; i < 1024u; ++i) pcm[i] = 12000;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 16u}) == HYR_AUDIO_OK);
    memset(&desc, 0, sizeof(desc));
    desc.clip = (HyrAudioClip){pcm, 1024u, 48000u, 1u, HYR_AUDIO_PCM_S16, 0u};
    desc.pitch_q16 = HYR_AUDIO_PITCH_ONE_Q16;
    desc.gain = 0.01f;
    desc.bus = HYR_AUDIO_BUS_SFX;
    desc.priority = 100u;
    desc.loop = 1u;
    for (uint32_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
        assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    }
    desc.priority = 1u;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    desc.priority = 100u;
    assert(hyr_audio_play(&audio, desc, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 16u) == HYR_AUDIO_OK);
    hyr_audio_stats_read(&audio, &stats);
    assert(stats.active_voices == HYR_AUDIO_MAX_VOICES);
    assert(stats.voices_rejected == 1u);
    assert(stats.voices_stolen == 1u);
    assert(output[0] > 0.20f && output[0] < 0.30f);
}

static void test_stream_underrun_accounting(void) {
    HyrAudio audio;
    HyrAudioStream stream;
    HyrAudioStats stats;
    float storage[16u * 2u];
    float output[8u * 2u];
    uint64_t id;
    assert(hyr_audio_init(&audio, (HyrAudioConfig){48000u, 8u}) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_init(&stream, storage, 16u, 2u) == HYR_AUDIO_OK);
    assert(hyr_audio_play_stream(&audio, &stream, HYR_AUDIO_BUS_MUSIC, 20u, 1.0f, 0.0f, &id) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    hyr_audio_stats_read(&audio, &stats);
    assert(stats.stream_underruns == 8u);
    assert(hyr_audio_stream_finish(&stream) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&audio, output, 8u) == HYR_AUDIO_OK);
    assert(atomic_load(&audio.active_voice_count) == 0u);
}

int main(void) {
    test_presets();
    test_playback_and_commands();
    test_loop_pause_stop_and_profile();
    test_streaming();
    test_capacity_and_validation();
    test_voice_gain_ramp_and_fade_out();
    test_master_peak_limiter();
    test_s16_pcm_and_priority_stealing();
    test_stream_underrun_accounting();
    puts("HYR audio tests: PASS");
    return 0;
}
