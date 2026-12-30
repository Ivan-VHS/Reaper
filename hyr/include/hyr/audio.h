#ifndef HYR_AUDIO_H
#define HYR_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AUDIO_ABI_MAJOR 1U
#define HYR_AUDIO_ABI_MINOR 0U
#define HYR_AUDIO_MAX_VOICES 32U
#define HYR_AUDIO_COMMAND_CAPACITY 128U
#define HYR_AUDIO_MAX_BLOCK_FRAMES 1024U
#define HYR_AUDIO_MAX_SAMPLE_RATE 192000U

typedef struct HyrAudioEngine HyrAudioEngine;

typedef enum HyrAudioStatus {
    HYR_AUDIO_OK = 0,
    HYR_AUDIO_INVALID_ARGUMENT,
    HYR_AUDIO_OUT_OF_MEMORY,
    HYR_AUDIO_QUEUE_FULL,
    HYR_AUDIO_VOICE_BUSY,
    HYR_AUDIO_VOICE_IDLE,
    HYR_AUDIO_UNSUPPORTED_ATOMICS
} HyrAudioStatus;

typedef enum HyrAudioBus {
    HYR_AUDIO_BUS_MUSIC = 0,
    HYR_AUDIO_BUS_SFX = 1,
    HYR_AUDIO_BUS_VOICE = 2,
    HYR_AUDIO_BUS_UI = 3,
    HYR_AUDIO_BUS_COUNT = 4
} HyrAudioBus;

typedef enum HyrAudioProfile {
    HYR_AUDIO_PROFILE_NATIVE = 0,
    HYR_AUDIO_PROFILE_NEXT_GEN,
    HYR_AUDIO_PROFILE_ARCADE_8_BIT,
    HYR_AUDIO_PROFILE_CONSOLE_16_BIT,
    HYR_AUDIO_PROFILE_HANDHELD_12_BIT,
    HYR_AUDIO_PROFILE_COUNT
} HyrAudioProfile;

typedef struct HyrAudioConfig {
    uint32_t output_sample_rate_hz;
    uint32_t max_block_frames;
} HyrAudioConfig;

/* Immutable, interleaved float PCM. The caller owns samples and keeps them
 * alive until hyr_audio_voice_active() returns zero after stop/end. */
typedef struct HyrAudioPlayConfig {
    const float *samples;
    uint64_t frame_count;
    uint32_t sample_rate_hz;
    uint8_t channels;
    uint8_t loop;
    uint8_t bus;
    uint8_t quantize_bits; /* 0 = full float; otherwise 8, 12, 16 or 24. */
    float gain;
    float pan;
    float pitch;
    float lowpass_cutoff_hz; /* 0 = bypass. */
    float drive;             /* 0 = bypass; bounded soft saturation. */
} HyrAudioPlayConfig;

typedef struct HyrAudioDiagnostics {
    uint32_t rendered_blocks;
    uint32_t rendered_frames;
    uint32_t dropped_commands;
    uint32_t bad_samples;
    uint32_t clipped_samples;
    uint32_t active_voices;
} HyrAudioDiagnostics;

/* The host/device callback calls render with interleaved F32 stereo output.
 * It performs no allocation, locks, filesystem access, device access or I/O. */
HyrAudioEngine *hyr_audio_engine_create(const HyrAudioConfig *config,
                                        HyrAudioStatus *status_out);
/* Stop and join the host audio callback before destroying the engine. */
void hyr_audio_engine_destroy(HyrAudioEngine *engine);

/* Single-producer / single-consumer contract: game/update thread is the only
 * command producer; one audio callback thread is the only render consumer. */
HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine, uint32_t voice_slot,
                              const HyrAudioPlayConfig *config);
HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine, uint32_t voice_slot);
HyrAudioStatus hyr_audio_set_bus_gain(HyrAudioEngine *engine, HyrAudioBus bus,
                                      float gain);
HyrAudioStatus hyr_audio_set_profile(HyrAudioEngine *engine,
                                     HyrAudioProfile profile);
int hyr_audio_voice_active(const HyrAudioEngine *engine, uint32_t voice_slot);
void hyr_audio_get_diagnostics(const HyrAudioEngine *engine,
                               HyrAudioDiagnostics *diagnostics_out);

/* Returns exactly frame_count stereo frames, or rejects the whole block.
 * frame_count must not exceed config.max_block_frames. */
HyrAudioStatus hyr_audio_render(HyrAudioEngine *engine, float *output_stereo,
                                uint32_t frame_count);

uint32_t hyr_audio_output_sample_rate(const HyrAudioEngine *engine);
uint32_t hyr_audio_max_block_frames(const HyrAudioEngine *engine);
const char *hyr_audio_status_name(HyrAudioStatus status);

#ifdef __cplusplus
}
#endif

#endif
