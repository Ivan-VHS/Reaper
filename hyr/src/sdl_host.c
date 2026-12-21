#include "hyr/hyr_sdl.h"

#include <stdio.h>
#include <string.h>

#define F_TRANSFORM UINT32_C(1)
#define F_SPRITE UINT32_C(8)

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

    if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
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
    uint32_t order[HYR_MAX_ENTITIES];
    uint32_t count = 0u;
    uint32_t index;
    if (host == NULL || world == NULL || host->initialized != 1u ||
        camera.zoom <= 0 || camera.zoom > 16 * HYR_Q16_ONE) return HYR_SDL_INVALID;

    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        if (entity->active == 1u &&
            (entity->flags & (F_TRANSFORM | F_SPRITE)) == (F_TRANSFORM | F_SPRITE)) {
            const HyrSprite *sprite = &entity->sprite;
            if (entity->transform.sx < 0 || entity->transform.sy < 0 ||
                entity->transform.sx > INT32_C(64) * HYR_Q16_ONE ||
                entity->transform.sy > INT32_C(64) * HYR_Q16_ONE ||
                sprite->width <= 0 || sprite->height <= 0 ||
                sprite->width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
                sprite->height > (int32_t)HYR_MAX_TEXTURE_DIMENSION) return HYR_SDL_INVALID;
            if (sprite->texture_generation != 0u) {
                const HyrTextureSlot *slot;
                if (sprite->texture_index >= HYR_MAX_TEXTURES) return HYR_SDL_INVALID;
                slot = &world->textures[sprite->texture_index];
                if (slot->active != 1u || slot->generation != sprite->texture_generation ||
                    sprite->source_width == 0u || sprite->source_height == 0u ||
                    sprite->source_x > slot->width || sprite->source_y > slot->height ||
                    sprite->source_width > slot->width - sprite->source_x ||
                    sprite->source_height > slot->height - sprite->source_y) return HYR_SDL_INVALID;
            }
        }
    }
    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        HyrSdlStatus status = ensure_texture(host, &world->textures[index], index);
        if (status != HYR_SDL_OK) return status;
    }
    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        if (entity->active == 1u &&
            (entity->flags & (F_TRANSFORM | F_SPRITE)) == (F_TRANSFORM | F_SPRITE)) {
            uint32_t at = count;
            while (at > 0u &&
                   world->entities[order[at - 1u]].sprite.layer > entity->sprite.layer) {
                order[at] = order[at - 1u];
                --at;
            }
            order[at] = index;
            ++count;
        }
    }

    (void)SDL_SetRenderDrawColor(host->renderer,
        (Uint8)((clear_argb >> 16) & 255u),
        (Uint8)((clear_argb >> 8) & 255u),
        (Uint8)(clear_argb & 255u),
        (Uint8)(clear_argb >> 24));
    if (SDL_RenderClear(host->renderer) != 0) return sdl_failure();

    for (index = 0u; index < count; ++index) {
        const HyrEntity *entity = &world->entities[order[index]];
        const HyrSprite *sprite = &entity->sprite;
        int64_t zoom = camera.zoom;
        int64_t draw_width = (int64_t)sprite->width * zoom / HYR_Q16_ONE;
        int64_t draw_height = (int64_t)sprite->height * zoom / HYR_Q16_ONE;
        int64_t draw_x;
        int64_t draw_y;
        SDL_Rect destination;

        draw_width = draw_width *
            (entity->transform.sx > 0 ? entity->transform.sx : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        draw_height = draw_height *
            (entity->transform.sy > 0 ? entity->transform.sy : HYR_Q16_ONE) /
            HYR_Q16_ONE;
        draw_x = ((int64_t)entity->transform.x - camera.x) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - draw_width / 2;
        draw_y = ((int64_t)entity->transform.y - camera.y) * zoom /
            ((int64_t)HYR_Q16_ONE * HYR_Q16_ONE) - draw_height / 2;
        if (draw_width <= 0 || draw_height <= 0 ||
            draw_width > 32768 || draw_height > 32768 ||
            draw_x < INT32_MIN || draw_x > INT32_MAX ||
            draw_y < INT32_MIN || draw_y > INT32_MAX) continue;
        destination.x = (int)draw_x;
        destination.y = (int)draw_y;
        destination.w = (int)draw_width;
        destination.h = (int)draw_height;

        if (sprite->texture_generation != 0u) {
            SDL_Rect source;
            SDL_Texture *texture;
            const HyrTextureSlot *slot;
            if (sprite->texture_index >= HYR_MAX_TEXTURES) return HYR_SDL_INVALID;
            slot = &world->textures[sprite->texture_index];
            if (slot->active != 1u ||
                slot->generation != sprite->texture_generation ||
                sprite->source_width == 0u || sprite->source_height == 0u ||
                sprite->source_x > slot->width || sprite->source_y > slot->height ||
                sprite->source_width > slot->width - sprite->source_x ||
                sprite->source_height > slot->height - sprite->source_y) return HYR_SDL_INVALID;
            texture = host->textures[sprite->texture_index].texture;
            source.x = (int)sprite->source_x;
            source.y = (int)sprite->source_y;
            source.w = (int)sprite->source_width;
            source.h = (int)sprite->source_height;
            (void)SDL_SetTextureColorMod(texture,
                (Uint8)((sprite->color >> 16) & 255u),
                (Uint8)((sprite->color >> 8) & 255u),
                (Uint8)(sprite->color & 255u));
            (void)SDL_SetTextureAlphaMod(texture, (Uint8)(sprite->color >> 24));
            if (SDL_RenderCopy(host->renderer, texture, &source, &destination) != 0) {
                return sdl_failure();
            }
        } else {
            (void)SDL_SetRenderDrawColor(host->renderer,
                (Uint8)((sprite->color >> 16) & 255u),
                (Uint8)((sprite->color >> 8) & 255u),
                (Uint8)(sprite->color & 255u),
                (Uint8)(sprite->color >> 24));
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
    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        if (host->textures[index].texture != NULL) {
            SDL_DestroyTexture(host->textures[index].texture);
        }
    }
    if (host->renderer != NULL) SDL_DestroyRenderer(host->renderer);
    if (host->window != NULL) SDL_DestroyWindow(host->window);
    if (host->audio_initialized == 1u) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    if (host->initialized == 1u) SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
    memset(host, 0, sizeof(*host));
}
