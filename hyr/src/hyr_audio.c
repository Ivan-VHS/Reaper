#include "hyr/hyr_audio.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

static int clip_valid(const HyrAudioClip *clip) {
    if (clip == NULL || clip->samples == NULL ||
        clip->frame_count == 0u || clip->frame_count > UINT32_MAX ||
        clip->sample_rate == 0u || clip->sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        (clip->channels != 1u && clip->channels != 2u)) {
        return 0;
    }
    /* The clip is borrowed through size_t indexing, so validate its addressable
       sample count before multiplying frame and channel indices. */
    return clip->frame_count <=
        (uint64_t)(SIZE_MAX / ((size_t)clip->channels * sizeof(int16_t)));
}

static int pan_valid(int32_t pan_q15) {
    return pan_q15 >= INT16_MIN && pan_q15 <= INT16_MAX;
}

static int32_t sample_at(const HyrAudioClip *clip, uint64_t frame, uint32_t channel) {
    const size_t index = (size_t)frame * (size_t)clip->channels +
        (size_t)(clip->channels == 1u ? 0u : channel);
    return (int32_t)clip->samples[index];
}

static int32_t interpolate_sample(
    const HyrAudioClip *clip,
    uint64_t phase_q32,
    uint32_t channel,
    uint32_t looping) {
    const uint64_t frame = phase_q32 >> 32;
    const uint32_t fraction = (uint32_t)phase_q32;
    uint64_t next_frame = frame + 1u;
    const int32_t first = sample_at(clip, frame, channel);
    int32_t second;

    if (next_frame >= clip->frame_count) {
        next_frame = looping != 0u ? 0u : frame;
    }
    second = sample_at(clip, next_frame, channel);

    {
        const int64_t delta = (int64_t)second - (int64_t)first;
        const int64_t weighted = delta * (int64_t)fraction;
        return (int32_t)((int64_t)first + weighted / INT64_C(4294967296));
    }
}

static int32_t scale_q15(int32_t sample, int32_t gain_q15) {
    return (int32_t)(((int64_t)sample * (int64_t)gain_q15) / INT64_C(32767));
}

static int16_t saturate_i16(int64_t value) {
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return (int16_t)value;
}

static HyrAudioVoice *voice_lookup(
    HyrAudioMixer *mixer,
    HyrAudioVoiceHandle handle) {
    HyrAudioVoice *voice;
    if (mixer == NULL || handle.index >= mixer->voice_limit ||
        handle.index >= HYR_AUDIO_MAX_VOICES) {
        return NULL;
    }
    voice = &mixer->voices[handle.index];
    if (voice->active != 1u || voice->generation != handle.generation ||
        voice->generation == 0u) {
        return NULL;
    }
    return voice;
}

HyrAudioStatus hyr_audio_mixer_init(HyrAudioMixer *mixer, uint32_t sample_rate) {
    if (mixer == NULL || sample_rate == 0u ||
        sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE) {
        return HYR_AUDIO_INVALID;
    }
    memset(mixer, 0, sizeof(*mixer));
    mixer->sample_rate = sample_rate;
    mixer->voice_limit = HYR_AUDIO_MAX_VOICES;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_play(
    HyrAudioMixer *mixer,
    const HyrAudioClip *clip,
    int32_t volume_q15,
    int32_t pan_q15,
    uint32_t looping,
    HyrAudioVoiceHandle *out_voice) {
    uint32_t index;
    if (mixer == NULL || mixer->sample_rate == 0u ||
        mixer->sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        !clip_valid(clip) || out_voice == NULL ||
        volume_q15 < 0 || volume_q15 > INT16_MAX ||
        !pan_valid(pan_q15) || looping > 1u ||
        mixer->voice_limit == 0u ||
        mixer->voice_limit > HYR_AUDIO_MAX_VOICES) {
        return HYR_AUDIO_INVALID;
    }

    for (index = 0u; index < mixer->voice_limit; ++index) {
        HyrAudioVoice *voice = &mixer->voices[index];
        if (voice->active != 0u) continue;

        ++voice->generation;
        if (voice->generation == 0u) ++voice->generation;
        voice->clip = clip;
        voice->phase_q32 = 0u;
        voice->step_q32 =
            ((uint64_t)clip->sample_rate << 32) / (uint64_t)mixer->sample_rate;
        if (voice->step_q32 == 0u) voice->step_q32 = 1u;
        voice->active = 1u;
        voice->volume_q15 = volume_q15;
        voice->pan_q15 = pan_q15;
        voice->looping = looping;
        out_voice->index = index;
        out_voice->generation = voice->generation;
        return HYR_AUDIO_OK;
    }
    return HYR_AUDIO_CAPACITY;
}

HyrAudioStatus hyr_audio_stop(HyrAudioMixer *mixer, HyrAudioVoiceHandle handle) {
    HyrAudioVoice *voice = voice_lookup(mixer, handle);
    if (voice == NULL) return HYR_AUDIO_STALE;
    voice->active = 0u;
    voice->clip = NULL;
    voice->phase_q32 = 0u;
    voice->step_q32 = 0u;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_voice_set_mix(
    HyrAudioMixer *mixer,
    HyrAudioVoiceHandle handle,
    int32_t volume_q15,
    int32_t pan_q15) {
    HyrAudioVoice *voice = voice_lookup(mixer, handle);
    if (voice == NULL) return HYR_AUDIO_STALE;
    if (volume_q15 < 0 || volume_q15 > INT16_MAX || !pan_valid(pan_q15)) {
        return HYR_AUDIO_INVALID;
    }
    voice->volume_q15 = volume_q15;
    voice->pan_q15 = pan_q15;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_mix_i16(
    HyrAudioMixer *mixer,
    int16_t *output_stereo,
    size_t frame_count) {
    size_t frame_index;
    if (mixer == NULL || output_stereo == NULL ||
        mixer->sample_rate == 0u ||
        mixer->sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        mixer->voice_limit == 0u ||
        mixer->voice_limit > HYR_AUDIO_MAX_VOICES ||
        frame_count > SIZE_MAX / (2u * sizeof(int16_t))) {
        return HYR_AUDIO_INVALID;
    }

    memset(output_stereo, 0, frame_count * 2u * sizeof(int16_t));
    for (frame_index = 0u; frame_index < frame_count; ++frame_index) {
        int64_t mixed_left = 0;
        int64_t mixed_right = 0;
        uint32_t voice_index;

        for (voice_index = 0u; voice_index < mixer->voice_limit; ++voice_index) {
            HyrAudioVoice *voice = &mixer->voices[voice_index];
            const HyrAudioClip *clip;
            int32_t left;
            int32_t right;
            int32_t left_gain;
            int32_t right_gain;

            if (voice->active != 1u) continue;
            clip = voice->clip;
            if (!clip_valid(clip) || voice->phase_q32 >> 32 >= clip->frame_count) {
                if (clip_valid(clip) && voice->looping != 0u) {
                    const uint64_t loop_length = clip->frame_count << 32;
                    voice->phase_q32 %= loop_length;
                } else {
                    voice->active = 0u;
                    voice->clip = NULL;
                    continue;
                }
            }

            left = interpolate_sample(clip, voice->phase_q32, 0u, voice->looping);
            right = clip->channels == 1u
                ? left
                : interpolate_sample(clip, voice->phase_q32, 1u, voice->looping);

            left_gain = voice->volume_q15;
            right_gain = voice->volume_q15;
            if (voice->pan_q15 < 0) {
                right_gain = (int32_t)(
                    ((int64_t)right_gain * (INT64_C(32768) + voice->pan_q15)) /
                    INT64_C(32768));
            } else if (voice->pan_q15 > 0) {
                left_gain = (int32_t)(
                    ((int64_t)left_gain * (INT64_C(32767) - voice->pan_q15)) /
                    INT64_C(32767));
            }

            mixed_left += scale_q15(left, left_gain);
            mixed_right += scale_q15(right, right_gain);

            {
                const uint64_t loop_length = clip->frame_count << 32;
                if (voice->looping != 0u) {
                    /* Reduce the step before adding. A valid but unusually low
                       mixer rate can make step_q32 larger than uint64_t's safe
                       accumulation window over a long-running voice. */
                    const uint64_t step = voice->step_q32 % loop_length;
                    if (step != 0u && voice->phase_q32 >= loop_length - step) {
                        voice->phase_q32 -= loop_length - step;
                    } else {
                        voice->phase_q32 += step;
                    }
                } else if (voice->step_q32 >= loop_length - voice->phase_q32) {
                    voice->active = 0u;
                    voice->clip = NULL;
                } else {
                    voice->phase_q32 += voice->step_q32;
                }
            }
        }

        output_stereo[frame_index * 2u] = saturate_i16(mixed_left);
        output_stereo[frame_index * 2u + 1u] = saturate_i16(mixed_right);
    }
    return HYR_AUDIO_OK;
}
