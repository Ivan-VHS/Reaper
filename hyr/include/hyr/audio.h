#ifndef HYR_AUDIO_H
#define HYR_AUDIO_H

#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AUDIO_ABI_VERSION 1u
#define HYR_AUDIO_MAX_VOICES 64u
#define HYR_AUDIO_MAX_COMMANDS 256u
#define HYR_AUDIO_BUS_COUNT 8u
#define HYR_AUDIO_MAX_BLOCK_FRAMES 8192u
#define HYR_AUDIO_PITCH_ONE_Q16 65536u

typedef enum HyrAudioStatus {
    HYR_AUDIO_OK = 0,
    HYR_AUDIO_INVALID,
    HYR_AUDIO_CAPACITY,
    HYR_AUDIO_BUSY,
    HYR_AUDIO_UNSUPPORTED
} HyrAudioStatus;

typedef enum HyrAudioFormat {
    HYR_AUDIO_PCM_S16 = 1,
    HYR_AUDIO_PCM_F32 = 2
} HyrAudioFormat;

typedef enum HyrAudioBus {
    HYR_AUDIO_BUS_MASTER = 0,
    HYR_AUDIO_BUS_MUSIC = 1,
    HYR_AUDIO_BUS_SFX = 2,
    HYR_AUDIO_BUS_VOICE = 3,
    HYR_AUDIO_BUS_AMBIENCE = 4,
    HYR_AUDIO_BUS_UI = 5,
    HYR_AUDIO_BUS_CINEMATIC = 6,
    HYR_AUDIO_BUS_AUX = 7
} HyrAudioBus;

typedef enum HyrAudioProfileId {
    HYR_AUDIO_PROFILE_NATIVE = 0,
    HYR_AUDIO_PROFILE_HANDHELD_8BIT,
    HYR_AUDIO_PROFILE_HOME_16BIT,
    HYR_AUDIO_PROFILE_OPTICAL_32BIT,
    HYR_AUDIO_PROFILE_EARLY_3D,
    HYR_AUDIO_PROFILE_MODERN,
    HYR_AUDIO_PROFILE_NEXTGEN
} HyrAudioProfileId;

typedef enum HyrAudioInterpolation {
    HYR_AUDIO_INTERPOLATE_NEAREST = 0,
    HYR_AUDIO_INTERPOLATE_LINEAR = 1
} HyrAudioInterpolation;

typedef struct HyrAudioConfig {
    uint32_t sample_rate_hz;
    uint32_t max_block_frames;
} HyrAudioConfig;

typedef struct HyrAudioProfile {
    uint32_t virtual_rate_hz;
    uint32_t lowpass_hz;
    uint16_t bit_depth;
    uint8_t channels;
    uint8_t interpolation;
    float drive;
    float stereo_width;
} HyrAudioProfile;

typedef struct HyrAudioClip {
    const void *samples;
    uint64_t frames;
    uint32_t sample_rate_hz;
    uint8_t channels;
    uint8_t format;
    uint16_t reserved;
} HyrAudioClip;

typedef struct HyrAudioPlayDesc {
    HyrAudioClip clip;
    uint32_t pitch_q16;
    float gain;
    float pan;
    uint8_t bus;
    uint8_t priority;
    uint8_t loop;
    uint8_t reserved;
} HyrAudioPlayDesc;

/* Caller-owned SPSC PCM ring. Input samples are interleaved float32 at the
 * engine output rate. The producer fills it off the audio thread; the engine
 * consumes it from exactly one active stream voice. */
typedef struct HyrAudioStream {
    float *samples;
    uint32_t capacity_frames;
    uint32_t channels;
    _Atomic uint32_t write_frame;
    _Atomic uint32_t read_frame;
    _Atomic uint32_t finished;
    _Atomic uint32_t claimed;
} HyrAudioStream;

typedef struct HyrAudioVoice {
    HyrAudioClip clip;
    HyrAudioStream *stream;
    uint64_t request_id;
    uint64_t cursor_q32;
    uint64_t step_q32;
    float gain;
    float gain_target;
    float gain_step;
    float pan;
    uint32_t gain_ramp_remaining;
    uint8_t release_when_silent;
    uint8_t active;
    uint8_t paused;
    uint8_t loop;
    uint8_t priority;
    uint8_t bus;
    uint8_t is_stream;
    uint16_t reserved;
} HyrAudioVoice;

typedef struct HyrAudioCommand {
    uint32_t type;
    uint32_t flags;
    uint64_t request_id;
    union {
        HyrAudioPlayDesc play;
        struct { HyrAudioStream *stream; float gain; float pan; uint8_t bus; uint8_t priority; } stream;
        struct { uint8_t bus; uint8_t muted; float gain; } bus;
        struct { float gain; uint32_t ramp_frames; uint8_t release_when_silent; } voice_gain;
        HyrAudioProfile profile;
    } data;
} HyrAudioCommand;

typedef struct HyrAudioStats {
    uint64_t rendered_frames;
    uint64_t stream_underruns;
    uint64_t voices_stolen;
    uint64_t voices_rejected;
    uint64_t clipped_samples;
    uint32_t active_voices;
    uint32_t queued_commands;
} HyrAudioStats;

typedef struct HyrAudio {
    uint32_t abi_version;
    uint32_t sample_rate_hz;
    uint32_t max_block_frames;
    HyrAudioVoice voices[HYR_AUDIO_MAX_VOICES];
    HyrAudioCommand commands[HYR_AUDIO_MAX_COMMANDS];
    _Atomic uint32_t command_write;
    _Atomic uint32_t command_read;
    _Atomic uint32_t rendered_frames;
    _Atomic uint32_t stream_underruns;
    _Atomic uint32_t voices_stolen;
    _Atomic uint32_t voices_rejected;
    _Atomic uint32_t clipped_samples;
    _Atomic uint32_t active_voice_count;
    uint64_t next_request_id;
    float bus_gain[HYR_AUDIO_BUS_COUNT];
    float bus_smooth_gain[HYR_AUDIO_BUS_COUNT];
    uint8_t bus_muted[HYR_AUDIO_BUS_COUNT];
    HyrAudioProfile profile;
    float filter_left;
    float filter_right;
    float limiter_gain;
    float held_left;
    float held_right;
    uint32_t rate_phase;
    uint32_t dither_state;
} HyrAudio;

HyrAudioStatus hyr_audio_init(HyrAudio *audio, HyrAudioConfig config);
HyrAudioStatus hyr_audio_profile_preset(HyrAudioProfileId id, uint32_t output_rate_hz, HyrAudioProfile *out);
HyrAudioStatus hyr_audio_set_profile(HyrAudio *audio, HyrAudioProfile profile);
HyrAudioStatus hyr_audio_play(HyrAudio *audio, HyrAudioPlayDesc desc, uint64_t *out_request_id);
HyrAudioStatus hyr_audio_play_stream(HyrAudio *audio, HyrAudioStream *stream, uint8_t bus,
                                    uint8_t priority, float gain, float pan,
                                    uint64_t *out_request_id);
HyrAudioStatus hyr_audio_stop(HyrAudio *audio, uint64_t request_id);
HyrAudioStatus hyr_audio_set_voice_gain(HyrAudio *audio, uint64_t request_id, float gain, uint32_t ramp_frames);
HyrAudioStatus hyr_audio_fade_out(HyrAudio *audio, uint64_t request_id, uint32_t release_frames);
HyrAudioStatus hyr_audio_pause(HyrAudio *audio, uint64_t request_id, uint8_t paused);
HyrAudioStatus hyr_audio_stop_all(HyrAudio *audio);
HyrAudioStatus hyr_audio_set_bus(HyrAudio *audio, uint8_t bus, float gain, uint8_t muted);
HyrAudioStatus hyr_audio_stream_init(HyrAudioStream *stream, float *storage,
                                     uint32_t capacity_frames, uint32_t channels);
HyrAudioStatus hyr_audio_stream_push(HyrAudioStream *stream, const float *interleaved,
                                     uint32_t frames, uint32_t *written_frames);
HyrAudioStatus hyr_audio_stream_finish(HyrAudioStream *stream);
/* Device callback entry point. Writes interleaved stereo float32. No allocation,
 * file/device I/O, mutexes, waits or callbacks are performed here. */
HyrAudioStatus hyr_audio_render_f32(HyrAudio *audio, float *stereo_output, uint32_t frames);
void hyr_audio_stats_read(const HyrAudio *audio, HyrAudioStats *out);

#ifdef __cplusplus
}
#endif
#endif
