#ifndef HYR_SDL_H
#define HYR_SDL_H

#include "hyr/hyr.h"
#include "hyr/audio.h"
#include "hyr/hyr_scene.h"
#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_SDL_MAX_CONTROLLERS 4u

typedef struct HyrSdlControllerState {
    uint32_t connected;
    uint32_t buttons;
    int16_t axes[SDL_CONTROLLER_AXIS_MAX];
} HyrSdlControllerState;

typedef struct HyrSdlInputState {
    uint8_t keys[SDL_NUM_SCANCODES];
    uint32_t mouse_buttons;
    int32_t mouse_x;
    int32_t mouse_y;
    int32_t wheel_x;
    int32_t wheel_y;
    uint32_t quit_requested;
    HyrSdlControllerState controllers[HYR_SDL_MAX_CONTROLLERS];
} HyrSdlInputState;

typedef struct HyrSdlTextureCacheEntry {
    SDL_Texture *texture;
    uint32_t generation;
    uint64_t content_hash;
} HyrSdlTextureCacheEntry;

typedef struct HyrSdlHost {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_AudioDeviceID audio_device;
    HyrAudioEngine *audio_engine;
    SDL_GameController *controllers[HYR_SDL_MAX_CONTROLLERS];
    SDL_JoystickID controller_ids[HYR_SDL_MAX_CONTROLLERS];
    HyrSdlTextureCacheEntry textures[HYR_MAX_TEXTURES];
    HyrSdlInputState input;
    uint8_t previous_keys[SDL_NUM_SCANCODES];
    uint32_t previous_mouse_buttons;
    char renderer_name[64];
    uint32_t initialized;
    uint32_t audio_initialized;
} HyrSdlHost;

typedef enum HyrSdlStatus {
    HYR_SDL_OK = 0,
    HYR_SDL_INVALID,
    HYR_SDL_UNAVAILABLE,
    HYR_SDL_NOT_ACCELERATED,
    HYR_SDL_FAILURE
} HyrSdlStatus;

/* Requires an accelerated SDL renderer. It deliberately fails instead of
 * silently presenting the GPU path as active while using software fallback. */
HyrSdlStatus hyr_sdl_host_open(
    HyrSdlHost *host,
    const char *title,
    int width,
    int height,
    uint32_t window_flags);
HyrSdlStatus hyr_sdl_host_poll(HyrSdlHost *host, HyrSdlInputState *out_state);
HyrSdlStatus hyr_sdl_host_present(
    HyrSdlHost *host,
    const HyrWorld *world,
    HyrCamera camera,
    uint32_t clear_argb);
HyrSdlStatus hyr_sdl_audio_start(HyrSdlHost *host, HyrAudioEngine *engine);
/* Exclude callback execution during engine teardown or borrowed-buffer replacement. */
void hyr_sdl_audio_lock(HyrSdlHost *host);
void hyr_sdl_audio_unlock(HyrSdlHost *host);
/* Interactive viewport: click selects the topmost sprite, arrows/controller
 * translate it, Ctrl+Z/Y undo/redo. snap_step_q16==0 uses a quarter-unit movement step. */
HyrSdlStatus hyr_sdl_scene_editor_update(
    HyrSdlHost *host,
    HyrSceneEditor *editor,
    HyrCamera camera,
    int32_t snap_step_q16);
HyrSdlStatus hyr_sdl_scene_editor_present(
    HyrSdlHost *host,
    HyrSceneEditor *editor,
    HyrCamera camera,
    uint32_t clear_argb);
void hyr_sdl_host_close(HyrSdlHost *host);

#ifdef __cplusplus
}
#endif
#endif
