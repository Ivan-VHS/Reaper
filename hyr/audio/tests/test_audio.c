#include "hyr/audio.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void make_engine(HyrAudioEngine *engine, HyrAudioProfile profile) {
    HyrAudioConfig config = { 48000u, 8u, 1.0f, profile };
    assert(hyr_audio_engine_init(engine, &config) == HYR_AUDIO_OK);
}

int main(void) {
    HyrAudioEngine engine;
    HyrAudioStats stats;
    HyrAudioProfileSpec spec;
    float clip_samples[512];
    float output[512 * 2];
    HyrAudioClip clip;
    HyrAudioVoiceParams params = { 0.8f, 1.0f, 0.0f, 0.0f, 0.0f, 0u };
    HyrAudioVoiceId voice = 0u;
    HyrAudioStream stream;
    float stream_storage[8];
    float stream_input[12];
    uint32_t written = 0u;
    size_t i;

    for (i = 0u; i < 512u; ++i) clip_samples[i] = 0.25f;
    clip = (HyrAudioClip){ clip_samples, 512u, 48000u, 1u, {0u, 0u, 0u} };

    assert(hyr_audio_profile_get(HYR_AUDIO_PROFILE_8BIT_PORTABLE, &spec) == HYR_AUDIO_OK);
    assert(spec.target_sample_rate == 11025u && spec.bit_depth == 8u && spec.mono == 1u);
    assert(hyr_audio_profile_get(HYR_AUDIO_PROFILE_COUNT, &spec) == HYR_AUDIO_INVALID);

    make_engine(&engine, HYR_AUDIO_PROFILE_STUDIO);
    assert(hyr_audio_play(&engine, &clip, params, &voice) == HYR_AUDIO_OK);
    assert(voice != 0u);
    assert(hyr_audio_render(&engine, output, 128u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 1u && stats.rendered_frames == 128u);
    assert(stats.peak > 0.05f && stats.peak < 0.9f);
    assert(output[80] > 0.05f && output[81] > 0.05f);

    assert(hyr_audio_set_voice_gain(&engine, voice, 0.0f, 64u) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 64u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 1u);
    assert(hyr_audio_stop(&engine, voice, 16u) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 64u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 0u);

    assert(hyr_audio_play(&engine, &clip, params, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_set_profile(&engine, HYR_AUDIO_PROFILE_8BIT_PORTABLE) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 128u, &stats) == HYR_AUDIO_OK);
    for (i = 0u; i < 128u; ++i) {
        assert(isfinite(output[i * 2u]));
        assert(isfinite(output[i * 2u + 1u]));
        assert(fabsf(output[i * 2u]) <= 1.0f);
        assert(fabsf(output[i * 2u + 1u]) <= 1.0f);
        assert(fabsf(output[i * 2u] - output[i * 2u + 1u]) < 0.00001f);
    }

    /* Bounded SPSC command queue reports backpressure instead of overwriting. */
    make_engine(&engine, HYR_AUDIO_PROFILE_STUDIO);
    for (i = 0u; i < HYR_AUDIO_COMMAND_CAPACITY; ++i)
        assert(hyr_audio_set_master_gain(&engine, 0.5f, 0u) == HYR_AUDIO_OK);
    assert(hyr_audio_set_master_gain(&engine, 0.5f, 0u) == HYR_AUDIO_QUEUE_FULL);
    assert(hyr_audio_render(&engine, output, 1u, &stats) == HYR_AUDIO_OK);
    assert(stats.queued_commands == 0u && stats.dropped_commands == 1u);

    /* The renderer rejects invalid host buffers and invalid user parameters. */
    assert(hyr_audio_render(&engine, NULL, 1u, &stats) == HYR_AUDIO_INVALID);
    params.pitch = 9.0f;
    assert(hyr_audio_play(&engine, &clip, params, &voice) == HYR_AUDIO_INVALID);
    params.pitch = 1.0f;
    assert(hyr_audio_play(&engine, &clip, params, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_stop_all(&engine, 0u) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 16u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 0u);

    /* Background music can be decoded off-thread into a bounded SPSC ring. */
    for (i = 0u; i < 12u; ++i) stream_input[i] = 0.2f;
    assert(hyr_audio_stream_init(&stream, stream_storage, 8u, 48000u, 1u) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_write(&stream, stream_input, 8u, &written) == HYR_AUDIO_OK);
    assert(written == 8u && hyr_audio_stream_buffered_frames(&stream) == 8u);
    assert(hyr_audio_play_stream(&engine, &stream, params, &voice) == HYR_AUDIO_OK);
    {
        HyrAudioVoiceId duplicate = 0u;
        assert(hyr_audio_play_stream(&engine, &stream, params, &duplicate) == HYR_AUDIO_CAPACITY);
    }
    assert(hyr_audio_render(&engine, output, 4u, &stats) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_buffered_frames(&stream) == 4u);
    assert(hyr_audio_stream_write(&stream, stream_input + 8u, 4u, &written) == HYR_AUDIO_OK);
    assert(written == 4u && hyr_audio_stream_buffered_frames(&stream) == 8u);
    assert(hyr_audio_stream_end(&stream) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 32u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 0u && hyr_audio_stream_buffered_frames(&stream) == 0u);

    /* Empty, live streams report starvation without blocking the callback. */
    assert(hyr_audio_stream_init(&stream, stream_storage, 8u, 48000u, 1u) == HYR_AUDIO_OK);
    assert(hyr_audio_play_stream(&engine, &stream, params, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 16u, &stats) == HYR_AUDIO_OK);
    assert(stats.stream_underruns > 0u && stats.active_voices == 1u);
    assert(hyr_audio_stop(&engine, voice, 4u) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 8u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 0u);
    assert(hyr_audio_play_stream(&engine, &stream, params, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_write(&stream, stream_input, 8u, &written) == HYR_AUDIO_OK);
    assert(hyr_audio_stream_end(&stream) == HYR_AUDIO_OK);
    assert(hyr_audio_render(&engine, output, 16u, &stats) == HYR_AUDIO_OK);
    assert(stats.active_voices == 0u);

    puts("HYR audio tests: PASS");
    return 0;
}