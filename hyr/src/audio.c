#include "hyr/audio.h"

#include <limits.h>
#include <string.h>

#define CMD_PLAY 1u
#define CMD_PLAY_STREAM 2u
#define CMD_STOP 3u
#define CMD_PAUSE 4u
#define CMD_STOP_ALL 5u
#define CMD_BUS 6u
#define CMD_PROFILE 7u
#define CMD_VOICE_GAIN 8u
#define Q32_ONE UINT64_C(4294967296)
#define Q16_MIN UINT32_C(8192)
#define Q16_MAX UINT32_C(524288)
#define AUDIO_MAX_GAIN 4.0f
#define AUDIO_MAX_DRIVE 8.0f
#define AUDIO_MAX_WIDTH 2.0f

static int float_in_range(float value, float minimum, float maximum) {
    return value == value && value >= minimum && value <= maximum;
}

static int is_power_of_two(uint32_t value) {
    return value >= 2u && (value & (value - 1u)) == 0u;
}

static int profile_valid(HyrAudioProfile profile) {
    const int depth_ok = profile.bit_depth == 8u || profile.bit_depth == 12u ||
                         profile.bit_depth == 16u || profile.bit_depth == 24u;
    return profile.virtual_rate_hz >= 8000u && profile.virtual_rate_hz <= 192000u &&
           profile.lowpass_hz <= 96000u && depth_ok &&
           (profile.channels == 1u || profile.channels == 2u) &&
           profile.interpolation <= HYR_AUDIO_INTERPOLATE_LINEAR &&
           float_in_range(profile.drive, 0.0f, AUDIO_MAX_DRIVE) &&
           float_in_range(profile.stereo_width, 0.0f, AUDIO_MAX_WIDTH);
}

static uint32_t clamp_lowpass(uint32_t requested, uint32_t output_rate) {
    uint32_t limit = output_rate / 2u;
    if (limit > 1u) --limit;
    if (requested > limit) requested = limit;
    return requested;
}

HyrAudioStatus hyr_audio_profile_preset(HyrAudioProfileId id, uint32_t output_rate_hz,
                                        HyrAudioProfile *out) {
    HyrAudioProfile profile;
    if (out == NULL || output_rate_hz < 8000u || output_rate_hz > 192000u) {
        return HYR_AUDIO_INVALID;
    }
    profile = (HyrAudioProfile){output_rate_hz, 0u, 24u, 2u,
                                HYR_AUDIO_INTERPOLATE_LINEAR, 0.0f, 1.0f};
    switch (id) {
        case HYR_AUDIO_PROFILE_NATIVE:
            break;
        case HYR_AUDIO_PROFILE_HANDHELD_8BIT:
            profile.virtual_rate_hz = 11025u;
            profile.lowpass_hz = 4200u;
            profile.bit_depth = 8u;
            profile.channels = 1u;
            profile.interpolation = HYR_AUDIO_INTERPOLATE_NEAREST;
            profile.drive = 0.35f;
            profile.stereo_width = 0.0f;
            break;
        case HYR_AUDIO_PROFILE_HOME_16BIT:
            profile.virtual_rate_hz = 22050u;
            profile.lowpass_hz = 10500u;
            profile.bit_depth = 12u;
            profile.channels = 2u;
            profile.interpolation = HYR_AUDIO_INTERPOLATE_LINEAR;
            profile.drive = 0.18f;
            profile.stereo_width = 0.72f;
            break;
        case HYR_AUDIO_PROFILE_OPTICAL_32BIT:
            profile.virtual_rate_hz = 32000u;
            profile.lowpass_hz = 16000u;
            profile.bit_depth = 16u;
            profile.channels = 2u;
            profile.drive = 0.12f;
            profile.stereo_width = 0.9f;
            break;
        case HYR_AUDIO_PROFILE_EARLY_3D:
            profile.virtual_rate_hz = 44100u;
            profile.lowpass_hz = 18000u;
            profile.bit_depth = 16u;
            profile.channels = 2u;
            profile.drive = 0.08f;
            profile.stereo_width = 1.0f;
            break;
        case HYR_AUDIO_PROFILE_MODERN:
            profile.virtual_rate_hz = 48000u;
            profile.lowpass_hz = 20000u;
            profile.bit_depth = 24u;
            profile.channels = 2u;
            profile.drive = 0.025f;
            profile.stereo_width = 1.0f;
            break;
        case HYR_AUDIO_PROFILE_NEXTGEN:
            profile.virtual_rate_hz = 96000u;
            profile.lowpass_hz = 40000u;
            profile.bit_depth = 24u;
            profile.channels = 2u;
            profile.drive = 0.0f;
            profile.stereo_width = 1.05f;
            break;
        default:
            return HYR_AUDIO_INVALID;
    }
    profile.lowpass_hz = clamp_lowpass(profile.lowpass_hz, output_rate_hz);
    *out = profile;
    return HYR_AUDIO_OK;
}

static HyrAudioStatus enqueue(HyrAudio *audio, HyrAudioCommand command) {
    uint32_t write_index;
    uint32_t read_index;
    if (audio == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION) return HYR_AUDIO_INVALID;
    write_index = atomic_load_explicit(&audio->command_write, memory_order_relaxed);
    read_index = atomic_load_explicit(&audio->command_read, memory_order_acquire);
    if ((uint32_t)(write_index - read_index) >= HYR_AUDIO_MAX_COMMANDS) return HYR_AUDIO_CAPACITY;
    audio->commands[write_index & (HYR_AUDIO_MAX_COMMANDS - 1u)] = command;
    atomic_store_explicit(&audio->command_write, write_index + 1u, memory_order_release);
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_init(HyrAudio *audio, HyrAudioConfig config) {
    HyrAudioProfile profile;
    if (audio == NULL || config.sample_rate_hz < 8000u || config.sample_rate_hz > 192000u ||
        config.max_block_frames == 0u || config.max_block_frames > HYR_AUDIO_MAX_BLOCK_FRAMES) {
        return HYR_AUDIO_INVALID;
    }
    memset(audio, 0, sizeof(*audio));
    audio->abi_version = HYR_AUDIO_ABI_VERSION;
    audio->sample_rate_hz = config.sample_rate_hz;
    audio->max_block_frames = config.max_block_frames;
    audio->next_request_id = 1u;
    audio->dither_state = UINT32_C(0x6d2b79f5);
    audio->limiter_gain = 1.0f;
    for (size_t i = 0u; i < HYR_AUDIO_BUS_COUNT; ++i) {
        audio->bus_gain[i] = 1.0f;
        audio->bus_smooth_gain[i] = 1.0f;
    }
    atomic_init(&audio->command_write, 0u);
    atomic_init(&audio->command_read, 0u);
    atomic_init(&audio->rendered_frames, 0u);
    atomic_init(&audio->stream_underruns, 0u);
    atomic_init(&audio->voices_stolen, 0u);
    atomic_init(&audio->voices_rejected, 0u);
    atomic_init(&audio->clipped_samples, 0u);
    atomic_init(&audio->active_voice_count, 0u);
    if (hyr_audio_profile_preset(HYR_AUDIO_PROFILE_NATIVE, config.sample_rate_hz, &profile) != HYR_AUDIO_OK) {
        return HYR_AUDIO_INVALID;
    }
    audio->profile = profile;
    audio->rate_phase = config.sample_rate_hz;
    if (!atomic_is_lock_free(&audio->command_write) ||
        !atomic_is_lock_free(&audio->command_read) ||
        !atomic_is_lock_free(&audio->rendered_frames) ||
        !atomic_is_lock_free(&audio->stream_underruns) ||
        !atomic_is_lock_free(&audio->voices_stolen) ||
        !atomic_is_lock_free(&audio->voices_rejected) ||
        !atomic_is_lock_free(&audio->clipped_samples) ||
        !atomic_is_lock_free(&audio->active_voice_count)) return HYR_AUDIO_UNSUPPORTED;
    return HYR_AUDIO_OK;
}

static int clip_valid(const HyrAudioClip *clip) {
    return clip != NULL && clip->samples != NULL && clip->frames > 0u && clip->frames <= UINT32_MAX &&
           clip->sample_rate_hz >= 8000u && clip->sample_rate_hz <= 192000u &&
           (clip->channels == 1u || clip->channels == 2u) &&
           (clip->format == HYR_AUDIO_PCM_S16 || clip->format == HYR_AUDIO_PCM_F32);
}

HyrAudioStatus hyr_audio_play(HyrAudio *audio, HyrAudioPlayDesc desc, uint64_t *out_request_id) {
    HyrAudioCommand command;
    uint64_t request_id;
    if (audio == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION ||
        out_request_id == NULL || !clip_valid(&desc.clip) ||
        desc.bus >= HYR_AUDIO_BUS_COUNT || desc.pitch_q16 < Q16_MIN || desc.pitch_q16 > Q16_MAX ||
        !float_in_range(desc.gain, 0.0f, AUDIO_MAX_GAIN) ||
        !float_in_range(desc.pan, -1.0f, 1.0f) || desc.loop > 1u) {
        return HYR_AUDIO_INVALID;
    }
    if (audio->next_request_id == 0u || audio->next_request_id == UINT64_MAX) return HYR_AUDIO_CAPACITY;
    request_id = audio->next_request_id++;
    memset(&command, 0, sizeof(command));
    command.type = CMD_PLAY;
    command.request_id = request_id;
    command.data.play = desc;
    HyrAudioStatus status = enqueue(audio, command);
    if (status == HYR_AUDIO_OK) *out_request_id = request_id;
    return status;
}

HyrAudioStatus hyr_audio_stream_init(HyrAudioStream *stream, float *storage,
                                     uint32_t capacity_frames, uint32_t channels) {
    if (stream == NULL || storage == NULL || !is_power_of_two(capacity_frames) ||
        capacity_frames > (UINT32_MAX / 2u) || (channels != 1u && channels != 2u)) {
        return HYR_AUDIO_INVALID;
    }
    memset(stream, 0, sizeof(*stream));
    stream->samples = storage;
    stream->capacity_frames = capacity_frames;
    stream->channels = channels;
    atomic_init(&stream->write_frame, 0u);
    atomic_init(&stream->read_frame, 0u);
    atomic_init(&stream->finished, 0u);
    atomic_init(&stream->claimed, 0u);
    if (!atomic_is_lock_free(&stream->write_frame) || !atomic_is_lock_free(&stream->read_frame) ||
        !atomic_is_lock_free(&stream->finished) || !atomic_is_lock_free(&stream->claimed)) {
        return HYR_AUDIO_UNSUPPORTED;
    }
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_stream_push(HyrAudioStream *stream, const float *interleaved,
                                     uint32_t frames, uint32_t *written_frames) {
    uint32_t write_frame;
    uint32_t read_frame;
    uint32_t available;
    uint32_t count;
    if (stream == NULL || interleaved == NULL || written_frames == NULL ||
        stream->samples == NULL || frames == 0u) return HYR_AUDIO_INVALID;
    if (atomic_load_explicit(&stream->finished, memory_order_acquire) != 0u) return HYR_AUDIO_BUSY;
    write_frame = atomic_load_explicit(&stream->write_frame, memory_order_relaxed);
    read_frame = atomic_load_explicit(&stream->read_frame, memory_order_acquire);
    if ((uint32_t)(write_frame - read_frame) > stream->capacity_frames) return HYR_AUDIO_INVALID;
    available = stream->capacity_frames - (uint32_t)(write_frame - read_frame);
    count = frames < available ? frames : available;
    for (uint32_t i = 0u; i < count; ++i) {
        uint32_t slot = (uint32_t)((write_frame + i) & (stream->capacity_frames - 1u));
        for (uint32_t channel = 0u; channel < stream->channels; ++channel) {
            stream->samples[(size_t)slot * stream->channels + channel] =
                interleaved[(size_t)i * stream->channels + channel];
        }
    }
    atomic_store_explicit(&stream->write_frame, write_frame + count, memory_order_release);
    *written_frames = count;
    return count == frames ? HYR_AUDIO_OK : HYR_AUDIO_CAPACITY;
}

HyrAudioStatus hyr_audio_stream_finish(HyrAudioStream *stream) {
    if (stream == NULL || stream->samples == NULL) return HYR_AUDIO_INVALID;
    atomic_store_explicit(&stream->finished, 1u, memory_order_release);
    return HYR_AUDIO_OK;
}

HyrAudioStatus hyr_audio_play_stream(HyrAudio *audio, HyrAudioStream *stream, uint8_t bus,
                                    uint8_t priority, float gain, float pan,
                                    uint64_t *out_request_id) {
    HyrAudioCommand command;
    uint32_t expected = 0u;
    uint64_t request_id;
    if (audio == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION ||
        stream == NULL || out_request_id == NULL || stream->samples == NULL ||
        bus >= HYR_AUDIO_BUS_COUNT || !float_in_range(gain, 0.0f, AUDIO_MAX_GAIN) ||
        !float_in_range(pan, -1.0f, 1.0f) ||
        atomic_load_explicit(&stream->finished, memory_order_acquire) != 0u) {
        return HYR_AUDIO_INVALID;
    }
    if (!atomic_compare_exchange_strong_explicit(&stream->claimed, &expected, 1u,
                                                  memory_order_acq_rel, memory_order_acquire)) {
        return HYR_AUDIO_BUSY;
    }
    if (audio->next_request_id == 0u || audio->next_request_id == UINT64_MAX) {
        atomic_store_explicit(&stream->claimed, 0u, memory_order_release);
        return HYR_AUDIO_CAPACITY;
    }
    request_id = audio->next_request_id++;
    memset(&command, 0, sizeof(command));
    command.type = CMD_PLAY_STREAM;
    command.request_id = request_id;
    command.data.stream.stream = stream;
    command.data.stream.gain = gain;
    command.data.stream.pan = pan;
    command.data.stream.bus = bus;
    command.data.stream.priority = priority;
    HyrAudioStatus status = enqueue(audio, command);
    if (status == HYR_AUDIO_OK) *out_request_id = request_id;
    else atomic_store_explicit(&stream->claimed, 0u, memory_order_release);
    return status;
}

HyrAudioStatus hyr_audio_stop(HyrAudio *audio, uint64_t request_id) {
    HyrAudioCommand command;
    if (request_id == 0u) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = CMD_STOP;
    command.request_id = request_id;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_set_voice_gain(HyrAudio *audio, uint64_t request_id, float gain,
                                            uint32_t ramp_frames) {
    HyrAudioCommand command;
    if (audio == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION || request_id == 0u ||
        !float_in_range(gain, 0.0f, AUDIO_MAX_GAIN) ||
        ramp_frames > audio->sample_rate_hz * 60u) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = CMD_VOICE_GAIN;
    command.request_id = request_id;
    command.data.voice_gain.gain = gain;
    command.data.voice_gain.ramp_frames = ramp_frames;
    command.data.voice_gain.release_when_silent = 0u;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_fade_out(HyrAudio *audio, uint64_t request_id, uint32_t release_frames) {
    HyrAudioCommand command;
    if (audio == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION || request_id == 0u ||
        release_frames > audio->sample_rate_hz * 60u) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = CMD_VOICE_GAIN;
    command.request_id = request_id;
    command.data.voice_gain.gain = 0.0f;
    command.data.voice_gain.ramp_frames = release_frames;
    command.data.voice_gain.release_when_silent = 1u;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_pause(HyrAudio *audio, uint64_t request_id, uint8_t paused) {
    HyrAudioCommand command;
    if (request_id == 0u || paused > 1u) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = CMD_PAUSE;
    command.request_id = request_id;
    command.flags = paused;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_stop_all(HyrAudio *audio) {
    HyrAudioCommand command;
    memset(&command, 0, sizeof(command));
    command.type = CMD_STOP_ALL;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_set_bus(HyrAudio *audio, uint8_t bus, float gain, uint8_t muted) {
    HyrAudioCommand command;
    if (bus >= HYR_AUDIO_BUS_COUNT || muted > 1u || !float_in_range(gain, 0.0f, AUDIO_MAX_GAIN)) {
        return HYR_AUDIO_INVALID;
    }
    memset(&command, 0, sizeof(command));
    command.type = CMD_BUS;
    command.data.bus.bus = bus;
    command.data.bus.gain = gain;
    command.data.bus.muted = muted;
    return enqueue(audio, command);
}

HyrAudioStatus hyr_audio_set_profile(HyrAudio *audio, HyrAudioProfile profile) {
    HyrAudioCommand command;
    if (!profile_valid(profile)) return HYR_AUDIO_INVALID;
    memset(&command, 0, sizeof(command));
    command.type = CMD_PROFILE;
    command.data.profile = profile;
    return enqueue(audio, command);
}

static void voice_release(HyrAudioVoice *voice) {
    if (voice->is_stream && voice->stream != NULL) {
        atomic_store_explicit(&voice->stream->claimed, 0u, memory_order_release);
    }
    memset(voice, 0, sizeof(*voice));
}

static HyrAudioVoice *voice_allocate(HyrAudio *audio, uint8_t priority) {
    HyrAudioVoice *victim = NULL;
    for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
        HyrAudioVoice *voice = &audio->voices[i];
        if (voice->active == 0u) return voice;
        if (voice->priority <= priority &&
            (victim == NULL || voice->priority < victim->priority ||
             (voice->priority == victim->priority && voice->request_id < victim->request_id))) {
            victim = voice;
        }
    }
    if (victim != NULL) {
        voice_release(victim);
        atomic_fetch_add_explicit(&audio->voices_stolen, 1u, memory_order_relaxed);
    }
    return victim;
}

static void command_apply(HyrAudio *audio, const HyrAudioCommand *command) {
    if (command->type == CMD_PLAY || command->type == CMD_PLAY_STREAM) {
        uint8_t priority = command->type == CMD_PLAY ? command->data.play.priority : command->data.stream.priority;
        HyrAudioVoice *voice = voice_allocate(audio, priority);
        if (voice == NULL) {
            if (command->type == CMD_PLAY_STREAM && command->data.stream.stream != NULL) {
                atomic_store_explicit(&command->data.stream.stream->claimed, 0u, memory_order_release);
            }
            atomic_fetch_add_explicit(&audio->voices_rejected, 1u, memory_order_relaxed);
            return;
        }
        memset(voice, 0, sizeof(*voice));
        voice->active = 1u;
        voice->request_id = command->request_id;
        if (command->type == CMD_PLAY) {
            voice->clip = command->data.play.clip;
            voice->step_q32 = ((uint64_t)voice->clip.sample_rate_hz *
                               command->data.play.pitch_q16 * UINT64_C(65536)) /
                              audio->sample_rate_hz;
            voice->gain = command->data.play.gain;
            voice->gain_target = voice->gain;
            voice->pan = command->data.play.pan;
            voice->loop = command->data.play.loop;
            voice->priority = command->data.play.priority;
            voice->bus = command->data.play.bus;
        } else {
            voice->stream = command->data.stream.stream;
            voice->is_stream = 1u;
            voice->step_q32 = Q32_ONE;
            voice->gain = command->data.stream.gain;
            voice->gain_target = voice->gain;
            voice->pan = command->data.stream.pan;
            voice->priority = command->data.stream.priority;
            voice->bus = command->data.stream.bus;
        }
    } else if (command->type == CMD_STOP || command->type == CMD_PAUSE) {
        for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
            HyrAudioVoice *voice = &audio->voices[i];
            if (voice->active != 0u && voice->request_id == command->request_id) {
                if (command->type == CMD_STOP) voice_release(voice);
                else voice->paused = (uint8_t)command->flags;
                break;
            }
        }
    } else if (command->type == CMD_VOICE_GAIN) {
        for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
            HyrAudioVoice *voice = &audio->voices[i];
            if (voice->active != 0u && voice->request_id == command->request_id) {
                voice->gain_target = command->data.voice_gain.gain;
                voice->gain_ramp_remaining = command->data.voice_gain.ramp_frames;
                voice->release_when_silent = command->data.voice_gain.release_when_silent;
                if (voice->gain_ramp_remaining == 0u) {
                    voice->gain = voice->gain_target;
                    if (voice->release_when_silent != 0u && voice->gain_target == 0.0f) {
                        voice_release(voice);
                    }
                } else {
                    voice->gain_step = (voice->gain_target - voice->gain) /
                                       (float)voice->gain_ramp_remaining;
                }
                break;
            }
        }
    } else if (command->type == CMD_STOP_ALL) {
        for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
            if (audio->voices[i].active != 0u) voice_release(&audio->voices[i]);
        }
    } else if (command->type == CMD_BUS) {
        audio->bus_gain[command->data.bus.bus] = command->data.bus.gain;
        audio->bus_muted[command->data.bus.bus] = command->data.bus.muted;
    } else if (command->type == CMD_PROFILE) {
        audio->profile = command->data.profile;
    }
}

static void consume_commands(HyrAudio *audio) {
    uint32_t read_index = atomic_load_explicit(&audio->command_read, memory_order_relaxed);
    uint32_t write_index = atomic_load_explicit(&audio->command_write, memory_order_acquire);
    while (read_index != write_index) {
        const HyrAudioCommand command = audio->commands[read_index & (HYR_AUDIO_MAX_COMMANDS - 1u)];
        command_apply(audio, &command);
        ++read_index;
    }
    atomic_store_explicit(&audio->command_read, read_index, memory_order_release);
}

static float clean_sample(float value) {
    if (!(value >= -16.0f && value <= 16.0f)) return 0.0f;
    return value;
}

static float clip_sample(const HyrAudioClip *clip, uint64_t frame, uint8_t channel) {
    uint64_t index = frame * clip->channels + channel;
    if (clip->format == HYR_AUDIO_PCM_S16) {
        const int16_t *samples = (const int16_t *)clip->samples;
        return (float)samples[index] * (1.0f / 32768.0f);
    }
    return clean_sample(((const float *)clip->samples)[index]);
}

static void clip_voice_sample(HyrAudio *audio, HyrAudioVoice *voice, float *left, float *right) {
    const uint64_t end_q32 = voice->clip.frames << 32u;
    uint64_t frame;
    uint64_t next;
    float fraction = 0.0f;
    float l;
    float r;
    if (voice->cursor_q32 >= end_q32) {
        if (voice->loop != 0u) voice->cursor_q32 %= end_q32;
        else { voice_release(voice); return; }
    }
    frame = voice->cursor_q32 >> 32u;
    next = frame + 1u;
    if (next >= voice->clip.frames) next = voice->loop != 0u ? 0u : frame;
    if (audio->profile.interpolation == HYR_AUDIO_INTERPOLATE_LINEAR) {
        fraction = (float)(uint32_t)voice->cursor_q32 * (1.0f / 4294967296.0f);
    }
    l = clip_sample(&voice->clip, frame, 0u);
    if (voice->clip.channels == 2u) r = clip_sample(&voice->clip, frame, 1u);
    else r = l;
    if (fraction > 0.0f) {
        float next_l = clip_sample(&voice->clip, next, 0u);
        float next_r = voice->clip.channels == 2u ? clip_sample(&voice->clip, next, 1u) : next_l;
        l += (next_l - l) * fraction;
        r += (next_r - r) * fraction;
    }
    *left = l;
    *right = r;
    if (UINT64_MAX - voice->cursor_q32 < voice->step_q32) {
        voice_release(voice);
    } else {
        voice->cursor_q32 += voice->step_q32;
        if (voice->loop == 0u && voice->cursor_q32 >= end_q32) voice_release(voice);
    }
}

static int stream_voice_sample(HyrAudio *audio, HyrAudioVoice *voice, float *left, float *right) {
    HyrAudioStream *stream = voice->stream;
    uint32_t read_frame;
    uint32_t write_frame;
    uint32_t slot;
    float l;
    float r;
    if (stream == NULL) { voice_release(voice); return 0; }
    read_frame = atomic_load_explicit(&stream->read_frame, memory_order_relaxed);
    write_frame = atomic_load_explicit(&stream->write_frame, memory_order_acquire);
    if (read_frame == write_frame) {
        if (atomic_load_explicit(&stream->finished, memory_order_acquire) != 0u) {
            voice_release(voice);
            return 0;
        }
        atomic_fetch_add_explicit(&audio->stream_underruns, 1u, memory_order_relaxed);
        *left = 0.0f;
        *right = 0.0f;
        return 1;
    }
    slot = (uint32_t)(read_frame & (stream->capacity_frames - 1u));
    l = clean_sample(stream->samples[(size_t)slot * stream->channels]);
    if (stream->channels == 2u) r = clean_sample(stream->samples[(size_t)slot * 2u + 1u]);
    else r = l;
    atomic_store_explicit(&stream->read_frame, read_frame + 1u, memory_order_release);
    *left = l;
    *right = r;
    return 1;
}

static void mix_voices(HyrAudio *audio, float *left, float *right) {
    float mix_l = 0.0f;
    float mix_r = 0.0f;
    for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
        HyrAudioVoice *voice = &audio->voices[i];
        float voice_l = 0.0f;
        float voice_r = 0.0f;
        float left_gain;
        float right_gain;
        if (voice->active == 0u || voice->paused != 0u) continue;
        if (voice->gain_ramp_remaining > 0u) {
            voice->gain += voice->gain_step;
            --voice->gain_ramp_remaining;
            if (voice->gain_ramp_remaining == 0u) {
                voice->gain = voice->gain_target;
                if (voice->release_when_silent != 0u && voice->gain_target == 0.0f) {
                    voice_release(voice);
                    continue;
                }
            }
        }
        if (voice->is_stream != 0u) {
            if (!stream_voice_sample(audio, voice, &voice_l, &voice_r)) continue;
        } else {
            clip_voice_sample(audio, voice, &voice_l, &voice_r);
            if (voice->active == 0u) continue;
        }
        left_gain = voice->gain * (voice->bus == HYR_AUDIO_BUS_MASTER ? 1.0f :
                                    audio->bus_smooth_gain[voice->bus]);
        right_gain = left_gain;
        if (voice->pan < 0.0f) right_gain *= 1.0f + voice->pan;
        else if (voice->pan > 0.0f) left_gain *= 1.0f - voice->pan;
        mix_l += voice_l * left_gain;
        mix_r += voice_r * right_gain;
    }
    *left = mix_l * audio->bus_smooth_gain[HYR_AUDIO_BUS_MASTER];
    *right = mix_r * audio->bus_smooth_gain[HYR_AUDIO_BUS_MASTER];
}

static uint32_t random_next(HyrAudio *audio) {
    uint32_t value = audio->dither_state;
    value ^= value << 13u;
    value ^= value >> 17u;
    value ^= value << 5u;
    audio->dither_state = value == 0u ? UINT32_C(0x6d2b79f5) : value;
    return audio->dither_state;
}

static float random_unit(HyrAudio *audio) {
    return (float)(random_next(audio) & UINT32_C(0x00ffffff)) * (1.0f / 16777216.0f);
}

static float saturate(float value, float drive) {
    float magnitude = value < 0.0f ? -value : value;
    if (drive <= 0.0f) return value;
    return value * (1.0f + drive) / (1.0f + drive * magnitude);
}

static float quantize(HyrAudio *audio, float value, uint16_t bit_depth) {
    int32_t levels = (INT32_C(1) << (bit_depth - 1u)) - 1;
    float scale = (float)levels;
    float dither = (random_unit(audio) - random_unit(audio)) / scale;
    float scaled;
    int32_t quantized;
    value = clean_sample(value);
    if (value > 1.0f) value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    scaled = (value + dither) * scale;
    quantized = (int32_t)(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.5f);
    if (quantized > levels) quantized = levels;
    if (quantized < -levels) quantized = -levels;
    return (float)quantized / scale;
}

static void process_profile(HyrAudio *audio, float left, float right, float *out_l, float *out_r) {
    float mid;
    float side;
    float alpha;
    float maximum;
    float peak;
    float target_gain;
    float previous_l = audio->filter_left;
    float previous_r = audio->filter_right;
    left = saturate(left, audio->profile.drive);
    right = saturate(right, audio->profile.drive);
    mid = (left + right) * 0.5f;
    side = (left - right) * 0.5f;
    if (audio->profile.channels == 1u) {
        left = mid;
        right = mid;
    } else {
        left = mid + side * audio->profile.stereo_width;
        right = mid - side * audio->profile.stereo_width;
    }
    if (audio->profile.lowpass_hz == 0u) {
        alpha = 1.0f;
    } else {
        float cutoff = (float)clamp_lowpass(audio->profile.lowpass_hz, audio->sample_rate_hz);
        alpha = (6.283185307f * cutoff) /
                (6.283185307f * cutoff + (float)audio->sample_rate_hz);
    }
    audio->filter_left = previous_l + alpha * (left - previous_l);
    audio->filter_right = previous_r + alpha * (right - previous_r);
    peak = audio->filter_left < 0.0f ? -audio->filter_left : audio->filter_left;
    {
        float right_peak = audio->filter_right < 0.0f ? -audio->filter_right : audio->filter_right;
        if (right_peak > peak) peak = right_peak;
    }
    target_gain = peak > 0.95f ? 0.95f / peak : 1.0f;
    if (target_gain < audio->limiter_gain) {
        audio->limiter_gain = target_gain;
    } else {
        uint32_t process_rate = audio->profile.virtual_rate_hz;
        float release_step;
        if (process_rate > audio->sample_rate_hz) process_rate = audio->sample_rate_hz;
        release_step = 20.0f / (float)process_rate;
        if (release_step > 1.0f) release_step = 1.0f;
        audio->limiter_gain += (target_gain - audio->limiter_gain) * release_step;
        if (audio->limiter_gain > target_gain) audio->limiter_gain = target_gain;
    }
    left = quantize(audio, audio->filter_left * audio->limiter_gain, audio->profile.bit_depth);
    right = quantize(audio, audio->filter_right * audio->limiter_gain, audio->profile.bit_depth);
    maximum = 0.98f;
    if (left > maximum || left < -maximum) atomic_fetch_add_explicit(&audio->clipped_samples, 1u, memory_order_relaxed);
    if (right > maximum || right < -maximum) atomic_fetch_add_explicit(&audio->clipped_samples, 1u, memory_order_relaxed);
    if (left > maximum) left = maximum;
    if (left < -maximum) left = -maximum;
    if (right > maximum) right = maximum;
    if (right < -maximum) right = -maximum;
    *out_l = left;
    *out_r = right;
}

static void update_bus_gains(HyrAudio *audio) {
    float step = 200.0f / (float)audio->sample_rate_hz;
    if (step > 1.0f) step = 1.0f;
    for (size_t i = 0u; i < HYR_AUDIO_BUS_COUNT; ++i) {
        float target = audio->bus_muted[i] != 0u ? 0.0f : audio->bus_gain[i];
        float current = audio->bus_smooth_gain[i];
        if (current < target) {
            current += step;
            if (current > target) current = target;
        } else if (current > target) {
            current -= step;
            if (current < target) current = target;
        }
        audio->bus_smooth_gain[i] = current;
    }
}

HyrAudioStatus hyr_audio_render_f32(HyrAudio *audio, float *stereo_output, uint32_t frames) {
    uint32_t active = 0u;
    uint32_t effective_rate;
    if (audio == NULL || stereo_output == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION ||
        frames == 0u || frames > audio->max_block_frames) return HYR_AUDIO_INVALID;
    consume_commands(audio);
    effective_rate = audio->profile.virtual_rate_hz;
    if (effective_rate > audio->sample_rate_hz) effective_rate = audio->sample_rate_hz;
    for (uint32_t frame = 0u; frame < frames; ++frame) {
        float mixed_l;
        float mixed_r;
        update_bus_gains(audio);
        mix_voices(audio, &mixed_l, &mixed_r);
        audio->rate_phase += effective_rate;
        if (audio->rate_phase >= audio->sample_rate_hz) {
            audio->rate_phase -= audio->sample_rate_hz;
            process_profile(audio, mixed_l, mixed_r, &audio->held_left, &audio->held_right);
        }
        stereo_output[(size_t)frame * 2u] = audio->held_left;
        stereo_output[(size_t)frame * 2u + 1u] = audio->held_right;
    }
    for (size_t i = 0u; i < HYR_AUDIO_MAX_VOICES; ++i) {
        if (audio->voices[i].active != 0u) ++active;
    }
    atomic_store_explicit(&audio->active_voice_count, active, memory_order_release);
    atomic_fetch_add_explicit(&audio->rendered_frames, frames, memory_order_relaxed);
    return HYR_AUDIO_OK;
}

void hyr_audio_stats_read(const HyrAudio *audio, HyrAudioStats *out) {
    uint32_t write_index;
    uint32_t read_index;
    if (audio == NULL || out == NULL || audio->abi_version != HYR_AUDIO_ABI_VERSION) return;
    write_index = atomic_load_explicit(&audio->command_write, memory_order_acquire);
    read_index = atomic_load_explicit(&audio->command_read, memory_order_acquire);
    out->rendered_frames = (uint64_t)atomic_load_explicit(&audio->rendered_frames, memory_order_relaxed);
    out->stream_underruns = (uint64_t)atomic_load_explicit(&audio->stream_underruns, memory_order_relaxed);
    out->voices_stolen = (uint64_t)atomic_load_explicit(&audio->voices_stolen, memory_order_relaxed);
    out->voices_rejected = (uint64_t)atomic_load_explicit(&audio->voices_rejected, memory_order_relaxed);
    out->clipped_samples = (uint64_t)atomic_load_explicit(&audio->clipped_samples, memory_order_relaxed);
    out->active_voices = atomic_load_explicit(&audio->active_voice_count, memory_order_acquire);
    out->queued_commands = (uint32_t)(write_index - read_index);
}
