#ifndef HYR_AUDIO_H
#define HYR_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AUDIO_ABI_VERSION UINT32_C(1)
#define HYR_AUDIO_MAX_VOICES 64u
#define HYR_AUDIO_COMMAND_CAPACITY 256u
#define HYR_AUDIO_STORAGE_BYTES 32768u
#define HYR_AUDIO_STREAM_STORAGE_BYTES 128u

typedef enum HyrAudioStatus {
    HYR_AUDIO_OK = 0,
    HYR_AUDIO_INVALID,
    HYR_AUDIO_CAPACITY,
    HYR_AUDIO_QUEUE_FULL,
    HYR_AUDIO_NOT_FOUND,
    HYR_AUDIO_BUFFER_SMALL
} HyrAudioStatus;

typedef enum HyrAudioProfile {
    HYR_AUDIO_PROFILE_STUDIO = 0,
    HYR_AUDIO_PROFILE_NEXTGEN,
    HYR_AUDIO_PROFILE_NEXTGEN_HIFI,
    HYR_AUDIO_PROFILE_CD_CONSOLE,
    HYR_AUDIO_PROFILE_16BIT_CONSOLE,
    HYR_AUDIO_PROFILE_ARCADE_PCM,
    HYR_AUDIO_PROFILE_8BIT_PORTABLE,
    HYR_AUDIO_PROFILE_COUNT
} HyrAudioProfile;

typedef struct HyrAudioProfileSpec {
    uint32_t target_sample_rate;
    uint8_t bit_depth;
    uint8_t mono;
    uint8_t dither;
    uint8_t reserved;
    float lowpass_hz;
    float stereo_width;
} HyrAudioProfileSpec;

typedef struct HyrAudioClip {
    /* Immutable, caller-owned, interleaved float32 PCM in [-1, 1]. */
    const float *samples;
    uint64_t frame_count;
    uint32_t sample_rate;
    uint8_t channels;
    uint8_t reserved[3];
} HyrAudioClip;

enum {
    HYR_AUDIO_VOICE_LOOP = 1u << 0
};

typedef struct HyrAudioVoiceParams {
    float gain;
    float pitch;
    float pan;
    float lowpass_hz; /* 0 disables the per-voice filter. */
    float drive;      /* 0 is transparent; 1..8 adds saturation. */
    uint32_t flags;
} HyrAudioVoiceParams;

typedef struct HyrAudioConfig {
    uint32_t output_sample_rate;
    uint32_t max_voices;
    float master_gain;
    HyrAudioProfile profile;
} HyrAudioConfig;

typedef uint32_t HyrAudioVoiceId;

typedef union HyrAudioEngine {
    max_align_t _alignment;
    unsigned char opaque[HYR_AUDIO_STORAGE_BYTES];
} HyrAudioEngine;

typedef union HyrAudioStream {
    max_align_t _alignment;
    unsigned char opaque[HYR_AUDIO_STREAM_STORAGE_BYTES];
} HyrAudioStream;

typedef struct HyrAudioStats {
    uint64_t rendered_frames;
    uint32_t active_voices;
    uint32_t queued_commands;
    uint32_t dropped_commands;
    float peak;
    uint32_t stream_underruns;
} HyrAudioStats;

/* Stable profile data; returns HYR_AUDIO_INVALID for an unknown profile. */
HyrAudioStatus hyr_audio_profile_get(HyrAudioProfile profile,
                                     HyrAudioProfileSpec *out_spec);

/* Initialize once before starting the host audio callback. */
HyrAudioStatus hyr_audio_engine_init(HyrAudioEngine *engine,
                                     const HyrAudioConfig *config);

/*
 * SPSC decoded-PCM stream. The storage is caller-owned and must contain
 * capacity_frames * channels float samples. Capacity must be a power of two.
 * One decoder/producer writes; at most one audio voice consumes the stream.
 */
HyrAudioStatus hyr_audio_stream_init(HyrAudioStream *stream,
                                     float *storage,
                                     uint32_t capacity_frames,
                                     uint32_t sample_rate,
                                     uint8_t channels);
HyrAudioStatus hyr_audio_stream_write(HyrAudioStream *stream,
                                      const float *interleaved_samples,
                                      uint32_t frame_count,
                                      uint32_t *out_written_frames);
HyrAudioStatus hyr_audio_stream_end(HyrAudioStream *stream);
uint32_t hyr_audio_stream_buffered_frames(const HyrAudioStream *stream);

/*
 * The control API is single-producer / single-consumer:
 * call it from one game/control thread, and call render from one audio thread.
 * No API call performs heap allocation or takes a mutex.
 */
HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine,
                              const HyrAudioClip *clip,
                              HyrAudioVoiceParams params,
                              HyrAudioVoiceId *out_voice_id);
HyrAudioStatus hyr_audio_play_stream(HyrAudioEngine *engine,
                                     HyrAudioStream *stream,
                                     HyrAudioVoiceParams params,
                                     HyrAudioVoiceId *out_voice_id);
HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine,
                              HyrAudioVoiceId voice_id,
                              uint32_t fade_frames);
HyrAudioStatus hyr_audio_stop_all(HyrAudioEngine *engine,
                                  uint32_t fade_frames);
HyrAudioStatus hyr_audio_set_voice_gain(HyrAudioEngine *engine,
                                        HyrAudioVoiceId voice_id,
                                        float gain,
                                        uint32_t ramp_frames);
HyrAudioStatus hyr_audio_set_master_gain(HyrAudioEngine *engine,
                                        float gain,
                                        uint32_t ramp_frames);
HyrAudioStatus hyr_audio_set_profile(HyrAudioEngine *engine,
                                     HyrAudioProfile profile);

/*
 * Mix interleaved stereo float32. The host device callback owns output storage.
 * Render is allocation-free and lock-free; output is always initialized.
 */
HyrAudioStatus hyr_audio_render(HyrAudioEngine *engine,
                                float *stereo_output,
                                uint32_t frame_count,
                                HyrAudioStats *out_stats);

#ifdef __cplusplus
}
#endif
#endif