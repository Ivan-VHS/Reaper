#ifndef HYR_AUDIO_H
#define HYR_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#if defined(_MSC_VER) && !defined(__cplusplus)
/* MSVC's C frontend does not ship the C11 <stdatomic.h> implementation.
   Windows Interlocked primitives provide the same SPSC acquire/release
   boundary (as full barriers) without introducing a lock or heap allocation. */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
typedef volatile LONG HyrAtomicUint32;
typedef volatile LONG64 HyrAtomicUint64;
#define memory_order_relaxed 0
#define memory_order_acquire 2
#define memory_order_release 3
#define atomic_init(object, value) atomic_store_explicit((object), (value), memory_order_relaxed)
#define atomic_is_lock_free(object) ((void)(object), 1)
#define atomic_load_explicit(object, order) \
    ((void)(order), (sizeof(*(object)) == sizeof(LONG)) \
        ? (uint64_t)InterlockedCompareExchange((volatile LONG *)(object), 0, 0) \
        : (uint64_t)InterlockedCompareExchange64((volatile LONG64 *)(object), 0, 0))
#define atomic_store_explicit(object, value, order) do { \
    (void)(order); \
    if (sizeof(*(object)) == sizeof(LONG)) \
        (void)InterlockedExchange((volatile LONG *)(object), (LONG)(value)); \
    else \
        (void)InterlockedExchange64((volatile LONG64 *)(object), (LONG64)(value)); \
} while (0)
#define atomic_fetch_add_explicit(object, value, order) \
    ((void)(order), (sizeof(*(object)) == sizeof(LONG)) \
        ? (uint64_t)InterlockedExchangeAdd((volatile LONG *)(object), (LONG)(value)) \
        : (uint64_t)InterlockedExchangeAdd64((volatile LONG64 *)(object), (LONG64)(value)))
#elif defined(__cplusplus)
#include <atomic>
typedef std::atomic<uint_least32_t> HyrAtomicUint32;
typedef std::atomic<uint_fast64_t> HyrAtomicUint64;
extern "C" {
#else
#include <stdatomic.h>
typedef atomic_uint_least32_t HyrAtomicUint32;
typedef atomic_uint_fast64_t HyrAtomicUint64;
#endif

#define HYR_AUDIO_MAX_VOICES 64u
#define HYR_AUDIO_MAX_BUSES 8u
#define HYR_AUDIO_COMMAND_CAPACITY 256u
#define HYR_AUDIO_MAX_FRAMES 2048u
#define HYR_AUDIO_MIN_SAMPLE_RATE 8000u
#define HYR_AUDIO_MAX_SAMPLE_RATE 192000u
#define HYR_AUDIO_SCHEMA "hope-you-rise.audio/v1"

typedef enum HyrAudioStatus {
    HYR_AUDIO_OK = 0,
    HYR_AUDIO_INVALID,
    HYR_AUDIO_CAPACITY,
    HYR_AUDIO_QUEUE_FULL,
    HYR_AUDIO_UNSUPPORTED
} HyrAudioStatus;

typedef struct HyrAudioConfig {
    uint32_t sample_rate;
    uint32_t max_frames;
    uint32_t max_voices;
    uint32_t output_channels;
} HyrAudioConfig;

typedef struct HyrAudioClip {
    const float *samples;
    uint32_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t loop;
} HyrAudioClip;

typedef struct HyrAudioPlayParams {
    uint32_t voice_id;
    uint32_t bus_id;
    float gain;
    float pitch;
    float pan;
} HyrAudioPlayParams;

typedef struct HyrAudioProfile {
    uint32_t update_rate_hz;
    uint32_t bit_depth;
    float master_gain;
    float lowpass_hz;
    float saturation;
} HyrAudioProfile;

typedef struct HyrAudioStats {
    uint64_t rendered_frames;
    uint64_t voices_started;
    uint64_t commands_dropped;
    uint64_t invalid_commands;
    uint32_t commands_pending;
} HyrAudioStats;

typedef struct HyrAudioCommand {
    uint32_t type;
    uint32_t id;
    union {
        struct {
            HyrAudioClip clip;
            uint32_t bus_id;
            uint32_t pitch_q16;
            float gain;
            float pan_left;
            float pan_right;
        } play;
        struct { uint32_t fade_frames; } stop;
        struct {
            uint32_t pitch_q16;
            float gain;
            float pan_left;
            float pan_right;
        } voice;
        struct { float gain; uint32_t mute; uint32_t solo; } bus;
        struct {
            uint32_t update_rate_hz;
            uint32_t bit_depth;
            float master_gain;
            float lowpass_hz;
            float lowpass_coefficient;
            float saturation;
        } profile;
    } data;
} HyrAudioCommand;

typedef struct HyrAudioVoiceState {
    const float *samples;
    uint64_t phase_q32;
    uint64_t step_q32;
    uint32_t pitch_q16;
    uint32_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t bus_id;
    uint32_t loop;
    uint32_t active;
    uint32_t ramp_remaining;
    uint32_t stop_when_silent;
    float gain;
    float gain_target;
    float gain_step;
    float pan_left;
    float pan_right;
} HyrAudioVoiceState;

typedef struct HyrAudioBusState {
    float gain;
    float gain_target;
    float gain_step;
    uint32_t ramp_remaining;
    uint32_t mute;
    uint32_t solo;
} HyrAudioBusState;

typedef struct HyrAudioEngine {
    HyrAudioConfig config;
    HyrAtomicUint32 command_write;
    HyrAtomicUint32 command_read;
    HyrAtomicUint64 rendered_frames;
    HyrAtomicUint64 voices_started;
    HyrAtomicUint64 commands_dropped;
    HyrAtomicUint64 invalid_commands;
    HyrAudioCommand commands[HYR_AUDIO_COMMAND_CAPACITY];
    HyrAudioVoiceState voices[HYR_AUDIO_MAX_VOICES];
    HyrAudioBusState buses[HYR_AUDIO_MAX_BUSES];
    uint32_t profile_update_rate_hz;
    uint32_t profile_bit_depth;
    uint32_t profile_phase;
    float profile_master_gain;
    float profile_lowpass_hz;
    float profile_lowpass_coefficient;
    float profile_saturation;
    float filter_left;
    float filter_right;
    float held_left;
    float held_right;
} HyrAudioEngine;

/* Caller-owned storage; initialization performs no heap allocation. */
HyrAudioStatus hyr_audio_init(HyrAudioEngine *engine, HyrAudioConfig config);

/* Single-producer control API; hyr_audio_render_f32 is the sole consumer. */
HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine, HyrAudioClip clip,
                              HyrAudioPlayParams params);
HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine, uint32_t voice_id,
                              uint32_t fade_frames);
HyrAudioStatus hyr_audio_voice_set(HyrAudioEngine *engine, uint32_t voice_id,
                                   float gain, float pitch, float pan);
HyrAudioStatus hyr_audio_bus_set(HyrAudioEngine *engine, uint32_t bus_id,
                                 float gain, uint32_t mute, uint32_t solo);
HyrAudioStatus hyr_audio_profile_set(HyrAudioEngine *engine,
                                     HyrAudioProfile profile);

/* Real-time callback entry point: no allocation, blocking locks or I/O. */
HyrAudioStatus hyr_audio_render_f32(HyrAudioEngine *engine, float *output,
                                    size_t output_sample_capacity,
                                    uint32_t frames);
HyrAudioStatus hyr_audio_stats_snapshot(const HyrAudioEngine *engine,
                                        HyrAudioStats *out_stats);

#ifdef __cplusplus
}
#endif

#endif
