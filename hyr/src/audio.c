#include "hyr/hyr_audio.h"

#include <limits.h>
#include <string.h>

static int16_t saturate_i16(int64_t value) {
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return (int16_t)value;
}

static int16_t sample_at(const HyrAudioClip *clip, uint64_t frame, uint32_t channel) {
    uint32_t source_channel = clip->channels == 1u ? 0u : channel;
    return clip->samples[(size_t)frame * clip->channels + source_channel];
}

static void deactivate_voice(HyrAudioVoice *voice) {
    uint32_t next_generation = voice->generation + 1u;
    memset(voice, 0, sizeof(*voice));
    voice->generation = next_generation == 0u ? UINT32_MAX : next_generation;
}

HyrAudioStatus hyr_audio_mixer_init(HyrAudioMixer *mixer, uint32_t sample_rate) {
    uint32_t index;
    if (mixer == NULL || sample_rate < 8000u ||
        sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE) return HYR_AUDIO_INVALID;
    memset(mixer, 0, sizeof(*mixer));
    mixer->sample_rate = sample_rate;
    mixer->voice_limit = HYR_AUDIO_MAX_VOICES;
    for (index = 0u; index < HYR_AUDIO_MAX_VOICES; ++index) {
        mixer->voices[index].generation = 1u;
    }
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
    if (mixer == NULL || clip == NULL || out_voice == NULL ||
        mixer->sample_rate == 0u || clip->samples == NULL ||
        clip->frame_count == 0u || clip->frame_count > UINT64_C(0x3fffffff) ||
        clip->sample_rate < 8000u || clip->sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        (clip->channels != 1u && clip->channels != 2u) ||
        clip->frame_count > SIZE_MAX / ((size_t)clip->channels * sizeof(int16_t)) ||
        volume_q15 < 0 || volume_q15 > 32767 ||
        pan_q15 < -32768 || pan_q15 > 32767 || looping > 1u) {
        return HYR_AUDIO_INVALID;
    }
    for (index = 0u; index < mixer->voice_limit; ++index) {
        HyrAudioVoice *voice = &mixer->voices[index];
        if (voice->active == 0u && voice->generation != UINT32_MAX) {
            uint32_t generation = voice->generation;
            memset(voice, 0, sizeof(*voice));
            voice->generation = generation == 0u ? 1u : generation;
            voice->clip = clip;
            voice->step_q32 = ((uint64_t)clip->sample_rate << 32) / mixer->sample_rate;
            if (voice->step_q32 == 0u) voice->step_q32 = 1u;
            voice->volume_q15 = volume_q15;
            voice->pan_q15 = pan_q15;
            voice->looping = looping;
            voice->active = 1u;
            *out_voice = (HyrAudioVoiceHandle){index, voice->generation};
            return HYR_AUDIO_OK;
        }
    }
    return HYR_AUDIO_CAPACITY;
}

static HyrAudioVoice *resolve_voice(HyrAudioMixer *mixer, HyrAudioVoiceHandle handle) {
    HyrAudioVoice *voice;
    if (mixer == NULL || handle.index >= mixer->voice_limit ||
        handle.generation == 0u) return NULL;
    voice = &mixer->voices[handle.index];
    if (voice->active != 1u || voice->generation != handle.generation) return NULL;
    return voice;
}

HyrAudioStatus hyr_audio_stop(HyrAudioMixer *mixer, HyrAudioVoiceHandle handle) {
    HyrAudioVoice *voice = resolve_voice(mixer, handle);
    uint32_t next_generation;
    if (voice == NULL) return HYR_AUDIO_STALE;
    next_generation = voice->generation + 1u;
    memset(voice, 0, sizeof(*voice));
    voice->generation = next_generation == 0u ? UINT32_MAX : next_generation;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_voice_set_mix(
    HyrAudioMixer *mixer,
    HyrAudioVoiceHandle handle,
    int32_t volume_q15,
    int32_t pan_q15) {
    HyrAudioVoice *voice = resolve_voice(mixer, handle);
    if (voice == NULL) return HYR_AUDIO_STALE;
    if (volume_q15 < 0 || volume_q15 > 32767 ||
        pan_q15 < -32768 || pan_q15 > 32767) return HYR_AUDIO_INVALID;
    voice->volume_q15 = volume_q15;
    voice->pan_q15 = pan_q15;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_mix_i16(
    HyrAudioMixer *mixer,
    int16_t *output_stereo,
    size_t frame_count) {
    size_t frame;
    uint32_t index;
    if (mixer == NULL || output_stereo == NULL || mixer->sample_rate == 0u ||
        mixer->voice_limit == 0u || mixer->voice_limit > HYR_AUDIO_MAX_VOICES) {
        return HYR_AUDIO_INVALID;
    }
    if (frame_count > SIZE_MAX / (2u * sizeof(int16_t))) return HYR_AUDIO_INVALID;

    for (frame = 0u; frame < frame_count; ++frame) {
        int64_t mix_left = 0;
        int64_t mix_right = 0;
        for (index = 0u; index < mixer->voice_limit; ++index) {
            HyrAudioVoice *voice = &mixer->voices[index];
            const HyrAudioClip *clip;
            uint64_t source_frame;
            uint64_t next_frame;
            uint32_t fraction;
            int64_t left_sample;
            int64_t right_sample;
            int64_t left_gain;
            int64_t right_gain;
            int32_t pan;

            if (voice->active != 1u || voice->clip == NULL) continue;
            clip = voice->clip;
            source_frame = voice->phase_q32 >> 32;
            if (source_frame >= clip->frame_count) {
                if (voice->looping != 0u) {
                    voice->phase_q32 %= clip->frame_count << 32;
                    source_frame = voice->phase_q32 >> 32;
                } else {
                    deactivate_voice(voice);
                    continue;
                }
            }
            next_frame = source_frame + 1u;
            if (next_frame >= clip->frame_count) {
                next_frame = voice->looping != 0u ? 0u : source_frame;
            }
            fraction = (uint32_t)((voice->phase_q32 >> 16) & UINT64_C(0xffff));
            left_sample = (int64_t)sample_at(clip, source_frame, 0u) *
                (65536u - fraction) +
                (int64_t)sample_at(clip, next_frame, 0u) * fraction;
            right_sample = (int64_t)sample_at(clip, source_frame, 1u) *
                (65536u - fraction) +
                (int64_t)sample_at(clip, next_frame, 1u) * fraction;
            left_sample /= 65536;
            right_sample /= 65536;

            pan = voice->pan_q15;
            left_gain = voice->volume_q15 *
                (pan > 0 ? 32768 - pan : 32768);
            right_gain = voice->volume_q15 *
                (pan < 0 ? 32768 + pan : 32768);
            left_sample = left_sample * left_gain / (INT64_C(32768) * 32768);
            right_sample = right_sample * right_gain / (INT64_C(32768) * 32768);
            mix_left += left_sample;
            mix_right += right_sample;

            if (UINT64_MAX - voice->phase_q32 < voice->step_q32) {
                deactivate_voice(voice);
            } else {
                voice->phase_q32 += voice->step_q32;
            }
        }
        output_stereo[frame * 2u] = saturate_i16(mix_left);
        output_stereo[frame * 2u + 1u] = saturate_i16(mix_right);
    }
    return HYR_AUDIO_OK;
}
