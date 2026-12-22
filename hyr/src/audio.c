#include "hyr/audio.h"

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define HYR_AUDIO_PI 3.14159265358979323846
#define HYR_AUDIO_MIN_SAMPLE_RATE 8000U
#define HYR_AUDIO_MAX_GAIN 4.0F
#define HYR_AUDIO_MIN_PITCH 0.25F
#define HYR_AUDIO_MAX_PITCH 4.0F
#define HYR_AUDIO_BUS_RAMP_FRAMES 128U

_Static_assert((HYR_AUDIO_COMMAND_CAPACITY &
                (HYR_AUDIO_COMMAND_CAPACITY - 1U)) == 0U,
               "audio command capacity must be a power of two");

typedef enum HyrAudioCommandType {
    HYR_AUDIO_COMMAND_PLAY = 1,
    HYR_AUDIO_COMMAND_STOP,
    HYR_AUDIO_COMMAND_BUS_GAIN,
    HYR_AUDIO_COMMAND_PROFILE
} HyrAudioCommandType;

typedef struct HyrAudioCommand {
    uint32_t type;
    uint32_t slot;
    HyrAudioPlayConfig play;
    float scalar;
    uint32_t profile;
} HyrAudioCommand;

typedef struct HyrAudioVoice {
    const float *samples;
    uint64_t frame_count;
    double cursor;
    double step;
    float gain;
    float left_gain;
    float right_gain;
    uint8_t channels;
    uint8_t loop;
    uint8_t bus;
    uint8_t active;
    uint8_t quantize_bits;
    float lowpass_alpha;
    float lowpass_left;
    float lowpass_right;
    float drive;
} HyrAudioVoice;

struct HyrAudioEngine {
    HyrAudioConfig config;
    _Atomic uint32_t command_write;
    _Atomic uint32_t command_read;
    _Atomic uint8_t voice_state[HYR_AUDIO_MAX_VOICES];
    _Atomic uint32_t dropped_commands;
    _Atomic uint32_t bad_samples;
    _Atomic uint32_t clipped_samples;
    _Atomic uint32_t rendered_blocks;
    _Atomic uint32_t rendered_frames;
    HyrAudioCommand commands[HYR_AUDIO_COMMAND_CAPACITY];
    HyrAudioVoice voices[HYR_AUDIO_MAX_VOICES];
    float bus_gain[HYR_AUDIO_BUS_COUNT];
    float bus_target[HYR_AUDIO_BUS_COUNT];
    float bus_step[HYR_AUDIO_BUS_COUNT];
    uint32_t bus_ramp_remaining[HYR_AUDIO_BUS_COUNT];
    uint32_t profile_rate_hz;
    uint32_t profile_phase;
    uint8_t profile_bits;
    uint8_t profile_channels;
    float profile_cutoff_hz;
    float profile_drive;
    float lowpass_alpha;
    float lowpass_left;
    float lowpass_right;
    float held_left;
    float held_right;
};

static int finite_between(float value, float minimum, float maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static HyrAudioStatus queue_push(HyrAudioEngine *engine,
                                 const HyrAudioCommand *command) {
    uint32_t write_index;
    uint32_t read_index;
    if (engine == NULL || command == NULL) return HYR_AUDIO_INVALID_ARGUMENT;
    write_index = atomic_load_explicit(&engine->command_write, memory_order_relaxed);
    read_index = atomic_load_explicit(&engine->command_read, memory_order_acquire);
    if ((uint32_t)(write_index - read_index) >= HYR_AUDIO_COMMAND_CAPACITY) {
        (void)atomic_fetch_add_explicit(&engine->dropped_commands, 1U,
                                        memory_order_relaxed);
        return HYR_AUDIO_QUEUE_FULL;
    }
    engine->commands[write_index & (HYR_AUDIO_COMMAND_CAPACITY - 1U)] = *command;
    atomic_store_explicit(&engine->command_write, write_index + 1U,
                          memory_order_release);
    return HYR_AUDIO_OK;
}

static int queue_pop(HyrAudioEngine *engine, HyrAudioCommand *command) {
    uint32_t read_index = atomic_load_explicit(&engine->command_read,
                                               memory_order_relaxed);
    uint32_t write_index = atomic_load_explicit(&engine->command_write,
                                                memory_order_acquire);
    if (read_index == write_index) return 0;
    *command = engine->commands[read_index & (HYR_AUDIO_COMMAND_CAPACITY - 1U)];
    atomic_store_explicit(&engine->command_read, read_index + 1U,
                          memory_order_release);
    return 1;
}

static void profile_values(HyrAudioEngine *engine, HyrAudioProfile profile) {
    uint32_t target_rate = engine->config.output_sample_rate_hz;
    uint8_t bits = 32U;
    uint8_t channels = 2U;
    float cutoff = (float)engine->config.output_sample_rate_hz * 0.45F;
    float drive = 0.0F;

    switch (profile) {
    case HYR_AUDIO_PROFILE_NATIVE:
        bits = 24U;
        break;
    case HYR_AUDIO_PROFILE_NEXT_GEN:
        bits = 32U; /* Keep the internal F32 render path unquantized. */
        break;
    case HYR_AUDIO_PROFILE_ARCADE_8_BIT:
        target_rate = 11025U;
        bits = 8U;
        channels = 1U;
        cutoff = 4800.0F;
        drive = 0.20F;
        break;
    case HYR_AUDIO_PROFILE_CONSOLE_16_BIT:
        target_rate = 32000U;
        bits = 16U;
        channels = 2U;
        cutoff = 15000.0F;
        break;
    case HYR_AUDIO_PROFILE_HANDHELD_12_BIT:
        target_rate = 22050U;
        bits = 12U;
        channels = 1U;
        cutoff = 10000.0F;
        drive = 0.08F;
        break;
    case HYR_AUDIO_PROFILE_COUNT:
    default:
        return;
    }

    if (target_rate > engine->config.output_sample_rate_hz) {
        target_rate = engine->config.output_sample_rate_hz;
    }
    if (cutoff > (float)engine->config.output_sample_rate_hz * 0.45F) {
        cutoff = (float)engine->config.output_sample_rate_hz * 0.45F;
    }
    engine->profile_rate_hz = target_rate;
    engine->profile_bits = bits;
    engine->profile_channels = channels;
    engine->profile_cutoff_hz = cutoff;
    engine->profile_drive = drive;
    engine->lowpass_alpha = 1.0F - expf(
        (float)(-2.0 * HYR_AUDIO_PI) * cutoff /
        (float)engine->config.output_sample_rate_hz);
    engine->profile_phase = 0U;
    engine->held_left = 0.0F;
    engine->held_right = 0.0F;
}

static void apply_command(HyrAudioEngine *engine, const HyrAudioCommand *command) {
    if (command->type == HYR_AUDIO_COMMAND_PLAY &&
        command->slot < HYR_AUDIO_MAX_VOICES) {
        HyrAudioVoice *voice = &engine->voices[command->slot];
        const HyrAudioPlayConfig *play = &command->play;
        float left_gain;
        float right_gain;
        if (play->channels == 1U) {
            const float angle = (play->pan + 1.0F) * 0.7853981633974483F;
            left_gain = cosf(angle);
            right_gain = sinf(angle);
        } else {
            left_gain = play->pan > 0.0F ? 1.0F - play->pan : 1.0F;
            right_gain = play->pan < 0.0F ? 1.0F + play->pan : 1.0F;
        }
        voice->samples = play->samples;
        voice->frame_count = play->frame_count;
        voice->cursor = 0.0;
        voice->step = ((double)play->sample_rate_hz /
                       (double)engine->config.output_sample_rate_hz) *
                      (double)play->pitch;
        voice->gain = play->gain;
        voice->lowpass_left = 0.0F;
        voice->lowpass_right = 0.0F;
        voice->drive = play->drive;
        voice->quantize_bits = play->quantize_bits;
        if (play->lowpass_cutoff_hz > 0.0F) {
            voice->lowpass_alpha = 1.0F - expf(
                (float)(-2.0 * HYR_AUDIO_PI) * play->lowpass_cutoff_hz /
                (float)engine->config.output_sample_rate_hz);
        } else {
            voice->lowpass_alpha = 1.0F;
        }
        voice->left_gain = left_gain;
        voice->right_gain = right_gain;
        voice->channels = play->channels;
        voice->loop = play->loop;
        voice->bus = play->bus;
        voice->active = 1U;
    } else if (command->type == HYR_AUDIO_COMMAND_STOP &&
               command->slot < HYR_AUDIO_MAX_VOICES) {
        HyrAudioVoice *voice = &engine->voices[command->slot];
        voice->active = 0U;
        voice->samples = NULL;
        voice->frame_count = 0U;
        atomic_store_explicit(&engine->voice_state[command->slot], 0U,
                              memory_order_release);
    } else if (command->type == HYR_AUDIO_COMMAND_BUS_GAIN &&
               command->slot < HYR_AUDIO_BUS_COUNT) {
        engine->bus_target[command->slot] = command->scalar;
        engine->bus_ramp_remaining[command->slot] = HYR_AUDIO_BUS_RAMP_FRAMES;
        engine->bus_step[command->slot] =
            (engine->bus_target[command->slot] - engine->bus_gain[command->slot]) /
            (float)HYR_AUDIO_BUS_RAMP_FRAMES;
    } else if (command->type == HYR_AUDIO_COMMAND_PROFILE &&
               command->profile < (uint32_t)HYR_AUDIO_PROFILE_COUNT) {
        profile_values(engine, (HyrAudioProfile)command->profile);
    }
}

static float clip_sample(float sample, HyrAudioEngine *engine) {
    if (!isfinite(sample)) {
        (void)atomic_fetch_add_explicit(&engine->bad_samples, 1U, memory_order_relaxed);
        return 0.0F;
    }
    return sample;
}

static float quantize_sample(float sample, uint8_t bits) {
    float levels;
    if (bits == 0U || bits >= 32U) return sample;
    levels = (float)((UINT32_C(1) << (bits - 1U)) - 1U);
    return roundf(sample * levels) / levels;
}

static float saturate_sample(float sample, float drive) {
    if (drive <= 0.0F) return sample;
    {
        const float amount = 1.0F + drive;
        return tanhf(sample * amount) / tanhf(amount);
    }
}

HyrAudioEngine *hyr_audio_engine_create(const HyrAudioConfig *config,
                                        HyrAudioStatus *status_out) {
    HyrAudioEngine *engine;
    HyrAudioStatus status = HYR_AUDIO_INVALID_ARGUMENT;
    if (config == NULL || config->output_sample_rate_hz < HYR_AUDIO_MIN_SAMPLE_RATE ||
        config->output_sample_rate_hz > HYR_AUDIO_MAX_SAMPLE_RATE ||
        config->max_block_frames == 0U ||
        config->max_block_frames > HYR_AUDIO_MAX_BLOCK_FRAMES) {
        if (status_out != NULL) *status_out = status;
        return NULL;
    }
    engine = (HyrAudioEngine *)calloc(1U, sizeof(*engine));
    if (engine == NULL) {
        if (status_out != NULL) *status_out = HYR_AUDIO_OUT_OF_MEMORY;
        return NULL;
    }
    engine->config = *config;
    atomic_init(&engine->command_write, 0U);
    atomic_init(&engine->command_read, 0U);
    atomic_init(&engine->dropped_commands, 0U);
    atomic_init(&engine->bad_samples, 0U);
    atomic_init(&engine->clipped_samples, 0U);
    atomic_init(&engine->rendered_blocks, 0U);
    atomic_init(&engine->rendered_frames, 0U);
    for (uint32_t slot = 0U; slot < HYR_AUDIO_MAX_VOICES; ++slot) {
        atomic_init(&engine->voice_state[slot], 0U);
    }
    for (uint32_t bus = 0U; bus < HYR_AUDIO_BUS_COUNT; ++bus) {
        engine->bus_gain[bus] = 1.0F;
        engine->bus_target[bus] = 1.0F;
    }
    if (!atomic_is_lock_free(&engine->command_write) ||
        !atomic_is_lock_free(&engine->voice_state[0]) ||
        !atomic_is_lock_free(&engine->dropped_commands) ||
        !atomic_is_lock_free(&engine->bad_samples) ||
        !atomic_is_lock_free(&engine->clipped_samples) ||
        !atomic_is_lock_free(&engine->rendered_blocks) ||
        !atomic_is_lock_free(&engine->rendered_frames)) {
        free(engine);
        if (status_out != NULL) *status_out = HYR_AUDIO_UNSUPPORTED_ATOMICS;
        return NULL;
    }
    profile_values(engine, HYR_AUDIO_PROFILE_NATIVE);
    if (status_out != NULL) *status_out = HYR_AUDIO_OK;
    return engine;
}

void hyr_audio_engine_destroy(HyrAudioEngine *engine) {
    free(engine);
}

HyrAudioStatus hyr_audio_play(HyrAudioEngine *engine, uint32_t voice_slot,
                              const HyrAudioPlayConfig *config) {
    HyrAudioCommand command;
    HyrAudioStatus status;
    if (engine == NULL || config == NULL || voice_slot >= HYR_AUDIO_MAX_VOICES ||
        config->samples == NULL || config->frame_count == 0U ||
        config->sample_rate_hz < HYR_AUDIO_MIN_SAMPLE_RATE ||
        config->sample_rate_hz > HYR_AUDIO_MAX_SAMPLE_RATE ||
        (config->channels != 1U && config->channels != 2U) ||
        config->frame_count > (uint64_t)(SIZE_MAX / (size_t)config->channels) ||
        config->loop > 1U || config->bus >= HYR_AUDIO_BUS_COUNT ||
        (config->quantize_bits != 0U && config->quantize_bits != 8U &&
         config->quantize_bits != 12U && config->quantize_bits != 16U &&
         config->quantize_bits != 24U) ||
        !finite_between(config->gain, 0.0F, HYR_AUDIO_MAX_GAIN) ||
        !finite_between(config->pan, -1.0F, 1.0F) ||
        !finite_between(config->pitch, HYR_AUDIO_MIN_PITCH, HYR_AUDIO_MAX_PITCH) ||
        !finite_between(config->lowpass_cutoff_hz, 0.0F,
                        (float)engine->config.output_sample_rate_hz * 0.45F) ||
        !finite_between(config->drive, 0.0F, 4.0F)) {
        return HYR_AUDIO_INVALID_ARGUMENT;
    }
    if (atomic_load_explicit(&engine->voice_state[voice_slot],
                             memory_order_acquire) != 0U) {
        return HYR_AUDIO_VOICE_BUSY;
    }
    memset(&command, 0, sizeof(command));
    command.type = HYR_AUDIO_COMMAND_PLAY;
    command.slot = voice_slot;
    command.play = *config;
    atomic_store_explicit(&engine->voice_state[voice_slot], 1U,
                          memory_order_release);
    status = queue_push(engine, &command);
    if (status != HYR_AUDIO_OK) {
        atomic_store_explicit(&engine->voice_state[voice_slot], 0U,
                              memory_order_release);
    }
    return status;
}

HyrAudioStatus hyr_audio_stop(HyrAudioEngine *engine, uint32_t voice_slot) {
    HyrAudioCommand command;
    if (engine == NULL || voice_slot >= HYR_AUDIO_MAX_VOICES) {
        return HYR_AUDIO_INVALID_ARGUMENT;
    }
    if (atomic_load_explicit(&engine->voice_state[voice_slot],
                             memory_order_acquire) == 0U) {
        return HYR_AUDIO_VOICE_IDLE;
    }
    memset(&command, 0, sizeof(command));
    command.type = HYR_AUDIO_COMMAND_STOP;
    command.slot = voice_slot;
    return queue_push(engine, &command);
}

HyrAudioStatus hyr_audio_set_bus_gain(HyrAudioEngine *engine, HyrAudioBus bus,
                                      float gain) {
    HyrAudioCommand command;
    if (engine == NULL || (unsigned int)bus >= (unsigned int)HYR_AUDIO_BUS_COUNT ||
        !finite_between(gain, 0.0F, HYR_AUDIO_MAX_GAIN)) {
        return HYR_AUDIO_INVALID_ARGUMENT;
    }
    memset(&command, 0, sizeof(command));
    command.type = HYR_AUDIO_COMMAND_BUS_GAIN;
    command.slot = (uint32_t)bus;
    command.scalar = gain;
    return queue_push(engine, &command);
}

HyrAudioStatus hyr_audio_set_profile(HyrAudioEngine *engine,
                                     HyrAudioProfile profile) {
    HyrAudioCommand command;
    if (engine == NULL || (unsigned int)profile >= (unsigned int)HYR_AUDIO_PROFILE_COUNT) {
        return HYR_AUDIO_INVALID_ARGUMENT;
    }
    memset(&command, 0, sizeof(command));
    command.type = HYR_AUDIO_COMMAND_PROFILE;
    command.profile = (uint32_t)profile;
    return queue_push(engine, &command);
}

int hyr_audio_voice_active(const HyrAudioEngine *engine, uint32_t voice_slot) {
    if (engine == NULL || voice_slot >= HYR_AUDIO_MAX_VOICES) return 0;
    return atomic_load_explicit(&engine->voice_state[voice_slot],
                                memory_order_acquire) != 0U;
}

HyrAudioStatus hyr_audio_render(HyrAudioEngine *engine, float *output_stereo,
                                uint32_t frame_count) {
    HyrAudioCommand command;
    uint32_t frame;
    if (engine == NULL || output_stereo == NULL || frame_count == 0U ||
        frame_count > engine->config.max_block_frames) {
        return HYR_AUDIO_INVALID_ARGUMENT;
    }

    memset(output_stereo, 0, (size_t)frame_count * 2U * sizeof(float));
    while (queue_pop(engine, &command)) apply_command(engine, &command);

    for (frame = 0U; frame < frame_count; ++frame) {
        float mixed_left = 0.0F;
        float mixed_right = 0.0F;
        for (uint32_t slot = 0U; slot < HYR_AUDIO_MAX_VOICES; ++slot) {
            HyrAudioVoice *voice = &engine->voices[slot];
            uint64_t source_frame;
            uint64_t next_frame;
            float fraction;
            float sample_left;
            float sample_right;
            float bus_gain;
            if (voice->active == 0U) continue;
            if (voice->cursor >= (double)voice->frame_count) {
                if (voice->loop != 0U) {
                    voice->cursor -= floor(voice->cursor / (double)voice->frame_count) *
                                     (double)voice->frame_count;
                } else {
                    voice->active = 0U;
                    voice->samples = NULL;
                    atomic_store_explicit(&engine->voice_state[slot], 0U,
                                          memory_order_release);
                    continue;
                }
            }
            source_frame = (uint64_t)voice->cursor;
            next_frame = source_frame + 1U;
            if (next_frame >= voice->frame_count) {
                next_frame = voice->loop != 0U ? 0U : source_frame;
            }
            fraction = (float)(voice->cursor - (double)source_frame);
            if (voice->channels == 1U) {
                const float first = clip_sample(voice->samples[source_frame],
                                                engine);
                const float second = clip_sample(voice->samples[next_frame],
                                                 engine);
                sample_left = first + (second - first) * fraction;
                sample_right = sample_left;
            } else {
                const size_t first_index = (size_t)source_frame * 2U;
                const size_t next_index = (size_t)next_frame * 2U;
                const float left_first = clip_sample(voice->samples[first_index],
                                                     engine);
                const float left_second = clip_sample(voice->samples[next_index],
                                                      engine);
                const float right_first = clip_sample(voice->samples[first_index + 1U],
                                                      engine);
                const float right_second = clip_sample(voice->samples[next_index + 1U],
                                                       engine);
                sample_left = left_first + (left_second - left_first) * fraction;
                sample_right = right_first + (right_second - right_first) * fraction;
            }
            if (voice->lowpass_alpha < 1.0F) {
                voice->lowpass_left += voice->lowpass_alpha *
                    (sample_left - voice->lowpass_left);
                voice->lowpass_right += voice->lowpass_alpha *
                    (sample_right - voice->lowpass_right);
                sample_left = voice->lowpass_left;
                sample_right = voice->lowpass_right;
            }
            sample_left = quantize_sample(
                saturate_sample(sample_left, voice->drive), voice->quantize_bits);
            sample_right = quantize_sample(
                saturate_sample(sample_right, voice->drive), voice->quantize_bits);
            bus_gain = engine->bus_gain[voice->bus];
            mixed_left += sample_left * voice->gain * bus_gain * voice->left_gain;
            mixed_right += sample_right * voice->gain * bus_gain * voice->right_gain;
            voice->cursor += voice->step;
            if (voice->loop == 0U && voice->cursor >= (double)voice->frame_count) {
                voice->active = 0U;
                voice->samples = NULL;
                voice->frame_count = 0U;
                atomic_store_explicit(&engine->voice_state[slot], 0U,
                                      memory_order_release);
            }
        }

        for (uint32_t bus = 0U; bus < HYR_AUDIO_BUS_COUNT; ++bus) {
            if (engine->bus_ramp_remaining[bus] != 0U) {
                engine->bus_gain[bus] += engine->bus_step[bus];
                --engine->bus_ramp_remaining[bus];
                if (engine->bus_ramp_remaining[bus] == 0U) {
                    engine->bus_gain[bus] = engine->bus_target[bus];
                }
            }
        }
        engine->profile_phase += engine->profile_rate_hz;
        if (engine->profile_phase >= engine->config.output_sample_rate_hz) {
            engine->profile_phase -= engine->config.output_sample_rate_hz;
            engine->held_left = mixed_left;
            engine->held_right = mixed_right;
        }
        mixed_left = engine->held_left;
        mixed_right = engine->held_right;

        engine->lowpass_left += engine->lowpass_alpha *
                                (mixed_left - engine->lowpass_left);
        engine->lowpass_right += engine->lowpass_alpha *
                                 (mixed_right - engine->lowpass_right);
        mixed_left = engine->lowpass_left;
        mixed_right = engine->lowpass_right;

        if (engine->profile_channels == 1U) {
            const float mono = 0.5F * (mixed_left + mixed_right);
            mixed_left = mono;
            mixed_right = mono;
        }
        if (engine->profile_drive > 0.0F) {
            const float drive = 1.0F + engine->profile_drive;
            const float normalizer = tanhf(drive);
            mixed_left = tanhf(mixed_left * drive) / normalizer;
            mixed_right = tanhf(mixed_right * drive) / normalizer;
        }
        mixed_left = quantize_sample(mixed_left, engine->profile_bits);
        mixed_right = quantize_sample(mixed_right, engine->profile_bits);
        if (!isfinite(mixed_left)) mixed_left = 0.0F;
        if (!isfinite(mixed_right)) mixed_right = 0.0F;
        if (mixed_left > 1.0F) {
            mixed_left = 1.0F;
            (void)atomic_fetch_add_explicit(&engine->clipped_samples, 1U,
                                            memory_order_relaxed);
        }
        if (mixed_left < -1.0F) {
            mixed_left = -1.0F;
            (void)atomic_fetch_add_explicit(&engine->clipped_samples, 1U,
                                            memory_order_relaxed);
        }
        if (mixed_right > 1.0F) {
            mixed_right = 1.0F;
            (void)atomic_fetch_add_explicit(&engine->clipped_samples, 1U,
                                            memory_order_relaxed);
        }
        if (mixed_right < -1.0F) {
            mixed_right = -1.0F;
            (void)atomic_fetch_add_explicit(&engine->clipped_samples, 1U,
                                            memory_order_relaxed);
        }
        output_stereo[(size_t)frame * 2U] = mixed_left;
        output_stereo[(size_t)frame * 2U + 1U] = mixed_right;
    }
    (void)atomic_fetch_add_explicit(&engine->rendered_blocks, 1U,
                                    memory_order_relaxed);
    (void)atomic_fetch_add_explicit(&engine->rendered_frames, frame_count,
                                    memory_order_relaxed);
    return HYR_AUDIO_OK;
}

void hyr_audio_get_diagnostics(const HyrAudioEngine *engine,
                               HyrAudioDiagnostics *diagnostics_out) {
    uint32_t active = 0U;
    if (engine == NULL || diagnostics_out == NULL) return;
    for (uint32_t slot = 0U; slot < HYR_AUDIO_MAX_VOICES; ++slot) {
        if (atomic_load_explicit(&engine->voice_state[slot],
                                 memory_order_acquire) != 0U) {
            ++active;
        }
    }
    diagnostics_out->rendered_blocks = atomic_load_explicit(
        &engine->rendered_blocks, memory_order_relaxed);
    diagnostics_out->rendered_frames = atomic_load_explicit(
        &engine->rendered_frames, memory_order_relaxed);
    diagnostics_out->dropped_commands = atomic_load_explicit(
        &engine->dropped_commands, memory_order_relaxed);
    diagnostics_out->bad_samples = atomic_load_explicit(
        &engine->bad_samples, memory_order_relaxed);
    diagnostics_out->clipped_samples = atomic_load_explicit(
        &engine->clipped_samples, memory_order_relaxed);
    diagnostics_out->active_voices = active;
}

uint32_t hyr_audio_output_sample_rate(const HyrAudioEngine *engine) {
    return engine != NULL ? engine->config.output_sample_rate_hz : 0U;
}

uint32_t hyr_audio_max_block_frames(const HyrAudioEngine *engine) {
    return engine != NULL ? engine->config.max_block_frames : 0U;
}

const char *hyr_audio_status_name(HyrAudioStatus status) {
    switch (status) {
    case HYR_AUDIO_OK: return "ok";
    case HYR_AUDIO_INVALID_ARGUMENT: return "invalid argument";
    case HYR_AUDIO_OUT_OF_MEMORY: return "out of memory";
    case HYR_AUDIO_QUEUE_FULL: return "command queue full";
    case HYR_AUDIO_VOICE_BUSY: return "voice slot busy";
    case HYR_AUDIO_VOICE_IDLE: return "voice slot idle";
    case HYR_AUDIO_UNSUPPORTED_ATOMICS: return "required atomics are not lock-free";
    default: return "unknown audio status";
    }
}
