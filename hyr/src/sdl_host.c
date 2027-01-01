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
    {
        uint32_t existing;
        for (existing = 0u; existing < HYR_SDL_MAX_CONTROLLERS; ++existing) {
            if (host->controllers[existing] != NULL &&
                host->controller_ids[existing] == instance_id) {
                SDL_GameControllerClose(controller);
                return;
            }
        }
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
    HyrAudioEngine *engine = (HyrAudioEngine *)userdata;
    size_t bytes_per_frame;
    size_t frames;
    if (stream == NULL || length <= 0) return;
    memset(stream, 0, (size_t)length);
    if (engine == NULL || engine->config.output_channels != 2u) return;
    bytes_per_frame = (size_t)engine->config.output_channels * sizeof(float);
    frames = (size_t)length / bytes_per_frame;
    if (frames == 0u || frames > UINT32_MAX) return;
    (void)hyr_audio_render_f32(engine, (float *)(void *)stream,
                              (size_t)length / sizeof(float), (uint32_t)frames);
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
    {
        uint32_t slot;
        for (slot = 0u; slot < HYR_SDL_MAX_CONTROLLERS; ++slot) {
            host->controller_ids[slot] = -1;
        }
    }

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
    memcpy(host->previous_keys, host->input.keys, sizeof(host->previous_keys));
    host->previous_mouse_buttons = host->input.mouse_buttons;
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

static HyrSdlStatus sdl_present_internal(
    HyrSdlHost *host,
    const HyrWorld *world,
    HyrCamera camera,
    uint32_t clear_argb,
    uint32_t selected_index,
    uint32_t selected_generation) {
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

    if (selected_generation != 0u && selected_index < HYR_MAX_ENTITIES) {
        for (command_index = 0u; command_index < command_count; ++command_index) {
            const HyrDrawCommand *command = &commands[command_index];
            if (command->entity_index == selected_index &&
                command->entity_generation == selected_generation) {
                SDL_Rect outline = {
                    (int)command->x - 2,
                    (int)command->y - 2,
                    (int)command->width + 4,
                    (int)command->height + 4
                };
                int center_x = (int)command->x + (int)command->width / 2;
                int center_y = (int)command->y + (int)command->height / 2;
                (void)SDL_SetRenderDrawColor(host->renderer, 255u, 196u, 0u, 255u);
                if (SDL_RenderDrawRect(host->renderer, &outline) != 0 ||
                    SDL_RenderDrawLine(host->renderer, center_x - 5, center_y,
                                       center_x + 5, center_y) != 0 ||
                    SDL_RenderDrawLine(host->renderer, center_x, center_y - 5,
                                       center_x, center_y + 5) != 0) {
                    return sdl_failure();
                }
                break;
            }
        }
    }

    SDL_RenderPresent(host->renderer);
    return HYR_SDL_OK;
}

HyrSdlStatus hyr_sdl_host_present(
    HyrSdlHost *host,
    const HyrWorld *world,
    HyrCamera camera,
    uint32_t clear_argb) {
    return sdl_present_internal(host, world, camera, clear_argb, 0u, 0u);
}

static int key_just_pressed(const HyrSdlHost *host, SDL_Scancode code) {
    return host->input.keys[code] != 0u && host->previous_keys[code] == 0u;
}

HyrSdlStatus hyr_sdl_scene_editor_update(
    HyrSdlHost *host,
    HyrSceneEditor *editor,
    HyrCamera camera,
    int32_t snap_step_q16) {
    HyrWorld *world;
    uint32_t left_button = SDL_BUTTON(SDL_BUTTON_LEFT);
    int ctrl_down;
    int shift_down;
    int64_t step;
    int64_t move_x = 0;
    int64_t move_y = 0;

    if (host == NULL || editor == NULL || editor->world == NULL ||
        host->initialized != 1u || snap_step_q16 < 0 ||
        snap_step_q16 > INT32_C(64) * HYR_Q16_ONE) {
        return HYR_SDL_INVALID;
    }
    world = editor->world;

    ctrl_down = host->input.keys[SDL_SCANCODE_LCTRL] != 0u ||
        host->input.keys[SDL_SCANCODE_RCTRL] != 0u;
    shift_down = host->input.keys[SDL_SCANCODE_LSHIFT] != 0u ||
        host->input.keys[SDL_SCANCODE_RSHIFT] != 0u;

    if (ctrl_down != 0 && key_just_pressed(host, SDL_SCANCODE_Z)) {
        HyrStatus status = hyr_scene_editor_undo(editor);
        if (status != HYR_OK && status != HYR_STALE) return HYR_SDL_INVALID;
    } else if (ctrl_down != 0 && key_just_pressed(host, SDL_SCANCODE_Y)) {
        HyrStatus status = hyr_scene_editor_redo(editor);
        if (status != HYR_OK && status != HYR_STALE) return HYR_SDL_INVALID;
    } else if (key_just_pressed(host, SDL_SCANCODE_ESCAPE)) {
        editor->selected = (HyrHandle){0u, 0u, 0u};
    }

    if ((host->input.mouse_buttons & left_button) != 0u &&
        (host->previous_mouse_buttons & left_button) == 0u) {
        HyrDrawCommand commands[HYR_MAX_ENTITIES];
        size_t command_count = 0u;
        size_t index;
        int selected = 0;
        HyrStatus status = hyr_build_draw_list(
            world, camera, commands, HYR_MAX_ENTITIES, &command_count);
        if (status != HYR_OK) return HYR_SDL_INVALID;

        /* Search from the last draw command so the topmost sprite wins. */
        for (index = command_count; index > 0u; --index) {
            const HyrDrawCommand *command = &commands[index - 1u];
            int64_t right = (int64_t)command->x + command->width;
            int64_t bottom = (int64_t)command->y + command->height;
            if ((int64_t)host->input.mouse_x >= command->x &&
                (int64_t)host->input.mouse_x < right &&
                (int64_t)host->input.mouse_y >= command->y &&
                (int64_t)host->input.mouse_y < bottom) {
                HyrHandle handle = {
                    world->world_id,
                    command->entity_index,
                    command->entity_generation
                };
                status = hyr_scene_editor_select(editor, handle);
                if (status != HYR_OK) return HYR_SDL_INVALID;
                selected = 1;
                break;
            }
        }
        if (selected == 0) editor->selected = (HyrHandle){0u, 0u, 0u};
    }

    step = snap_step_q16 == 0 ? HYR_Q16_ONE / 4 : snap_step_q16;
    if (shift_down != 0) step *= 4;
    if (host->input.keys[SDL_SCANCODE_LEFT] != 0u ||
        host->input.keys[SDL_SCANCODE_A] != 0u) move_x -= step;
    if (host->input.keys[SDL_SCANCODE_RIGHT] != 0u ||
        host->input.keys[SDL_SCANCODE_D] != 0u) move_x += step;
    if (host->input.keys[SDL_SCANCODE_UP] != 0u ||
        host->input.keys[SDL_SCANCODE_W] != 0u) move_y -= step;
    if (host->input.keys[SDL_SCANCODE_DOWN] != 0u ||
        host->input.keys[SDL_SCANCODE_S] != 0u) move_y += step;

    if (move_x == 0 && move_y == 0) {
        uint32_t slot;
        for (slot = 0u; slot < HYR_SDL_MAX_CONTROLLERS; ++slot) {
            const HyrSdlControllerState *controller = &host->input.controllers[slot];
            int32_t axis_x;
            int32_t axis_y;
            if (controller->connected == 0u) continue;
            axis_x = controller->axes[SDL_CONTROLLER_AXIS_LEFTX];
            axis_y = controller->axes[SDL_CONTROLLER_AXIS_LEFTY];
            if (axis_x > 6000 || axis_x < -6000) {
                move_x = (int64_t)axis_x * step / 32767;
            }
            if (axis_y > 6000 || axis_y < -6000) {
                move_y = (int64_t)axis_y * step / 32767;
            }
            break;
        }
    }

    if ((move_x != 0 || move_y != 0) &&
        editor->selected.generation != 0u &&
        editor->selected.world_id == world->world_id &&
        editor->selected.index < HYR_MAX_ENTITIES) {
        HyrEntity *entity = &world->entities[editor->selected.index];
        HyrTransform transform;
        HyrStatus status;
        int64_t new_x;
        int64_t new_y;

        if (entity->active != 1u ||
            entity->generation != editor->selected.generation) {
            editor->selected = (HyrHandle){0u, 0u, 0u};
            return HYR_SDL_OK;
        }
        transform = entity->transform;
        new_x = (int64_t)transform.x + move_x;
        new_y = (int64_t)transform.y + move_y;
        if (new_x < INT32_MIN || new_x > INT32_MAX ||
            new_y < INT32_MIN || new_y > INT32_MAX) {
            return HYR_SDL_INVALID;
        }
        transform.x = (int32_t)new_x;
        transform.y = (int32_t)new_y;
        status = hyr_scene_editor_transform(editor, transform);
        if (status != HYR_OK) return HYR_SDL_INVALID;
    }
    return HYR_SDL_OK;
}

HyrSdlStatus hyr_sdl_scene_editor_present(
    HyrSdlHost *host,
    HyrSceneEditor *editor,
    HyrCamera camera,
    uint32_t clear_argb) {
    if (editor == NULL || editor->world == NULL) return HYR_SDL_INVALID;
    if (editor->selected.world_id != editor->world->world_id) {
        return sdl_present_internal(
            host, editor->world, camera, clear_argb, 0u, 0u);
    }
    return sdl_present_internal(
        host, editor->world, camera, clear_argb,
        editor->selected.index, editor->selected.generation);
}

HyrSdlStatus hyr_sdl_audio_start(HyrSdlHost *host, HyrAudioEngine *engine) {
    SDL_AudioSpec wanted;
    SDL_AudioSpec obtained;
    if (host == NULL || engine == NULL || host->initialized != 1u ||
        engine->config.sample_rate < HYR_AUDIO_MIN_SAMPLE_RATE ||
        engine->config.sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        engine->config.output_channels != 2u || engine->config.max_frames == 0u ||
        engine->config.max_frames > UINT16_MAX) return HYR_SDL_INVALID;
    if (host->audio_initialized == 0u) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return HYR_SDL_UNAVAILABLE;
        host->audio_initialized = 1u;
    }
    if (host->audio_device != 0u) {
        SDL_PauseAudioDevice(host->audio_device, 1);
        SDL_CloseAudioDevice(host->audio_device);
        host->audio_device = 0u;
    }
    SDL_zero(wanted);
    wanted.freq = (int)engine->config.sample_rate;
    wanted.format = AUDIO_F32SYS;
    wanted.channels = (Uint8)engine->config.output_channels;
    wanted.samples = (Uint16)engine->config.max_frames;
    wanted.callback = audio_callback;
    wanted.userdata = engine;
    host->audio_device = SDL_OpenAudioDevice(NULL, 0, &wanted, &obtained, 0);
    if (host->audio_device == 0u) return HYR_SDL_UNAVAILABLE;
    if (obtained.freq != wanted.freq || obtained.format != wanted.format ||
        obtained.channels != wanted.channels || obtained.samples != wanted.samples) {
        SDL_CloseAudioDevice(host->audio_device);
        host->audio_device = 0u;
        return HYR_SDL_FAILURE;
    }
    host->audio_engine = engine;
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
    host->audio_engine = NULL;
    if (host->audio_initialized == 1u) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    if (host->initialized == 1u) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    }
    memset(host, 0, sizeof(*host));
}
