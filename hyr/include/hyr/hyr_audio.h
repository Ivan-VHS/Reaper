#ifndef HYR_AUDIO_H
#define HYR_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AUDIO_MAX_VOICES 32u
#define HYR_AUDIO_MAX_SAMPLE_RATE 192000u

typedef enum HyrAudioStatus {
    HYR_AUDIO_OK = 0,
    HYR_AUDIO_INVALID,
    HYR_AUDIO_CAPACITY,
    HYR_AUDIO_STALE,
    HYR_AUDIO_FINISHED
} HyrAudioStatus;

/* Interleaved signed PCM16 is borrowed, immutable, and owned by the caller. */
typedef struct HyrAudioClip {
    const int16_t *samples;
    uint64_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
} HyrAudioClip;

typedef struct HyrAudioVoiceHandle {
    uint32_t index;
    uint32_t generation;
} HyrAudioVoiceHandle;

typedef struct HyrAudioVoice {
    const HyrAudioClip *clip;
    uint64_t phase_q32;
    uint64_t step_q32;
    uint32_t generation;
    uint32_t active;
    int32_t volume_q15;
    int32_t pan_q15;
    uint32_t looping;
} HyrAudioVoice;

typedef struct HyrAudioMixer {
    uint32_t sample_rate;
    uint32_t voice_limit;
    HyrAudioVoice voices[HYR_AUDIO_MAX_VOICES];
} HyrAudioMixer;

HyrAudioStatus hyr_audio_mixer_init(HyrAudioMixer *mixer, uint32_t sample_rate);
HyrAudioStatus hyr_audio_play(
    HyrAudioMixer *mixer,
    const HyrAudioClip *clip,
    int32_t volume_q15,
    int32_t pan_q15,
    uint32_t looping,
    HyrAudioVoiceHandle *out_voice);
HyrAudioStatus hyr_audio_stop(HyrAudioMixer *mixer, HyrAudioVoiceHandle voice);
HyrAudioStatus hyr_audio_voice_set_mix(
    HyrAudioMixer *mixer,
    HyrAudioVoiceHandle voice,
    int32_t volume_q15,
    int32_t pan_q15);
/* Called by the host audio callback. Output is interleaved stereo PCM16. */
HyrAudioStatus hyr_audio_mix_i16(
    HyrAudioMixer *mixer,
    int16_t *output_stereo,
    size_t frame_count);

#ifdef __cplusplus
}
#endif
#endif
