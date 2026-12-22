#include "hyr/audio.h"

#include <math.h>
#include <stdatomic.h>
#include <string.h>

#define HYR_AUDIO_PI 3.14159265358979323846f
#define HYR_AUDIO_MAX_GAIN 4.0f
#define HYR_AUDIO_MIN_PITCH 0.25f
#define HYR_AUDIO_MAX_PITCH 4.0f
#define HYR_AUDIO_PROFILE_LIMIT_HZ 200000.0f

typedef enum HyrAudioCommandType {
    AUDIO_COMMAND_PLAY = 1,
    AUDIO_COMMAND_PLAY_STREAM,
    AUDIO_COMMAND_STOP,
    AUDIO_COMMAND_STOP_ALL,
    AUDIO_COMMAND_VOICE_GAIN,
    AUDIO_COMMAND_MASTER_GAIN,
    AUDIO_COMMAND_PROFILE
} HyrAudioCommandType;

typedef struct HyrAudioCommand {
    uint32_t type;
    uint32_t voice_id;
    union {
        struct {
            const HyrAudioClip *clip;
            HyrAudioStream *stream;
            HyrAudioVoiceParams params;
        } play;
        struct { uint32_t fade_frames; } stop;
        struct { float gain; uint32_t ramp_frames; } gain;
        struct { uint32_t profile; } profile;
    } data;
} HyrAudioCommand;

typedef struct HyrAudioVoice {
    const HyrAudioClip *clip;
    HyrAudioStream *stream;
    uint32_t source_kind;
    uint32_t id;
    uint32_t active;
    uint32_t flags;
    uint32_t stop_when_silent;
    double cursor;
    double step;
    float gain;
    float gain_target;
    float gain_step;
    uint32_t gain_ramp_left;
    float pan_left;
    float pan_right;
    float filter_alpha;
    float filter_left;
    float filter_right;
    float drive;
} HyrAudioVoice;

typedef struct HyrAudioState {
    uint32_t magic;
    uint32_t output_rate;
    uint32_t max_voices;
    _Atomic uint32_t command_write;
    _Atomic uint32_t command_read;
    _Atomic uint32_t next_voice_id;
    _Atomic uint32_t dropped_commands;
    HyrAudioCommand commands[HYR_AUDIO_COMMAND_CAPACITY];
    HyrAudioVoice voices[HYR_AUDIO_MAX_VOICES];
    uint32_t profile;
    HyrAudioProfileSpec profile_spec;
    float profile_phase;
    float held_left;
    float held_right;
    float profile_alpha;
    float profile_filter_left_a;
    float profile_filter_right_a;
    float profile_filter_left_b;
    float profile_filter_right_b;
    float master_gain;
    float master_gain_target;
    float master_gain_step;
    uint32_t master_ramp_left;
    uint32_t random_state;
    uint64_t rendered_frames;
    uint32_t stream_underruns;
} HyrAudioState;

typedef struct HyrAudioStreamState {
    uint32_t magic;
    float *storage;
    uint32_t capacity_frames;
    uint32_t mask;
    uint32_t sample_rate;
    uint32_t channels;
    _Atomic uint64_t write_frames;
    _Atomic uint64_t read_frames;
    _Atomic uint32_t finished;
    _Atomic uint32_t consumer_claimed;
} HyrAudioStreamState;

#define HYR_AUDIO_STREAM_MAGIC UINT32_C(0x48595354)
#define HYR_AUDIO_SOURCE_CLIP 1u
#define HYR_AUDIO_SOURCE_STREAM 2u
#define HYR_AUDIO_STATE_MAGIC UINT32_C(0x48594155)

_Static_assert(ATOMIC_INT_LOCK_FREE == 2,
               "HYR audio requires lock-free integer atomics on the target");
_Static_assert((HYR_AUDIO_COMMAND_CAPACITY & (HYR_AUDIO_COMMAND_CAPACITY - 1u)) == 0u,
               "audio command capacity must be a power of two");
_Static_assert(sizeof(HyrAudioState) <= HYR_AUDIO_STORAGE_BYTES,
               "increase HYR_AUDIO_STORAGE_BYTES for the internal state");
_Static_assert(sizeof(HyrAudioStreamState) <= HYR_AUDIO_STREAM_STORAGE_BYTES,
               "increase HYR_AUDIO_STREAM_STORAGE_BYTES for the stream state");

static HyrAudioState *audio_state(HyrAudioEngine *engine) {
    return engine == NULL ? NULL : (HyrAudioState *)(void *)engine->opaque;
}

static HyrAudioStreamState *stream_state(HyrAudioStream *stream) {
    return stream == NULL ? NULL : (HyrAudioStreamState *)(void *)stream->opaque;
}

static const HyrAudioStreamState *stream_state_const(const HyrAudioStream *stream) {
    return stream == NULL ? NULL :
        (const HyrAudioStreamState *)(const void *)stream->opaque;
}

static void deactivate_voice(HyrAudioVoice *voice) {
    if (voice->active != 0u && voice->source_kind == HYR_AUDIO_SOURCE_STREAM &&
        voice->stream != NULL) {
        HyrAudioStreamState *stream = stream_state(voice->stream);
        if (stream != NULL && stream->magic == HYR_AUDIO_STREAM_MAGIC)
            atomic_store_explicit(&stream->consumer_claimed, 0u, memory_order_release);
    }
    voice->active = 0u;
}

static const HyrAudioProfileSpec profile_specs[HYR_AUDIO_PROFILE_COUNT] = {
    { 48000u, 24u, 0u, 0u, 0u, 20000.0f, 1.00f }, /* studio */
    { 48000u, 24u, 0u, 0u, 0u, 22000.0f, 1.00f }, /* next generation */
    { 96000u, 24u, 0u, 0u, 0u, 40000.0f, 1.00f }, /* high fidelity */
    { 44100u, 16u, 0u, 1u, 0u, 18000.0f, 0.95f }, /* CD-era console */
    { 32000u, 16u, 0u, 1u, 0u, 14500.0f, 0.85f }, /* 16-bit console */
    { 22050u, 12u, 1u, 1u, 0u, 9500.0f, 0.00f }, /* arcade PCM */
    { 11025u, 8u, 1u, 1u, 0u, 5200.0f, 0.00f }  /* 8-bit portable */
};

static int profile_valid(HyrAudioProfile profile) {
    return (unsigned)profile < (unsigned)HYR_AUDIO_PROFILE_COUNT;
}

HyrAudioStatus hyr_audio_profile_get(HyrAudioProfile profile,
                                     HyrAudioProfileSpec *out_spec) {
    if (!profile_valid(profile) || out_spec == NULL) return HYR_AUDIO_INVALID;
    *out_spec = profile_specs[(unsigned)profile];
    return HYR_AUDIO_OK;
}

static float clamp_float(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float safe_sample(float value) {
    if (!isfinite(value)) return 0.0f;
    return clamp_float(value, -8.0f, 8.0f);
}

static float filter_coefficient(float cutoff_hz, uint32_t sample_rate) {
    float cutoff = clamp_float(cutoff_hz, 0.0f, (float)sample_rate * 0.45f);
    if (cutoff <= 0.0f) return 1.0f;
    return 1.0f - expf((-2.0f * HYR_AUDIO_PI * cutoff) / (float)sample_rate);
}

static void apply_profile(HyrAudioState *state, HyrAudioProfile profile) {
    state->profile = (uint32_t)profile;
    state->profile_spec = profile_specs[(unsigned)profile];
    state->profile_phase = 1.0f;
    state->held_left = 0.0f;
    state->held_right = 0.0f;
    state->profile_alpha = filter_coefficient(state->profile_spec.lowpass_hz,
                                              state->output_rate);
    state->profile_filter_left_a = 0.0f;
    state->profile_filter_right_a = 0.0f;
    state->profile_filter_left_b = 0.0f;
    state->profile_filter_right_b = 0.0f;
}

static HyrAudioStatus command_push(HyrAudioState *state,
                                   const HyrAudioCommand *command) {
    uint32_t write_index = atomic_load_explicit(&state->command_write,
                                                memory_order_relaxed);
    uint32_t read_index = atomic_load_explicit(&state->command_read,
                                               memory_order_acquire);
    if ((uint32_t)(write_index - read_index) >= HYR_AUDIO_COMMAND_CAPACITY) {
        (void)atomic_fetch_add_explicit(&state->dropped_commands, 1u,
                                        memory_order_relaxed);
        return HYR_AUDIO_QUEUE_FULL;
    }
    state->commands[write_index & (HYR_AUDIO_COMMAND_CAPACITY - 1u)] = *command;
    atomic_store_explicit(&state->command_write, write_index + 1u,
                          memory_order_release);
    return HYR_AUDIO_OK;
}

static int command_pop(HyrAudioState *state, HyrAudioCommand *out_command) {
    uint32_t read_index = atomic_load_explicit(&state->command_read,
                                               memory_order_relaxed);
    uint32_t write_index = atomic_load_explicit(&state->command_write,
                                                memory_order_acquire);
    if (read_index == write_index) return 0;
    *out_command = state->commands[read_index & (HYR_AUDIO_COMMAND_CAPACITY - 1u)];
    atomic_store_explicit(&state->command_read, read_index + 1u,
                          memory_order_release);
    return 1;
}

static HyrAudioVoice *find_voice(HyrAudioState *state, uint32_t voice_id) {
    uint32_t i;
    for (i = 0u; i < state->max_voices; ++i) {
        if (state->voices[i].active != 0u && state->voices[i].id == voice_id)
            return &state->voices[i];
    }
    return NULL;
}

static void set_voice_ramp(HyrAudioVoice *voice, float target, uint32_t frames) {
    voice->gain_target = target;
    voice->stop_when_silent = target == 0.0f ? voice->stop_when_silent : 0u;
    if (frames == 0u) {
        voice->gain = target;
        voice->gain_step = 0.0f;
        voice->gain_ramp_left = 0u;
    } else {
        voice->gain_step = (target - voice->gain) / (float)frames;
        voice->gain_ramp_left = frames;
    }
}

static void start_voice(HyrAudioState *state, const HyrAudioCommand *command) {
    uint32_t i;
    const HyrAudioClip *clip = command->data.play.clip;
    HyrAudioStream *stream = command->data.play.stream;
    const HyrAudioVoiceParams params = command->data.play.params;
    const uint32_t is_stream = command->type == AUDIO_COMMAND_PLAY_STREAM;
    const uint32_t source_rate = is_stream != 0u
        ? stream_state(stream)->sample_rate : clip->sample_rate;
    const uint32_t source_channels = is_stream != 0u
        ? stream_state(stream)->channels : (uint32_t)clip->channels;
    HyrAudioVoice *voice = NULL;
    for (i = 0u; i < state->max_voices; ++i) {
        if (state->voices[i].active == 0u) {
            voice = &state->voices[i];
            break;
        }
    }
    if (voice == NULL) {
        if (is_stream != 0u)
            atomic_store_explicit(&stream_state(stream)->consumer_claimed, 0u,
                                  memory_order_release);
        (void)atomic_fetch_add_explicit(&state->dropped_commands, 1u,
                                        memory_order_relaxed);
        return;
    }
    memset(voice, 0, sizeof(*voice));
    voice->clip = clip;
    voice->stream = stream;
    voice->source_kind = is_stream != 0u ? HYR_AUDIO_SOURCE_STREAM : HYR_AUDIO_SOURCE_CLIP;
    voice->id = command->voice_id;
    voice->active = 1u;
    voice->flags = params.flags;
    voice->step = ((double)source_rate / (double)state->output_rate) *
                  (double)params.pitch;
    voice->gain = 0.0f;
    voice->gain_target = params.gain;
    voice->gain_step = params.gain / 64.0f;
    voice->gain_ramp_left = 64u;
    voice->drive = params.drive;
    voice->pan_left = params.pan < 0.0f ? 1.0f : 1.0f - params.pan;
    voice->pan_right = params.pan > 0.0f ? 1.0f : 1.0f + params.pan;
    if (source_channels == 1u) {
        voice->pan_left = sqrtf((1.0f - params.pan) * 0.5f);
        voice->pan_right = sqrtf((1.0f + params.pan) * 0.5f);
    }
    voice->filter_alpha = params.lowpass_hz > 0.0f
        ? filter_coefficient(params.lowpass_hz, state->output_rate) : 1.0f;
}

static void process_commands(HyrAudioState *state) {
    HyrAudioCommand command;
    while (command_pop(state, &command)) {
        switch ((HyrAudioCommandType)command.type) {
        case AUDIO_COMMAND_PLAY:
        case AUDIO_COMMAND_PLAY_STREAM:
            start_voice(state, &command);
            break;
        case AUDIO_COMMAND_STOP: {
            HyrAudioVoice *voice = find_voice(state, command.voice_id);
            if (voice != NULL) {
                if (command.data.stop.fade_frames == 0u) {
                    deactivate_voice(voice);
                } else {
                    voice->stop_when_silent = 1u;
                    set_voice_ramp(voice, 0.0f, command.data.stop.fade_frames);
                }
            }
            break;
        }
        case AUDIO_COMMAND_STOP_ALL: {
            uint32_t i;
            for (i = 0u; i < state->max_voices; ++i) {
                HyrAudioVoice *voice = &state->voices[i];
                if (voice->active == 0u) continue;
                if (command.data.stop.fade_frames == 0u) {
                    deactivate_voice(voice);
                } else {
                    voice->stop_when_silent = 1u;
                    set_voice_ramp(voice, 0.0f, command.data.stop.fade_frames);
                }
            }
            break;
        }
        case AUDIO_COMMAND_VOICE_GAIN: {
            HyrAudioVoice *voice = find_voice(state, command.voice_id);
            if (voice != NULL) set_voice_ramp(voice,
                command.data.gain.gain, command.data.gain.ramp_frames);
            break;
        }
        case AUDIO_COMMAND_MASTER_GAIN:
            state->master_gain_target = command.data.gain.gain;
            if (command.data.gain.ramp_frames == 0u) {
                state->master_gain = state->master_gain_target;
                state->master_gain_step = 0.0f;
                state->master_ramp_left = 0u;
            } else {
                state->master_gain_step = (state->master_gain_target -
                    state->master_gain) / (float)command.data.gain.ramp_frames;
                state->master_ramp_left = command.data.gain.ramp_frames;
            }
            break;
        case AUDIO_COMMAND_PROFILE:
            apply_profile(state, (HyrAudioProfile)command.data.profile.profile);
            break;
        default:
            break;
        }
    }
}

static float read_clip_sample(const HyrAudioClip *clip, uint64_t frame,
                              uint8_t channel) {
    return safe_sample(clip->samples[(size_t)(frame * clip->channels + channel)]);
}

static int stream_read_sample(HyrAudioStreamState *stream, uint64_t frame,
                              uint32_t channel, float *out_sample) {
    uint64_t write_frame = atomic_load_explicit(&stream->write_frames,
                                                memory_order_acquire);
    uint64_t read_frame = atomic_load_explicit(&stream->read_frames,
                                               memory_order_relaxed);
    if (frame < read_frame || frame >= write_frame) return 0;
    *out_sample = safe_sample(stream->storage[
        (size_t)((frame & stream->mask) * stream->channels + channel)]);
    return 1;
}

static int voice_sample(HyrAudioState *state, HyrAudioVoice *voice,
                        float *out_left, float *out_right) {
    uint32_t channels;
    float fraction;
    float left_a, right_a, left_b, right_b;
    float left, right;

    if (voice->source_kind == HYR_AUDIO_SOURCE_STREAM) {
        HyrAudioStreamState *stream = stream_state(voice->stream);
        uint64_t read_frame = atomic_load_explicit(&stream->read_frames,
                                                   memory_order_relaxed);
        uint64_t write_frame = atomic_load_explicit(&stream->write_frames,
                                                    memory_order_acquire);
        uint64_t available = write_frame - read_frame;
        uint64_t needed = (uint64_t)floor(voice->cursor + voice->step) + 2u;
        uint64_t next_frame;
        double next_phase;
        uint64_t consumed;
        uint32_t ended = atomic_load_explicit(&stream->finished,
                                              memory_order_acquire);
        channels = stream->channels;
        if (available == 0u) {
            if (ended != 0u) deactivate_voice(voice);
            else if (state->stream_underruns != UINT32_MAX) ++state->stream_underruns;
            if (voice->active == 0u) return 0;
            left_a = 0.0f;
            right_a = 0.0f;
            left_b = 0.0f;
            right_b = 0.0f;
            left = 0.0f;
            right = 0.0f;
            goto process_voice_envelope;
        }
        if (ended == 0u && available < needed) {
            if (state->stream_underruns != UINT32_MAX) ++state->stream_underruns;
            left_a = 0.0f;
            right_a = 0.0f;
            left_b = 0.0f;
            right_b = 0.0f;
            left = 0.0f;
            right = 0.0f;
            goto process_voice_envelope;
        }
        next_frame = available > 1u ? read_frame + 1u : read_frame;
        if (stream_read_sample(stream, read_frame, 0u, &left_a) == 0) return 0;
        if (channels == 1u) {
            right_a = left_a;
            if (next_frame == read_frame) left_b = left_a;
            else if (stream_read_sample(stream, next_frame, 0u, &left_b) == 0)
                left_b = left_a;
            right_b = left_b;
        } else {
            if (stream_read_sample(stream, read_frame, 1u, &right_a) == 0) return 0;
            if (next_frame == read_frame) {
                left_b = left_a;
                right_b = right_a;
            } else {
                if (stream_read_sample(stream, next_frame, 0u, &left_b) == 0)
                    left_b = left_a;
                if (stream_read_sample(stream, next_frame, 1u, &right_b) == 0)
                    right_b = right_a;
            }
        }
        fraction = (float)voice->cursor;
        left = left_a + (left_b - left_a) * fraction;
        right = right_a + (right_b - right_a) * fraction;
        next_phase = voice->cursor + voice->step;
        consumed = (uint64_t)floor(next_phase);
        if (consumed > available) consumed = available;
        voice->cursor = next_phase - (double)consumed;
        if (consumed > 0u) {
            atomic_store_explicit(&stream->read_frames, read_frame + consumed,
                                  memory_order_release);
        }
        if (ended != 0u && available <= consumed) {
            voice->stop_when_silent = 2u;
        }
    } else {
        const HyrAudioClip *clip = voice->clip;
        uint64_t frame = (uint64_t)voice->cursor;
        uint64_t next = frame + 1u;
        channels = clip->channels;
        if (frame >= clip->frame_count) {
            if ((voice->flags & HYR_AUDIO_VOICE_LOOP) != 0u) {
                voice->cursor = fmod(voice->cursor, (double)clip->frame_count);
                frame = (uint64_t)voice->cursor;
                next = frame + 1u;
            } else {
                deactivate_voice(voice);
                return 0;
            }
        }
        if (next >= clip->frame_count) {
            next = (voice->flags & HYR_AUDIO_VOICE_LOOP) != 0u ? 0u : frame;
        }
        fraction = (float)(voice->cursor - (double)frame);
        left_a = read_clip_sample(clip, frame, 0u);
        left_b = read_clip_sample(clip, next, 0u);
        if (channels == 1u) {
            right_a = left_a;
            right_b = left_b;
        } else {
            right_a = read_clip_sample(clip, frame, 1u);
            right_b = read_clip_sample(clip, next, 1u);
        }
        left = left_a + (left_b - left_a) * fraction;
        right = right_a + (right_b - right_a) * fraction;
        voice->cursor += voice->step;
    }

process_voice_envelope:
    if (voice->drive > 0.0f) {
        float drive = 1.0f + voice->drive * 8.0f;
        left = tanhf(left * drive) / tanhf(drive);
        right = tanhf(right * drive) / tanhf(drive);
    }
    voice->filter_left += voice->filter_alpha * (left - voice->filter_left);
    voice->filter_right += voice->filter_alpha * (right - voice->filter_right);
    left = voice->filter_left;
    right = voice->filter_right;
    if (voice->gain_ramp_left > 0u) {
        voice->gain += voice->gain_step;
        --voice->gain_ramp_left;
        if (voice->gain_ramp_left == 0u) voice->gain = voice->gain_target;
    }
    left *= voice->gain;
    right *= voice->gain;
    left *= voice->pan_left;
    right *= voice->pan_right;
    *out_left = left;
    *out_right = right;
    if (voice->stop_when_silent == 1u && voice->gain_ramp_left == 0u &&
        voice->gain == 0.0f) deactivate_voice(voice);
    else if (voice->stop_when_silent == 2u) deactivate_voice(voice);
    (void)channels;
    return 1;
}
