#include "hyr/audio.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_loop_mix_and_stats(void) {
    HyrAudioEngine engine;
    HyrAudioConfig config = {48000u, 256u, 8u, 2u};
    float samples[512], output[512];
    HyrAudioStats stats;
    HyrAudioClip clip;
    HyrAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 0.0f};
    size_t i;
    for (i = 0u; i < 512u; ++i) samples[i] = 0.25f;
    assert(hyr_audio_init(&engine, config) == HYR_AUDIO_OK);
    clip = (HyrAudioClip){samples, 512u, 48000u, 1u, 1u};
    assert(hyr_audio_play(&engine, clip, params) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 512u, 256u) == HYR_AUDIO_OK);
    assert(fabsf(output[510] - 0.25f) < 0.002f);
    assert(fabsf(output[511] - 0.25f) < 0.002f);
    assert(hyr_audio_stats_snapshot(&engine, &stats) == HYR_AUDIO_OK);
    assert(stats.rendered_frames == 256u && stats.voices_started == 1u);
    assert(stats.commands_pending == 0u);
}

static void test_bus_mute_and_voice_stop(void) {
    HyrAudioEngine engine;
    HyrAudioConfig config = {48000u, 128u, 4u, 2u};
    float samples[512], output[256];
    HyrAudioClip clip = {samples, 512u, 48000u, 1u, 1u};
    HyrAudioPlayParams params = {0u, 2u, 1.0f, 1.0f, 0.0f};
    size_t i;
    for (i = 0u; i < 512u; ++i) samples[i] = 0.5f;
    assert(hyr_audio_init(&engine, config) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&engine, clip, params) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 256u, 128u) == HYR_AUDIO_OK);
    assert(output[254] > 0.49f);
    assert(hyr_audio_bus_set(&engine, 2u, 1.0f, 1u, 0u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 256u, 128u) == HYR_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f);
    assert(hyr_audio_bus_set(&engine, 2u, 1.0f, 0u, 0u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 256u, 128u) == HYR_AUDIO_OK);
    assert(output[254] > 0.49f);
    assert(hyr_audio_stop(&engine, 0u, 32u) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 256u, 128u) == HYR_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f);
}

static void test_pan_and_profile_quantization(void) {
    HyrAudioEngine engine;
    HyrAudioConfig config = {48000u, 128u, 4u, 2u};
    HyrAudioProfile profile = {24000u, 8u, 1.0f, 10000.0f, 0.0f};
    float samples[256], output[256];
    HyrAudioClip clip = {samples, 256u, 48000u, 1u, 1u};
    HyrAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 1.0f};
    float quantized, scaled;
    size_t i;
    for (i = 0u; i < 256u; ++i) samples[i] = 0.5f;
    assert(hyr_audio_init(&engine, config) == HYR_AUDIO_OK);
    assert(hyr_audio_profile_set(&engine, profile) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&engine, clip, params) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 256u, 128u) == HYR_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f && output[255] > 0.35f);
    scaled = output[255] * 127.0f;
    quantized = roundf(scaled);
    assert(fabsf(scaled - quantized) < 0.015f);
}


static void test_low_rate_profile_preserves_music_duration(void) {
    HyrAudioEngine engine;
    HyrAudioConfig config = {48000u, 128u, 2u, 1u};
    HyrAudioProfile profile = {24000u, 16u, 1.0f, 0.0f, 0.0f};
    float samples[64];
    float output[128];
    HyrAudioClip clip = {samples, 64u, 48000u, 1u, 0u};
    HyrAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 0.0f};
    size_t i;

    for (i = 0u; i < 64u; ++i) samples[i] = 0.25f;
    assert(hyr_audio_init(&engine, config) == HYR_AUDIO_OK);
    assert(hyr_audio_profile_set(&engine, profile) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&engine, clip, params) == HYR_AUDIO_OK);
    assert(hyr_audio_render_f32(&engine, output, 128u, 128u) == HYR_AUDIO_OK);
    assert(output[0] > 0.0f);
    assert(output[126] == 0.0f);
    assert(output[127] == 0.0f);
}

static void test_validation_and_queue_capacity(void) {
    HyrAudioEngine engine;
    HyrAudioConfig config = {48000u, 64u, 2u, 1u};
    HyrAudioStats stats;
    float output[64];
    uint32_t i;
    assert(hyr_audio_init(&engine, config) == HYR_AUDIO_OK);
    assert(hyr_audio_bus_set(&engine, 0u, 1.0f, 0u, 0u) == HYR_AUDIO_OK);
    for (i = 1u; i < HYR_AUDIO_COMMAND_CAPACITY; ++i) {
        assert(hyr_audio_bus_set(&engine, i % HYR_AUDIO_MAX_BUSES,
                                 1.0f, 0u, 0u) == HYR_AUDIO_OK);
    }
    assert(hyr_audio_bus_set(&engine, 0u, 1.0f, 0u, 0u) == HYR_AUDIO_QUEUE_FULL);
    assert(hyr_audio_stats_snapshot(&engine, &stats) == HYR_AUDIO_OK);
    assert(stats.commands_pending == HYR_AUDIO_COMMAND_CAPACITY);
    assert(stats.commands_dropped == 1u);
    assert(hyr_audio_render_f32(&engine, output, 63u, 64u) == HYR_AUDIO_CAPACITY);
    assert(hyr_audio_render_f32(&engine, output, 64u, 64u) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&engine, (HyrAudioClip){NULL, 16u, 48000u, 1u, 0u},
        (HyrAudioPlayParams){0u, 0u, 1.0f, 1.0f, 0.0f}) == HYR_AUDIO_INVALID);
    assert(hyr_audio_profile_set(&engine,
        (HyrAudioProfile){96000u, 24u, 1.0f, 0.0f, 0.0f}) == HYR_AUDIO_INVALID);
    assert(hyr_audio_init(&engine,
        (HyrAudioConfig){48000u, 4096u, 2u, 2u}) == HYR_AUDIO_INVALID);
}

int main(void) {
    test_loop_mix_and_stats();
    test_bus_mute_and_voice_stop();
    test_pan_and_profile_quantization();
    test_low_rate_profile_preserves_music_duration();
    test_validation_and_queue_capacity();
    puts("HYR audio tests: PASS");
    return 0;
}
