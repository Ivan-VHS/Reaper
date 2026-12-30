#include "hyr/audio.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

static HyrAudioPlayConfig mono_play(const float *samples, uint64_t frames) {
    HyrAudioPlayConfig play = {0};
    play.samples = samples;
    play.frame_count = frames;
    play.sample_rate_hz = 48000U;
    play.channels = 1U;
    play.bus = (uint8_t)HYR_AUDIO_BUS_SFX;
    play.gain = 1.0F;
    play.pitch = 1.0F;
    return play;
}

static void test_play_stop_and_resample(void) {
    const float clip[] = {0.0F, 0.25F, 0.5F, 0.75F};
    float output[16];
    HyrAudioConfig engine_config = {48000U, 8U};
    HyrAudioPlayConfig play = mono_play(clip, 4U);
    HyrAudioStatus status;
    HyrAudioEngine *engine = hyr_audio_engine_create(&engine_config, &status);
    assert(engine != NULL && status == HYR_AUDIO_OK);
    assert(hyr_audio_output_sample_rate(engine) == 48000U);
    assert(hyr_audio_play(engine, 3U, &play) == HYR_AUDIO_OK);
    assert(hyr_audio_voice_active(engine, 3U) == 1);
    assert(hyr_audio_render(engine, output, 4U) == HYR_AUDIO_OK);
    assert(output[0] == 0.0F && output[1] == 0.0F);
    assert(output[2] > 0.0F && output[2] == output[3]);
    assert(hyr_audio_voice_active(engine, 3U) == 0);
    assert(hyr_audio_stop(engine, 3U) == HYR_AUDIO_VOICE_IDLE);
    {
        HyrAudioDiagnostics diagnostics = {0};
        hyr_audio_get_diagnostics(engine, &diagnostics);
        assert(diagnostics.rendered_blocks == 1U);
        assert(diagnostics.rendered_frames == 4U);
        assert(diagnostics.active_voices == 0U);
    }
    hyr_audio_engine_destroy(engine);
}

static void test_stereo_bus_gain_and_profile(void) {
    const float clip[] = {0.5F, -0.5F, 0.5F, -0.5F, 0.5F, -0.5F, 0.5F, -0.5F};
    float output[16];
    HyrAudioConfig engine_config = {48000U, 8U};
    HyrAudioPlayConfig play = {0};
    HyrAudioStatus status;
    HyrAudioEngine *engine = hyr_audio_engine_create(&engine_config, &status);
    assert(engine != NULL && status == HYR_AUDIO_OK);
    play.samples = clip;
    play.frame_count = 4U;
    play.sample_rate_hz = 48000U;
    play.channels = 2U;
    play.loop = 1U;
    play.bus = (uint8_t)HYR_AUDIO_BUS_MUSIC;
    play.gain = 1.0F;
    play.pan = 0.0F;
    play.pitch = 1.0F;
    play.lowpass_cutoff_hz = 6000.0F;
    play.drive = 0.2F;
    play.quantize_bits = 12U;
    assert(hyr_audio_set_bus_gain(engine, HYR_AUDIO_BUS_MUSIC, 0.5F) == HYR_AUDIO_OK);
    assert(hyr_audio_set_profile(engine, HYR_AUDIO_PROFILE_ARCADE_8_BIT) == HYR_AUDIO_OK);
    assert(hyr_audio_play(engine, 0U, &play) == HYR_AUDIO_OK);
    assert(hyr_audio_render(engine, output, 8U) == HYR_AUDIO_OK);
    for (size_t i = 0U; i < 16U; ++i) {
        assert(isfinite(output[i]));
        assert(output[i] >= -1.0F && output[i] <= 1.0F);
    }
    assert(hyr_audio_voice_active(engine, 0U) == 1);
    assert(hyr_audio_stop(engine, 0U) == HYR_AUDIO_OK);
    assert(hyr_audio_render(engine, output, 4U) == HYR_AUDIO_OK);
    assert(hyr_audio_voice_active(engine, 0U) == 0);
    hyr_audio_engine_destroy(engine);
}

static void test_validation_and_bounded_queue(void) {
    const float clip[] = {0.1F, 0.2F};
    float output[8];
    HyrAudioConfig engine_config = {48000U, 4U};
    HyrAudioPlayConfig play = mono_play(clip, 2U);
    HyrAudioStatus status;
    HyrAudioEngine *engine = hyr_audio_engine_create(&engine_config, &status);
    assert(engine != NULL && status == HYR_AUDIO_OK);
    assert(hyr_audio_render(engine, output, 5U) == HYR_AUDIO_INVALID_ARGUMENT);
    assert(hyr_audio_play(engine, HYR_AUDIO_MAX_VOICES, &play) == HYR_AUDIO_INVALID_ARGUMENT);
    play.channels = 0U;
    assert(hyr_audio_play(engine, 0U, &play) == HYR_AUDIO_INVALID_ARGUMENT);
    play.channels = 1U;
    play.pitch = 9.0F;
    assert(hyr_audio_play(engine, 0U, &play) == HYR_AUDIO_INVALID_ARGUMENT);
    play.pitch = 1.0F;
    for (uint32_t i = 0U; i < HYR_AUDIO_COMMAND_CAPACITY; ++i) {
        const float gain = (i & 1U) != 0U ? 0.9F : 1.0F;
        assert(hyr_audio_set_bus_gain(engine, HYR_AUDIO_BUS_SFX, gain) == HYR_AUDIO_OK);
    }
    assert(hyr_audio_set_bus_gain(engine, HYR_AUDIO_BUS_SFX, 1.0F) == HYR_AUDIO_QUEUE_FULL);
    assert(hyr_audio_render(engine, output, 4U) == HYR_AUDIO_OK);
    {
        HyrAudioDiagnostics diagnostics = {0};
        hyr_audio_get_diagnostics(engine, &diagnostics);
        assert(diagnostics.dropped_commands == 1U);
    }
    hyr_audio_engine_destroy(engine);
}

int main(void) {
    test_play_stop_and_resample();
    test_stereo_bus_gain_and_profile();
    test_validation_and_bounded_queue();
    puts("HYR realtime audio tests passed");
    return 0;
}
