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
        if (ended != 0u && read_frame + consumed >= write_frame) {
            /* Let the final sample ring out once, then retire the voice. */
            voice->stop_when_silent = 2u;
        }
    } else {
        const HyrAudioClip *clip = voice->clip;
        uint64_t frame_a;
        uint64_t frame_b;
        channels = clip->channels;
        if (voice->cursor >= (double)clip->frame_count) {
            if ((voice->flags & HYR_AUDIO_VOICE_LOOP) == 0u) {
                deactivate_voice(voice);
                return 0;
            }
            voice->cursor = fmod(voice->cursor, (double)clip->frame_count);
        }
        frame_a = (uint64_t)voice->cursor;
        frame_b = frame_a + 1u;
        if (frame_b >= clip->frame_count) {
            frame_b = (voice->flags & HYR_AUDIO_VOICE_LOOP) != 0u ? 0u : frame_a;
        }
        fraction = (float)(voice->cursor - (double)frame_a);
        if (channels == 1u) {
            left_a = read_clip_sample(clip, frame_a, 0u);
            left_b = read_clip_sample(clip, frame_b, 0u);
            left = left_a + (left_b - left_a) * fraction;
            right = left;
        } else {
            left_a = read_clip_sample(clip, frame_a, 0u);
            right_a = read_clip_sample(clip, frame_a, 1u);
            left_b = read_clip_sample(clip, frame_b, 0u);
            right_b = read_clip_sample(clip, frame_b, 1u);
            left = left_a + (left_b - left_a) * fraction;
            right = right_a + (right_b - right_a) * fraction;
        }
        voice->cursor += voice->step;
    }

process_voice_envelope:
    if (voice->gain_ramp_left != 0u) {
        voice->gain += voice->gain_step;
        --voice->gain_ramp_left;
        if (voice->gain_ramp_left == 0u) {
            voice->gain = voice->gain_target;
            if (voice->stop_when_silent == 1u && voice->gain == 0.0f) {
                deactivate_voice(voice);
                return 0;
            }
        }
    }

    left *= voice->gain;
    right *= voice->gain;
    if (voice->filter_alpha < 1.0f) {
        voice->filter_left += voice->filter_alpha * (left - voice->filter_left);
        voice->filter_right += voice->filter_alpha * (right - voice->filter_right);
        left = voice->filter_left;
        right = voice->filter_right;
    }
    if (voice->drive > 0.0f) {
        float amount = 1.0f + voice->drive;
        left = (left * amount) / (1.0f + voice->drive * fabsf(left));
        right = (right * amount) / (1.0f + voice->drive * fabsf(right));
    }
    *out_left = left * voice->pan_left;
    *out_right = right * voice->pan_right;
    if (voice->stop_when_silent == 2u) deactivate_voice(voice);
    return 1;
}

static uint32_t random_next(HyrAudioState *state) {
    state->random_state = state->random_state * UINT32_C(1664525) +
                          UINT32_C(1013904223);
    return state->random_state;
}

static float random_unit(HyrAudioState *state) {
    return (float)(random_next(state) >> 8) / 16777216.0f;
}

static float quantize_sample(HyrAudioState *state, float value, uint8_t bits,
                             uint8_t dither) {
    float levels;
    float step;
    float shaped = value;
    if (bits >= 24u) return clamp_float(value, -1.0f, 1.0f);
    levels = (float)((UINT32_C(1) << bits) - 1u);
    step = 2.0f / levels;
    if (dither != 0u) {
        shaped += (random_unit(state) - random_unit(state)) * step;
    }
    shaped = clamp_float(shaped, -1.0f, 1.0f);
    return clamp_float(roundf((shaped + 1.0f) / step) * step - 1.0f,
                       -1.0f, 1.0f);
}

static float limit_sample(float value) {
    float magnitude = fabsf(value);
    if (!isfinite(value)) return 0.0f;
    if (magnitude <= 0.95f) return value;
    magnitude = 1.0f - 0.05f / (1.0f + (magnitude - 0.95f) * 20.0f);
    return copysignf(magnitude, value);
}

HyrAudioStatus hyr_audio_engine_init(HyrAudioEngine *engine,
                                     const HyrAudioConfig *config) {
    HyrAudioState *state;
    if (engine == NULL || config == NULL ||
        config->output_sample_rate < 8000u ||
        config->output_sample_rate > 192000u ||
        config->max_voices == 0u || config->max_voices > HYR_AUDIO_MAX_VOICES ||
        !isfinite(config->master_gain) || config->master_gain < 0.0f ||
        config->master_gain > HYR_AUDIO_MAX_GAIN || !profile_valid(config->profile))
        return HYR_AUDIO_INVALID;
    memset(engine, 0, sizeof(*engine));
    state = audio_state(engine);
    state->magic = HYR_AUDIO_STATE_MAGIC;
    state->output_rate = config->output_sample_rate;
    state->max_voices = config->max_voices;
    atomic_init(&state->command_write, 0u);
    atomic_init(&state->command_read, 0u);
    atomic_init(&state->next_voice_id, 1u);
    atomic_init(&state->dropped_commands, 0u);
    state->master_gain = config->master_gain;
    state->master_gain_target = config->master_gain;
    state->random_state = UINT32_C(0x6d2b79f5);
    apply_profile(state, config->profile);
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_stream_init(HyrAudioStream *stream,
                                     float *storage,
                                     uint32_t capacity_frames,
                                     uint32_t sample_rate,
                                     uint8_t channels) {
    HyrAudioStreamState *source;
    if (stream == NULL || storage == NULL || capacity_frames < 2u ||
        (capacity_frames & (capacity_frames - 1u)) != 0u ||
        sample_rate < 8000u || sample_rate > 192000u ||
        (channels != 1u && channels != 2u) ||
        (size_t)capacity_frames > SIZE_MAX / ((size_t)channels * sizeof(float)))
        return HYR_AUDIO_INVALID;
    memset(stream, 0, sizeof(*stream));
    source = stream_state(stream);
    source->magic = HYR_AUDIO_STREAM_MAGIC;
    source->storage = storage;
    source->capacity_frames = capacity_frames;
    source->mask = capacity_frames - 1u;
    source->sample_rate = sample_rate;
    source->channels = channels;
    atomic_init(&source->write_frames, 0u);
    atomic_init(&source->read_frames, 0u);
    atomic_init(&source->finished, 0u);
    atomic_init(&source->consumer_claimed, 0u);
    if (atomic_is_lock_free(&source->write_frames) == 0 ||
        atomic_is_lock_free(&source->read_frames) == 0 ||
        atomic_is_lock_free(&source->finished) == 0 ||
        atomic_is_lock_free(&source->consumer_claimed) == 0)
        return HYR_AUDIO_INVALID;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_stream_write(HyrAudioStream *stream,
                                      const float *samples,
                                      uint32_t frame_count,
                                      uint32_t *out_written_frames) {
    HyrAudioStreamState *source = stream_state(stream);
    uint64_t write_frame;
    uint64_t read_frame;
    uint64_t used;
    uint32_t writable;
    uint32_t count;
    uint32_t frame;
    if (source == NULL || source->magic != HYR_AUDIO_STREAM_MAGIC ||
        out_written_frames == NULL || (frame_count != 0u && samples == NULL) ||
        atomic_load_explicit(&source->finished, memory_order_acquire) != 0u)
        return HYR_AUDIO_INVALID;
    write_frame = atomic_load_explicit(&source->write_frames, memory_order_relaxed);
    read_frame = atomic_load_explicit(&source->read_frames, memory_order_acquire);
    used = write_frame - read_frame;
    if (used > source->capacity_frames ||
        write_frame > UINT64_MAX - frame_count) return HYR_AUDIO_CAPACITY;
    writable = source->capacity_frames - (uint32_t)used;
    count = frame_count < writable ? frame_count : writable;
    for (frame = 0u; frame < count; ++frame) {
        uint32_t channel;
        size_t target = (size_t)(((write_frame + frame) & source->mask) * source->channels);
        size_t input = (size_t)frame * source->channels;
        for (channel = 0u; channel < source->channels; ++channel)
            source->storage[target + channel] = safe_sample(samples[input + channel]);
    }
    atomic_store_explicit(&source->write_frames, write_frame + count,
                          memory_order_release);
    *out_written_frames = count;
    return count == frame_count ? HYR_AUDIO_OK : HYR_AUDIO_BUFFER_SMALL;
}

HyrAudioStatus hyr_audio_stream_end(HyrAudioStream *stream) {
    HyrAudioStreamState *source = stream_state(stream);
    if (source == NULL || source->magic != HYR_AUDIO_STREAM_MAGIC)
        return HYR_AUDIO_INVALID;
    atomic_store_explicit(&source->finished, 1u, memory_order_release);
    return HYR_AUDIO_OK;
}

uint32_t hyr_audio_stream_buffered_frames(const HyrAudioStream *stream) {
    const HyrAudioStreamState *source = stream_state_const(stream);
    uint64_t write_frame;
    uint64_t read_frame;
    uint64_t available;
    if (source == NULL || source->magic != HYR_AUDIO_STREAM_MAGIC) return 0u;
    write_frame = atomic_load_explicit(&source->write_frames, memory_order_acquire);
    read_frame = atomic_load_explicit(&source->read_frames, memory_order_acquire);
    available = write_frame - read_frame;
    if (available > source->capacity_frames) return 0u;
    return (uint32_t)available;
}

static int clip_valid(const HyrAudioClip *clip) {
    return clip != NULL && clip->samples != NULL && clip->frame_count > 0u &&
           clip->frame_count <= (uint64_t)(SIZE_MAX / (2u * sizeof(float))) &&
           clip->sample_rate >= 8000u && clip->sample_rate <= 192000u &&
           (clip->channels == 1u || clip->channels == 2u);
}

static int params_valid(HyrAudioVoiceParams params, uint32_t output_rate) {
    return isfinite(params.gain) && params.gain >= 0.0f &&
           params.gain <= HYR_AUDIO_MAX_GAIN && isfinite(params.pitch) &&
           params.pitch >= HYR_AUDIO_MIN_PITCH && params.pitch <= HYR_AUDIO_MAX_PITCH &&
           isfinite(params.pan) && params.pan >= -1.0f && params.pan <= 1.0f &&
           isfinite(params.lowpass_hz) && params.lowpass_hz >= 0.0f &&
           params.lowpass_hz <= (float)output_rate * 0.5f &&
           isfinite(params.drive) && params.drive >= 0.0f && params.drive <= 8.0f &&
           (params.flags & ~((uint32_t)HYR_AUDIO_VOICE_LOOP)) == 0u;
}

HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine,
                              const HyrAudioClip *clip,
                              HyrAudioVoiceParams params,
                              HyrAudioVoiceId *out_voice_id) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    uint32_t voice_id;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC ||
        out_voice_id == NULL || !clip_valid(clip) ||
        !params_valid(params, state->output_rate)) return HYR_AUDIO_INVALID;
    voice_id = atomic_fetch_add_explicit(&state->next_voice_id, 1u,
                                         memory_order_relaxed);
    if (voice_id == 0u) {
        voice_id = atomic_fetch_add_explicit(&state->next_voice_id, 1u,
                                             memory_order_relaxed);
    }
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_PLAY;
    command.voice_id = voice_id;
    command.data.play.clip = clip;
    command.data.play.stream = NULL;
    command.data.play.params = params;
    if (command_push(state, &command) != HYR_AUDIO_OK) return HYR_AUDIO_QUEUE_FULL;
    *out_voice_id = voice_id;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_play_stream(HyrAudioEngine *engine,
                                     HyrAudioStream *stream,
                                     HyrAudioVoiceParams params,
                                     HyrAudioVoiceId *out_voice_id) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioStreamState *source = stream_state(stream);
    HyrAudioCommand command;
    uint32_t voice_id;
    uint32_t expected = 0u;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC ||
        source == NULL || source->magic != HYR_AUDIO_STREAM_MAGIC ||
        out_voice_id == NULL || !params_valid(params, state->output_rate) ||
        atomic_load_explicit(&source->finished, memory_order_acquire) != 0u)
        return HYR_AUDIO_INVALID;
    if (!atomic_compare_exchange_strong_explicit(&source->consumer_claimed,
            &expected, 1u, memory_order_acq_rel, memory_order_acquire))
        return HYR_AUDIO_CAPACITY;
    voice_id = atomic_fetch_add_explicit(&state->next_voice_id, 1u,
                                         memory_order_relaxed);
    if (voice_id == 0u) {
        voice_id = atomic_fetch_add_explicit(&state->next_voice_id, 1u,
                                             memory_order_relaxed);
    }
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_PLAY_STREAM;
    command.voice_id = voice_id;
    command.data.play.stream = stream;
    command.data.play.params = params;
    if (command_push(state, &command) != HYR_AUDIO_OK) {
        atomic_store_explicit(&source->consumer_claimed, 0u, memory_order_release);
        return HYR_AUDIO_QUEUE_FULL;
    }
    *out_voice_id = voice_id;
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine,
                              HyrAudioVoiceId voice_id,
                              uint32_t fade_frames) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC || voice_id == 0u)
        return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_STOP;
    command.voice_id = voice_id;
    command.data.stop.fade_frames = fade_frames;
    return command_push(state, &command);
}

HyrAudioStatus hyr_audio_stop_all(HyrAudioEngine *engine, uint32_t fade_frames) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_STOP_ALL;
    command.data.stop.fade_frames = fade_frames;
    return command_push(state, &command);
}

HyrAudioStatus hyr_audio_set_voice_gain(HyrAudioEngine *engine,
                                        HyrAudioVoiceId voice_id,
                                        float gain,
                                        uint32_t ramp_frames) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC || voice_id == 0u ||
        !isfinite(gain) || gain < 0.0f || gain > HYR_AUDIO_MAX_GAIN)
        return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_VOICE_GAIN;
    command.voice_id = voice_id;
    command.data.gain.gain = gain;
    command.data.gain.ramp_frames = ramp_frames;
    return command_push(state, &command);
}

HyrAudioStatus hyr_audio_set_master_gain(HyrAudioEngine *engine,
                                        float gain,
                                        uint32_t ramp_frames) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC ||
        !isfinite(gain) || gain < 0.0f || gain > HYR_AUDIO_MAX_GAIN)
        return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_MASTER_GAIN;
    command.data.gain.gain = gain;
    command.data.gain.ramp_frames = ramp_frames;
    return command_push(state, &command);
}

HyrAudioStatus hyr_audio_set_profile(HyrAudioEngine *engine,
                                     HyrAudioProfile profile) {
    HyrAudioState *state = audio_state(engine);
    HyrAudioCommand command;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC || !profile_valid(profile))
        return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_PROFILE;
    command.data.profile.profile = (uint32_t)profile;
    return command_push(state, &command);
}

HyrAudioStatus hyr_audio_render(HyrAudioEngine *engine,
                                float *stereo_output,
                                uint32_t frame_count,
                                HyrAudioStats *out_stats) {
    HyrAudioState *state = audio_state(engine);
    uint32_t frame;
    uint32_t active_count = 0u;
    float peak = 0.0f;
    if (state == NULL || state->magic != HYR_AUDIO_STATE_MAGIC ||
        stereo_output == NULL || out_stats == NULL || frame_count == 0u)
        return HYR_AUDIO_INVALID;

    process_commands(state);
    for (frame = 0u; frame < frame_count; ++frame) {
        float left = 0.0f;
        float right = 0.0f;
        uint32_t voice_index;
        for (voice_index = 0u; voice_index < state->max_voices; ++voice_index) {
            HyrAudioVoice *voice = &state->voices[voice_index];
            float voice_left = 0.0f;
            float voice_right = 0.0f;
            if (voice->active == 0u) continue;
            if (voice_sample(state, voice, &voice_left, &voice_right)) {
                left += voice_left;
                right += voice_right;
            }
        }

        if (state->master_ramp_left != 0u) {
            state->master_gain += state->master_gain_step;
            --state->master_ramp_left;
            if (state->master_ramp_left == 0u)
                state->master_gain = state->master_gain_target;
        }
        left *= state->master_gain;
        right *= state->master_gain;

        if (state->profile_spec.mono != 0u) {
            float mono = (left + right) * 0.5f;
            left = mono;
            right = mono;
        } else if (state->profile_spec.stereo_width != 1.0f) {
            float mid = (left + right) * 0.5f;
            float side = (left - right) * 0.5f * state->profile_spec.stereo_width;
            left = mid + side;
            right = mid - side;
        }

        state->profile_phase += (float)state->profile_spec.target_sample_rate /
                                (float)state->output_rate;
        if (state->profile_phase >= 1.0f) {
            state->profile_phase -= floorf(state->profile_phase);
            state->held_left = left;
            state->held_right = right;
        }
        left = state->held_left;
        right = state->held_right;

        if (state->profile_alpha < 1.0f) {
            state->profile_filter_left_a += state->profile_alpha *
                (left - state->profile_filter_left_a);
            state->profile_filter_right_a += state->profile_alpha *
                (right - state->profile_filter_right_a);
            state->profile_filter_left_b += state->profile_alpha *
                (state->profile_filter_left_a - state->profile_filter_left_b);
            state->profile_filter_right_b += state->profile_alpha *
                (state->profile_filter_right_a - state->profile_filter_right_b);
            left = state->profile_filter_left_b;
            right = state->profile_filter_right_b;
        }

        left = quantize_sample(state, left, state->profile_spec.bit_depth,
                               state->profile_spec.dither);
        if (state->profile_spec.mono != 0u) {
            right = left;
        } else {
            right = quantize_sample(state, right, state->profile_spec.bit_depth,
                                    state->profile_spec.dither);
        }
        left = limit_sample(left);
        right = limit_sample(right);
        stereo_output[(size_t)frame * 2u] = left;
        stereo_output[(size_t)frame * 2u + 1u] = right;
        if (fabsf(left) > peak) peak = fabsf(left);
        if (fabsf(right) > peak) peak = fabsf(right);
    }

    for (frame = 0u; frame < state->max_voices; ++frame) {
        if (state->voices[frame].active != 0u) ++active_count;
    }
    if (UINT64_MAX - state->rendered_frames < frame_count)
        state->rendered_frames = UINT64_MAX;
    else
        state->rendered_frames += frame_count;
    {
        uint32_t write_index = atomic_load_explicit(&state->command_write,
                                                    memory_order_acquire);
        uint32_t read_index = atomic_load_explicit(&state->command_read,
                                                   memory_order_acquire);
        out_stats->rendered_frames = state->rendered_frames;
        out_stats->active_voices = active_count;
        out_stats->queued_commands = (uint32_t)(write_index - read_index);
        out_stats->dropped_commands = atomic_load_explicit(&state->dropped_commands,
                                                           memory_order_relaxed);
        out_stats->peak = peak;
        out_stats->stream_underruns = state->stream_underruns;
    }
    return HYR_AUDIO_OK;
}
