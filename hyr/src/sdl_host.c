#include "hyr/hyr_sdl.h"

#include <stdio.h>
#include <string.h>

#define F_TRANSFORM UINT32_C(1)
#define F_SPRITE UINT32_C(8)

static void close_controller(HyrSdlHost *host, uint32_t slot) {
    if (host->controllers[slot] != NULL) {
        SDL_GameControllerClose(host->controllers[slot]);
    }
    host->controllers[slot] = NULL;
    host->controller_ids[slot] = -1;
    memset(&host->input.controllers[slot], 0,
           sizeof(host->input.controllers[slot]));
}

static void open_controller(HyrSdlHost *host, int device_index) {
    uint32_t slot;
    SDL_GameController *controller;
    SDL_Joystick *joystick;
    SDL_JoystickID instance_id;

    if (device_index < 0 || SDL_IsGameController(device_index) == SDL_FALSE) return;
    for (slot = 0u; slot < HYR_SDL_MAX_CONTROLLERS; ++slot) {
        if (host->controllers[slot] == NULL) break;
    }
    if (slot >= HYR_SDL_MAX_CONTROLLERS) return;

    controller = SDL_GameControllerOpen(device_index);
    if (controller == NULL) return;
    joystick = SDL_GameControllerGetJoystick(controller);
    if (joystick == NULL) {
        SDL_GameControllerClose(controller);
        return;
    }
    instance_id = SDL_JoystickInstanceID(joystick);
    if (instance_id < 0) {
        SDL_GameControllerClose(controller);
        return;
    }
    host->controllers[slot] = controller;
    host->controller_ids[slot] = instance_id;
}

static void poll_controllers(HyrSdlHost *host) {
    uint32_t slot;
    for (slot = 0u; slot < HYR_SDL_MAX_CONTROLLERS; ++slot) {
        HyrSdlControllerState *state = &host->input.controllers[slot];
        SDL_GameController *controller = host->controllers[slot];
        int button;
        int axis;
        if (controller == NULL || SDL_GameControllerGetAttached(controller) == SDL_FALSE) {
            if (controller != NULL) close_controller(host, slot);
            continue;
        }
        state->connected = 1u;
        state->buttons = 0u;
        for (button = 0; button < SDL_CONTROLLER_BUTTON_MAX && button < 32; ++button) {
            if (SDL_GameControllerGetButton(
                    controller, (SDL_GameControllerButton)button) != 0u) {
                state->buttons |= UINT32_C(1) << (unsigned)button;
            }
        }
        for (axis = 0; axis < SDL_CONTROLLER_AXIS_MAX; ++axis) {
            state->axes[axis] = SDL_GameControllerGetAxis(
                controller, (SDL_GameControllerAxis)axis);
        }
    }
}

static void audio_callback(void *userdata, Uint8 *stream, int length) {
    HyrAudioMixer *mixer = (HyrAudioMixer *)userdata;
    size_t frames;
    if (stream == NULL || length <= 0) return;
    memset(stream, 0, (size_t)length);
    if (mixer == NULL) return;
    frames = (size_t)length / (2u * sizeof(int16_t));
    (void)hyr_audio_mix_i16(mixer, (int16_t *)stream, frames);
}

static HyrSdlStatus sdl_failure(void) {
    return HYR_SDL_FAILURE;
}

HyrSdlStatus hyr_sdl_host_open(
    HyrSdlHost *host,
    const char *title,
    int width,
    int height,
    uint32_t window_flags) {
    SDL_RendererInfo info;
    if (host == NULL || title == NULL || width < 64 || height < 64 ||
        width > 16384 || height > 16384) return HYR_SDL_INVALID;
    memset(host, 0, sizeof(*host));

    if (SDL_InitSubSystem(
            SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        return HYR_SDL_UNAVAILABLE;
    }
    host->initialized = 1u;
    host->window = SDL_CreateWindow(
        title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, (Uint32)(window_flags | SDL_WINDOW_RESIZABLE));
    if (host->window == NULL) {
        hyr_sdl_host_close(host);
        return sdl_failure();
    }
    host->renderer = SDL_CreateRenderer(
        host->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (host->renderer == NULL ||
        SDL_GetRendererInfo(host->renderer, &info) != 0 ||
        (info.flags & SDL_RENDERER_ACCELERATED) == 0u) {
        hyr_sdl_host_close(host);
        return HYR_SDL_NOT_ACCELERATED;
    }
    (void)snprintf(host->renderer_name, sizeof(host->renderer_name), "%s",
                   info.name != NULL ? info.name : "SDL accelerated renderer");
    (void)SDL_SetRenderDrawBlendMode(host->renderer, SDL_BLENDMODE_BLEND);
    {
        int device_index;
        for (device_index = 0; device_index < SDL_NumJoysticks(); ++device_index) {
            open_controller(host, device_index);
        }
    }
    return HYR_SDL_OK;
}

HyrSdlStatus hyr_sdl_host_poll(HyrSdlHost *host, HyrSdlInputState *out_state) {
    SDL_Event event;
    if (host == NULL || out_state == NULL || host->initialized != 1u) {
        return HYR_SDL_INVALID;
    }
    host->input.wheel_x = 0;
    host->input.wheel_y = 0;
    while (SDL_PollEvent(&event) != 0) {
        switch (event.type) {
            case SDL_QUIT:
                host->input.quit_requested = 1u;
                break;
            case SDL_KEYDOWN:
            case SDL_KEYUP:
                if (event.key.keysym.scancode >= 0 &&
                    event.key.keysym.scancode < SDL_NUM_SCANCODES) {
                    host->input.keys[event.key.keysym.scancode] =
                        event.type == SDL_KEYDOWN ? 1u : 0u;
                }
                break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    memset(host->input.keys, 0, sizeof(host->input.keys));
                }
                break;
            case SDL_CONTROLLERDEVICEADDED:
                open_controller(host, event.cdevice.which);
                break;
            case SDL_CONTROLLERDEVICEREMOVED: {
                uint32_t slot;
                for (slot = 0u; slot < HYR_SDL_MAX_CONTROLLERS; ++slot) {
                    if (host->controller_ids[slot] == event.cdevice.which) {
                        close_controller(host, slot);
                        break;
                    }
                }
                break;
            }
            case SDL_MOUSEWHEEL:
                host->input.wheel_x += event.wheel.x;
                host->input.wheel_y += event.wheel.y;
                break;
            default:
                break;
        }
    }
    {
        int x = 0;
        int y = 0;
        Uint32 buttons = SDL_GetMouseState(&x, &y);
        host->input.mouse_x = x;
        host->input.mouse_y = y;
        host->input.mouse_buttons = (uint32_t)buttons;
    }
    poll_controllers(host);
    *out_state = host->input;
    return HYR_SDL_OK;
}

static HyrSdlStatus ensure_texture(
    HyrSdlHost *host,
    const HyrTextureSlot *slot,
    uint32_t index) {
    HyrSdlTextureCacheEntry *cache = &host->textures[index];
    if (slot->active != 1u) {
        if (cache->texture != NULL) SDL_DestroyTexture(cache->texture);
        memset(cache, 0, sizeof(*cache));
        return HYR_SDL_OK;
    }
    if (cache->texture != NULL && cache->generation == slot->generation &&
        cache->content_hash == slot->content_hash) return HYR_SDL_OK;

    if (cache->texture != NULL) SDL_DestroyTexture(cache->texture);
    cache->texture = SDL_CreateTexture(
        host->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
        (int)slot->width, (int)slot->height);
    if (cache->texture == NULL ||
        SDL_UpdateTexture(cache->texture, NULL, slot->pixels,
                          (int)(slot->pitch_pixels * sizeof(uint32_t))) != 0) {
        if (cache->texture != NULL) SDL_DestroyTexture(cache->texture);
        memset(cache, 0, sizeof(*cache));
        return sdl_failure();
    }
    (void)SDL_SetTextureBlendMode(cache->texture, SDL_BLENDMODE_BLEND);
    cache->generation = slot->generation;
    cache->content_hash = slot->content_hash;
    return HYR_SDL_OK;
}

HyrSdlStatus hyr_sdl_host_present(
    HyrSdlHost *host,
    const HyrWorld *world,
    HyrCamera camera,
    uint32_t clear_argb) {
    HyrDrawCommand commands[HYR_MAX_ENTITIES];
    size_t command_count = 0u;
    size_t command_index;
    uint32_t texture_index;

    if (host == NULL || world == NULL || host->initialized != 1u) {
        return HYR_SDL_INVALID;
    }

    /* CPU and accelerated presenters consume the same validated, stable draw list. */
    {
        HyrStatus status = hyr_build_draw_list(
            world, camera, commands, HYR_MAX_ENTITIES, &command_count);
        if (status != HYR_OK) return HYR_SDL_INVALID;
    }

    for (texture_index = 0u; texture_index < HYR_MAX_TEXTURES; ++texture_index) {
        int referenced = 0;
        for (command_index = 0u; command_index < command_count; ++command_index) {
            if (commands[command_index].texture_generation != 0u &&
                commands[command_index].texture_index == texture_index) {
                referenced = 1;
                break;
            }
        }
        if (referenced != 0) {
            HyrSdlStatus status = ensure_texture(
                host, &world->textures[texture_index], texture_index);
            if (status != HYR_SDL_OK) return status;
        } else if (world->textures[texture_index].active != 1u &&
                   host->textures[texture_index].texture != NULL) {
            SDL_DestroyTexture(host->textures[texture_index].texture);
            memset(&host->textures[texture_index], 0,
                   sizeof(host->textures[texture_index]));
        }
    }

    (void)SDL_SetRenderDrawColor(host->renderer,
        (Uint8)((clear_argb >> 16) & 255u),
        (Uint8)((clear_argb >> 8) & 255u),
        (Uint8)(clear_argb & 255u),
        (Uint8)(clear_argb >> 24));
    if (SDL_RenderClear(host->renderer) != 0) return sdl_failure();

    for (command_index = 0u; command_index < command_count; ++command_index) {
        const HyrDrawCommand *command = &commands[command_index];
        SDL_Rect destination = {
            (int)command->x,
            (int)command->y,
            (int)command->width,
            (int)command->height
        };

        if (command->texture_generation != 0u) {
            SDL_Rect source;
            SDL_Texture *texture =
                host->textures[command->texture_index].texture;
            source.x = (int)command->source_x;
            source.y = (int)command->source_y;
            source.w = (int)command->source_width;
            source.h = (int)command->source_height;
            (void)SDL_SetTextureColorMod(texture,
                (Uint8)((command->color >> 16) & 255u),
                (Uint8)((command->color >> 8) & 255u),
                (Uint8)(command->color & 255u));
            (void)SDL_SetTextureAlphaMod(texture, (Uint8)(command->color >> 24));
            if (SDL_RenderCopy(host->renderer, texture, &source, &destination) != 0) {
                return sdl_failure();
            }
        } else {
            (void)SDL_SetRenderDrawColor(host->renderer,
                (Uint8)((command->color >> 16) & 255u),
                (Uint8)((command->color >> 8) & 255u),
                (Uint8)(command->color & 255u),
                (Uint8)(command->color >> 24));
            if (SDL_RenderFillRect(host->renderer, &destination) != 0) {
                return sdl_failure();
            }
        }
    }

    SDL_RenderPresent(host->renderer);
    return HYR_SDL_OK;
}

HyrSdlStatus hyr_sdl_audio_start(HyrSdlHost *host, HyrAudioMixer *mixer) {
    SDL_AudioSpec wanted;
    SDL_AudioSpec obtained;
    if (host == NULL || mixer == NULL || host->initialized != 1u ||
        mixer->sample_rate == 0u || mixer->sample_rate > INT32_MAX) return HYR_SDL_INVALID;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return HYR_SDL_UNAVAILABLE;
    host->audio_initialized = 1u;
    if (host->audio_device != 0u) SDL_CloseAudioDevice(host->audio_device);
    SDL_zero(wanted);
    wanted.freq = (int)mixer->sample_rate;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = 2u;
    wanted.samples = 1024u;
    wanted.callback = audio_callback;
    wanted.userdata = mixer;
    host->audio_device = SDL_OpenAudioDevice(NULL, 0, &wanted, &obtained, 0);
    if (host->audio_device == 0u) return HYR_SDL_UNAVAILABLE;
    if (obtained.freq != wanted.freq || obtained.format != wanted.format ||
        obtained.channels != wanted.channels) {
        SDL_CloseAudioDevice(host->audio_device);
        host->audio_device = 0u;
        return HYR_SDL_FAILURE;
    }
    host->audio_mixer = mixer;
    SDL_PauseAudioDevice(host->audio_device, 0);
    return HYR_SDL_OK;
}


void hyr_sdl_audio_lock(HyrSdlHost *host) {
    if (host != NULL && host->audio_device != 0u) {
        SDL_LockAudioDevice(host->audio_device);
    }
}

void hyr_sdl_audio_unlock(HyrSdlHost *host) {
    if (host != NULL && host->audio_device != 0u) {
        SDL_UnlockAudioDevice(host->audio_device);
    }
}

void hyr_sdl_host_close(HyrSdlHost *host) {
    uint32_t index;
    if (host == NULL) return;
    if (host->audio_device != 0u) {
        SDL_PauseAudioDevice(host->audio_device, 1);
        SDL_CloseAudioDevice(host->audio_device);
    }
    for (index = 0u; index < HYR_SDL_MAX_CONTROLLERS; ++index) {
        close_controller(host, index);
    }
    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        if (host->textures[index].texture != NULL) {
            SDL_DestroyTexture(host->textures[index].texture);
        }
    }
    if (host->renderer != NULL) SDL_DestroyRenderer(host->renderer);
    if (host->window != NULL) SDL_DestroyWindow(host->window);
    if (host->audio_initialized == 1u) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    if (host->initialized == 1u) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    }
    memset(host, 0, sizeof(*host));
}
