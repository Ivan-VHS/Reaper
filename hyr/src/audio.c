#include "hyr/audio.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#define AUDIO_COMMAND_PLAY 1u
#define AUDIO_COMMAND_STOP 2u
#define AUDIO_COMMAND_VOICE_SET 3u
#define AUDIO_COMMAND_BUS_SET 4u
#define AUDIO_COMMAND_PROFILE_SET 5u
#define AUDIO_RAMP_FRAMES 64u
#define AUDIO_PI 3.14159265358979323846f
#define AUDIO_Q16_ONE UINT32_C(65536)
#define AUDIO_COMMAND_MASK (HYR_AUDIO_COMMAND_CAPACITY - 1u)

_Static_assert((HYR_AUDIO_COMMAND_CAPACITY & AUDIO_COMMAND_MASK) == 0u,
               "audio command capacity must be a power of two");

static bool finite_between(float value, float minimum, float maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static uint32_t pitch_to_q16(float pitch) {
    return (uint32_t)(pitch * (float)AUDIO_Q16_ONE + 0.5f);
}

static void pan_coefficients(float pan, float *left, float *right) {
    *left = pan > 0.0f ? 1.0f - pan : 1.0f;
    *right = pan < 0.0f ? 1.0f + pan : 1.0f;
}

static uint64_t calculate_step(uint32_t source_rate, uint32_t output_rate,
                               uint32_t pitch_q16) {
    uint64_t base = ((uint64_t)source_rate << 32u) / output_rate;
    return (base * (uint64_t)pitch_q16) >> 16u;
}

static HyrAudioStatus enqueue(HyrAudioEngine *engine,
                              const HyrAudioCommand *command) {
    uint32_t write_index;
    uint32_t read_index;

    if (engine == NULL || command == NULL || engine->config.sample_rate == 0u) {
        return HYR_AUDIO_INVALID;
    }

    write_index = atomic_load_explicit(&engine->command_write, memory_order_relaxed);
    read_index = atomic_load_explicit(&engine->command_read, memory_order_acquire);
    if ((uint32_t)(write_index - read_index) >= HYR_AUDIO_COMMAND_CAPACITY) {
        (void)atomic_fetch_add_explicit(&engine->commands_dropped, 1u,
                                        memory_order_relaxed);
        return HYR_AUDIO_QUEUE_FULL;
    }

    engine->commands[write_index & AUDIO_COMMAND_MASK] = *command;
    atomic_store_explicit(&engine->command_write, write_index + 1u,
                          memory_order_release);
    return HYR_AUDIO_OK;
}

static void set_gain_ramp(float current, float target, uint32_t frames,
                          float *step, uint32_t *remaining) {
    if (frames == 0u) {
        *step = 0.0f;
        *remaining = 0u;
    } else {
        *step = (target - current) / (float)frames;
        *remaining = frames;
    }
}

HyrAudioStatus hyr_audio_init(HyrAudioEngine *engine, HyrAudioConfig config) {
    size_t i;
    if (engine == NULL || config.sample_rate < HYR_AUDIO_MIN_SAMPLE_RATE ||
        config.sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        config.max_frames == 0u || config.max_frames > HYR_AUDIO_MAX_FRAMES ||
        config.max_voices == 0u || config.max_voices > HYR_AUDIO_MAX_VOICES ||
        (config.output_channels != 1u && config.output_channels != 2u)) {
        return HYR_AUDIO_INVALID;
    }

    memset(engine, 0, sizeof(*engine));
    engine->config = config;
    atomic_init(&engine->command_write, 0u);
    atomic_init(&engine->command_read, 0u);
    atomic_init(&engine->rendered_frames, 0u);
    atomic_init(&engine->voices_started, 0u);
    atomic_init(&engine->commands_dropped, 0u);
    atomic_init(&engine->invalid_commands, 0u);
    if (!atomic_is_lock_free(&engine->command_write) ||
        !atomic_is_lock_free(&engine->command_read) ||
        !atomic_is_lock_free(&engine->rendered_frames) ||
        !atomic_is_lock_free(&engine->voices_started) ||
        !atomic_is_lock_free(&engine->commands_dropped) ||
        !atomic_is_lock_free(&engine->invalid_commands)) {
        return HYR_AUDIO_UNSUPPORTED;
    }
    engine->profile_update_rate_hz = config.sample_rate;
    engine->profile_bit_depth = 32u;
    engine->profile_master_gain = 1.0f;
    for (i = 0u; i < HYR_AUDIO_MAX_BUSES; ++i) {
        engine->buses[i].gain = 1.0f;
        engine->buses[i].gain_target = 1.0f;
    }
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine, HyrAudioClip clip,
                              HyrAudioPlayParams params) {
    HyrAudioCommand command;
    float pan_left;
    float pan_right;

    if (engine == NULL || clip.samples == NULL || clip.frame_count == 0u ||
        clip.sample_rate < HYR_AUDIO_MIN_SAMPLE_RATE ||
        clip.sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        (clip.channels != 1u && clip.channels != 2u) || clip.loop > 1u ||
        (size_t)clip.frame_count > SIZE_MAX / ((size_t)clip.channels * sizeof(float)) ||
        params.voice_id >= engine->config.max_voices ||
        params.bus_id >= HYR_AUDIO_MAX_BUSES ||
        !finite_between(params.gain, 0.0f, 4.0f) ||
        !finite_between(params.pitch, 0.25f, 4.0f) ||
        !finite_between(params.pan, -1.0f, 1.0f)) {
        return HYR_AUDIO_INVALID;
    }

    pan_coefficients(params.pan, &pan_left, &pan_right);
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_PLAY;
    command.id = params.voice_id;
    command.data.play.clip = clip;
    command.data.play.bus_id = params.bus_id;
    command.data.play.pitch_q16 = pitch_to_q16(params.pitch);
    command.data.play.gain = params.gain;
    command.data.play.pan_left = pan_left;
    command.data.play.pan_right = pan_right;
    return enqueue(engine, &command);
}

HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine, uint32_t voice_id,
                              uint32_t fade_frames) {
    HyrAudioCommand command;
    if (engine == NULL || voice_id >= engine->config.max_voices ||
        fade_frames > engine->config.max_frames * 16u) {
        return HYR_AUDIO_INVALID;
    }
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_STOP;
    command.id = voice_id;
    command.data.stop.fade_frames = fade_frames;
    return enqueue(engine, &command);
}

HyrAudioStatus hyr_audio_voice_set(HyrAudioEngine *engine, uint32_t voice_id,
                                   float gain, float pitch, float pan) {
    HyrAudioCommand command;
    float pan_left;
    float pan_right;

    if (engine == NULL || voice_id >= engine->config.max_voices ||
        !finite_between(gain, 0.0f, 4.0f) ||
        !finite_between(pitch, 0.25f, 4.0f) ||
        !finite_between(pan, -1.0f, 1.0f)) {
        return HYR_AUDIO_INVALID;
    }
    pan_coefficients(pan, &pan_left, &pan_right);
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_VOICE_SET;
    command.id = voice_id;
    command.data.voice.pitch_q16 = pitch_to_q16(pitch);
    command.data.voice.gain = gain;
    command.data.voice.pan_left = pan_left;
    command.data.voice.pan_right = pan_right;
    return enqueue(engine, &command);
}

HyrAudioStatus hyr_audio_bus_set(HyrAudioEngine *engine, uint32_t bus_id,
                                 float gain, uint32_t mute, uint32_t solo) {
    HyrAudioCommand command;
    if (engine == NULL || bus_id >= HYR_AUDIO_MAX_BUSES ||
        !finite_between(gain, 0.0f, 4.0f) || mute > 1u || solo > 1u) {
        return HYR_AUDIO_INVALID;
    }
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_BUS_SET;
    command.id = bus_id;
    command.data.bus.gain = gain;
    command.data.bus.mute = mute;
    command.data.bus.solo = solo;
    return enqueue(engine, &command);
}

HyrAudioStatus hyr_audio_profile_set(HyrAudioEngine *engine,
                                     HyrAudioProfile profile) {
    HyrAudioCommand command;
    float coefficient = 0.0f;
    if (engine == NULL || profile.update_rate_hz < HYR_AUDIO_MIN_SAMPLE_RATE ||
        profile.update_rate_hz > engine->config.sample_rate ||
        (profile.bit_depth != 8u && profile.bit_depth != 16u &&
         profile.bit_depth != 24u && profile.bit_depth != 32u) ||
        !finite_between(profile.master_gain, 0.0f, 4.0f) ||
        !finite_between(profile.lowpass_hz, 0.0f,
                        (float)profile.update_rate_hz * 0.49f) ||
        !finite_between(profile.saturation, 0.0f, 4.0f)) {
        return HYR_AUDIO_INVALID;
    }
    if (profile.lowpass_hz > 0.0f) {
        coefficient = 1.0f - expf((-2.0f * AUDIO_PI * profile.lowpass_hz) /
                                  (float)profile.update_rate_hz);
    }
    memset(&command, 0, sizeof(command));
    command.type = AUDIO_COMMAND_PROFILE_SET;
    command.data.profile.update_rate_hz = profile.update_rate_hz;
    command.data.profile.bit_depth = profile.bit_depth;
    command.data.profile.master_gain = profile.master_gain;
    command.data.profile.lowpass_hz = profile.lowpass_hz;
    command.data.profile.lowpass_coefficient = coefficient;
    command.data.profile.saturation = profile.saturation;
    return enqueue(engine, &command);
}

static void apply_command(HyrAudioEngine *engine, const HyrAudioCommand *command) {
    if (command->type == AUDIO_COMMAND_PLAY) {
        HyrAudioVoiceState *voice;
        const HyrAudioClip *clip;
        if (command->id >= engine->config.max_voices ||
            command->data.play.bus_id >= HYR_AUDIO_MAX_BUSES) {
            (void)atomic_fetch_add_explicit(&engine->invalid_commands, 1u,
                                            memory_order_relaxed);
            return;
        }
        voice = &engine->voices[command->id];
        clip = &command->data.play.clip;
        memset(voice, 0, sizeof(*voice));
        voice->samples = clip->samples;
        voice->frame_count = clip->frame_count;
        voice->sample_rate = clip->sample_rate;
        voice->channels = clip->channels;
        voice->loop = clip->loop;
        voice->bus_id = command->data.play.bus_id;
        voice->pitch_q16 = command->data.play.pitch_q16;
        voice->step_q32 = calculate_step(clip->sample_rate,
                                         engine->profile_update_rate_hz,
                                         voice->pitch_q16);
        voice->gain_target = command->data.play.gain;
        voice->gain = 0.0f;
        voice->pan_left = command->data.play.pan_left;
        voice->pan_right = command->data.play.pan_right;
        voice->active = 1u;
        set_gain_ramp(voice->gain, voice->gain_target, AUDIO_RAMP_FRAMES,
                      &voice->gain_step, &voice->ramp_remaining);
        (void)atomic_fetch_add_explicit(&engine->voices_started, 1u,
                                        memory_order_relaxed);
    } else if (command->type == AUDIO_COMMAND_STOP) {
        HyrAudioVoiceState *voice;
        if (command->id >= engine->config.max_voices) {
            (void)atomic_fetch_add_explicit(&engine->invalid_commands, 1u,
                                            memory_order_relaxed);
            return;
        }
        voice = &engine->voices[command->id];
        if (voice->active != 0u) {
            uint32_t fade = command->data.stop.fade_frames;
            if (fade == 0u) {
                voice->active = 0u;
            } else {
                voice->gain_target = 0.0f;
                voice->stop_when_silent = 1u;
                set_gain_ramp(voice->gain, 0.0f, fade,
                              &voice->gain_step, &voice->ramp_remaining);
            }
        }
    } else if (command->type == AUDIO_COMMAND_VOICE_SET) {
        HyrAudioVoiceState *voice;
        if (command->id >= engine->config.max_voices) {
            (void)atomic_fetch_add_explicit(&engine->invalid_commands, 1u,
                                            memory_order_relaxed);
            return;
        }
        voice = &engine->voices[command->id];
        if (voice->active != 0u) {
            voice->pitch_q16 = command->data.voice.pitch_q16;
            voice->step_q32 = calculate_step(voice->sample_rate,
                                             engine->profile_update_rate_hz,
                                             voice->pitch_q16);
            voice->gain_target = command->data.voice.gain;
            voice->pan_left = command->data.voice.pan_left;
            voice->pan_right = command->data.voice.pan_right;
            voice->stop_when_silent = 0u;
            set_gain_ramp(voice->gain, voice->gain_target, AUDIO_RAMP_FRAMES,
                          &voice->gain_step, &voice->ramp_remaining);
        }
    } else if (command->type == AUDIO_COMMAND_BUS_SET) {
        HyrAudioBusState *bus;
        if (command->id >= HYR_AUDIO_MAX_BUSES) {
            (void)atomic_fetch_add_explicit(&engine->invalid_commands, 1u,
                                            memory_order_relaxed);
            return;
        }
        bus = &engine->buses[command->id];
        bus->gain_target = command->data.bus.gain;
        set_gain_ramp(bus->gain, bus->gain_target, AUDIO_RAMP_FRAMES,
                      &bus->gain_step, &bus->ramp_remaining);
        bus->mute = command->data.bus.mute;
        bus->solo = command->data.bus.solo;
    } else if (command->type == AUDIO_COMMAND_PROFILE_SET) {
        engine->profile_update_rate_hz = command->data.profile.update_rate_hz;
        engine->profile_bit_depth = command->data.profile.bit_depth;
        engine->profile_master_gain = command->data.profile.master_gain;
        engine->profile_lowpass_hz = command->data.profile.lowpass_hz;
        engine->profile_lowpass_coefficient = command->data.profile.lowpass_coefficient;
        engine->profile_saturation = command->data.profile.saturation;
        engine->profile_phase = engine->config.sample_rate -
                                engine->profile_update_rate_hz;
        {
            uint32_t voice_id;
            for (voice_id = 0u; voice_id < engine->config.max_voices; ++voice_id) {
                HyrAudioVoiceState *voice = &engine->voices[voice_id];
                if (voice->active != 0u) {
                    voice->step_q32 = calculate_step(voice->sample_rate,
                        engine->profile_update_rate_hz, voice->pitch_q16);
                }
            }
        }
    } else {
        (void)atomic_fetch_add_explicit(&engine->invalid_commands, 1u,
                                        memory_order_relaxed);
    }
}

static void consume_commands(HyrAudioEngine *engine) {
    uint32_t read_index = atomic_load_explicit(&engine->command_read,
                                               memory_order_relaxed);
    uint32_t write_index = atomic_load_explicit(&engine->command_write,
                                                memory_order_acquire);
    while (read_index != write_index) {
        const HyrAudioCommand command =
            engine->commands[read_index & AUDIO_COMMAND_MASK];
        apply_command(engine, &command);
        ++read_index;
    }
    atomic_store_explicit(&engine->command_read, read_index, memory_order_release);
}

static float read_sample(const HyrAudioVoiceState *voice, uint32_t frame,
                         uint32_t channel) {
    size_t index = (size_t)frame * voice->channels + channel;
    float sample = voice->samples[index];
    return isfinite(sample) ? sample : 0.0f;
}

static void mix_one_frame(HyrAudioEngine *engine, float *left, float *right,
                          bool any_solo) {
    float bus_left[HYR_AUDIO_MAX_BUSES] = {0.0f};
    float bus_right[HYR_AUDIO_MAX_BUSES] = {0.0f};
    uint32_t voice_id;
    uint32_t bus_id;
    float mix_l = 0.0f;
    float mix_r = 0.0f;

    for (voice_id = 0u; voice_id < engine->config.max_voices; ++voice_id) {
        HyrAudioVoiceState *voice = &engine->voices[voice_id];
        uint32_t source_frame;
        uint32_t next_frame;
        float fraction;
        float source_l;
        float source_r;
        float gain;
        if (voice->active == 0u) {
            continue;
        }
        source_frame = (uint32_t)(voice->phase_q32 >> 32u);
        if (source_frame >= voice->frame_count) {
            if (voice->loop != 0u) {
                voice->phase_q32 %= (uint64_t)voice->frame_count << 32u;
                source_frame = (uint32_t)(voice->phase_q32 >> 32u);
            } else {
                voice->active = 0u;
                continue;
            }
        }
        next_frame = source_frame + 1u;
        if (next_frame >= voice->frame_count) {
            next_frame = voice->loop != 0u ? 0u : source_frame;
        }
        fraction = (float)(uint32_t)voice->phase_q32 / 4294967296.0f;
        source_l = read_sample(voice, source_frame, 0u);
        source_l += (read_sample(voice, next_frame, 0u) - source_l) * fraction;
        if (voice->channels == 2u) {
            source_r = read_sample(voice, source_frame, 1u);
            source_r += (read_sample(voice, next_frame, 1u) - source_r) * fraction;
        } else {
            source_r = source_l;
        }
        if (voice->ramp_remaining != 0u) {
            voice->gain += voice->gain_step;
            --voice->ramp_remaining;
            if (voice->ramp_remaining == 0u) {
                voice->gain = voice->gain_target;
                if (voice->stop_when_silent != 0u && voice->gain_target == 0.0f) {
                    voice->active = 0u;
                }
            }
        }
        gain = voice->gain;
        if (voice->active != 0u && voice->bus_id < HYR_AUDIO_MAX_BUSES) {
            bus_left[voice->bus_id] += source_l * gain * voice->pan_left;
            bus_right[voice->bus_id] += source_r * gain * voice->pan_right;
        }
        if (voice->loop != 0u) {
            uint64_t loop_size = (uint64_t)voice->frame_count << 32u;
            uint64_t step = voice->step_q32 % loop_size;
            if (step != 0u && voice->phase_q32 >= loop_size - step) {
                voice->phase_q32 -= loop_size - step;
            } else {
                voice->phase_q32 += step;
            }
        } else if (voice->step_q32 > UINT64_MAX - voice->phase_q32) {
            voice->active = 0u;
        } else {
            voice->phase_q32 += voice->step_q32;
            if ((voice->phase_q32 >> 32u) >= voice->frame_count) {
                voice->active = 0u;
            }
        }
    }

    for (bus_id = 0u; bus_id < HYR_AUDIO_MAX_BUSES; ++bus_id) {
        HyrAudioBusState *bus = &engine->buses[bus_id];
        if (bus->ramp_remaining != 0u) {
            bus->gain += bus->gain_step;
            --bus->ramp_remaining;
            if (bus->ramp_remaining == 0u) {
                bus->gain = bus->gain_target;
            }
        }
        if (bus->mute != 0u || (any_solo && bus->solo == 0u)) {
            continue;
        }
        mix_l += bus_left[bus_id] * bus->gain;
        mix_r += bus_right[bus_id] * bus->gain;
    }

    mix_l *= engine->profile_master_gain;
    mix_r *= engine->profile_master_gain;
    if (engine->profile_lowpass_hz > 0.0f) {
        engine->filter_left += (mix_l - engine->filter_left) *
                               engine->profile_lowpass_coefficient;
        engine->filter_right += (mix_r - engine->filter_right) *
                                engine->profile_lowpass_coefficient;
        mix_l = engine->filter_left;
        mix_r = engine->filter_right;
    } else {
        engine->filter_left = mix_l;
        engine->filter_right = mix_r;
    }

    if (engine->profile_saturation > 0.0f) {
        float drive = 1.0f + engine->profile_saturation;
        float normalization = (drive * (27.0f + drive * drive)) /
                              (27.0f + 9.0f * drive * drive);
        float abs_l = fabsf(mix_l * drive);
        float abs_r = fabsf(mix_r * drive);
        float limited_l = abs_l > 3.0f ? copysignf(1.0f, mix_l) :
            (mix_l * drive * (27.0f + mix_l * mix_l * drive * drive)) /
            (27.0f + 9.0f * mix_l * mix_l * drive * drive);
        float limited_r = abs_r > 3.0f ? copysignf(1.0f, mix_r) :
            (mix_r * drive * (27.0f + mix_r * mix_r * drive * drive)) /
            (27.0f + 9.0f * mix_r * mix_r * drive * drive);
        if (normalization > 0.0f) {
            mix_l = limited_l / normalization;
            mix_r = limited_r / normalization;
        }
    }

    if (engine->profile_bit_depth < 32u) {
        float levels = (float)((UINT32_C(1) << (engine->profile_bit_depth - 1u)) - 1u);
        float scaled_l = fmaxf(-1.0f, fminf(1.0f, mix_l)) * levels;
        float scaled_r = fmaxf(-1.0f, fminf(1.0f, mix_r)) * levels;
        int32_t quantized_l = (int32_t)(scaled_l >= 0.0f ? scaled_l + 0.5f : scaled_l - 0.5f);
        int32_t quantized_r = (int32_t)(scaled_r >= 0.0f ? scaled_r + 0.5f : scaled_r - 0.5f);
        mix_l = (float)quantized_l / levels;
        mix_r = (float)quantized_r / levels;
    }

    *left = fmaxf(-1.0f, fminf(1.0f, mix_l));
    *right = fmaxf(-1.0f, fminf(1.0f, mix_r));
}

HyrAudioStatus hyr_audio_render_f32(HyrAudioEngine *engine, float *output,
                                    size_t output_sample_capacity,
                                    uint32_t frames) {
    size_t required_samples;
    uint32_t frame;
    uint32_t i;
    bool any_solo = false;

    if (engine == NULL || output == NULL || engine->config.sample_rate == 0u ||
        frames == 0u || frames > engine->config.max_frames ||
        (size_t)frames > SIZE_MAX / engine->config.output_channels) {
        return HYR_AUDIO_INVALID;
    }
    required_samples = (size_t)frames * engine->config.output_channels;
    if (output_sample_capacity < required_samples) {
        return HYR_AUDIO_CAPACITY;
    }

    consume_commands(engine);
    for (i = 0u; i < HYR_AUDIO_MAX_BUSES; ++i) {
        if (engine->buses[i].solo != 0u && engine->buses[i].mute == 0u) {
            any_solo = true;
            break;
        }
    }

    for (frame = 0u; frame < frames; ++frame) {
        engine->profile_phase += engine->profile_update_rate_hz;
        if (engine->profile_phase >= engine->config.sample_rate) {
            engine->profile_phase -= engine->config.sample_rate;
            mix_one_frame(engine, &engine->held_left, &engine->held_right, any_solo);
        }
        if (engine->config.output_channels == 1u) {
            output[frame] = (engine->held_left + engine->held_right) * 0.5f;
        } else {
            output[(size_t)frame * 2u] = engine->held_left;
            output[(size_t)frame * 2u + 1u] = engine->held_right;
        }
    }

    (void)atomic_fetch_add_explicit(&engine->rendered_frames, frames,
                                    memory_order_relaxed);
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_stats_snapshot(const HyrAudioEngine *engine,
                                        HyrAudioStats *out_stats) {
    uint32_t write_index;
    uint32_t read_index;
    if (engine == NULL || out_stats == NULL || engine->config.sample_rate == 0u) {
        return HYR_AUDIO_INVALID;
    }
    out_stats->rendered_frames = atomic_load_explicit(&engine->rendered_frames,
                                                      memory_order_relaxed);
    out_stats->voices_started = atomic_load_explicit(&engine->voices_started,
                                                     memory_order_relaxed);
    out_stats->commands_dropped = atomic_load_explicit(&engine->commands_dropped,
                                                       memory_order_relaxed);
    out_stats->invalid_commands = atomic_load_explicit(&engine->invalid_commands,
                                                       memory_order_relaxed);
    write_index = atomic_load_explicit(&engine->command_write, memory_order_acquire);
    read_index = atomic_load_explicit(&engine->command_read, memory_order_acquire);
    out_stats->commands_pending = (uint32_t)(write_index - read_index);
    return HYR_AUDIO_OK;
}
