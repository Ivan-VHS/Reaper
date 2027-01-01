#ifndef REAPER_UI_HOST_X11_H
#define REAPER_UI_HOST_X11_H

#include "reaper/ui_extent.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ReaperUiX11Host ReaperUiX11Host;

typedef enum {
    REAPER_UI_X11_OK = 0,
    REAPER_UI_X11_INVALID_ARGUMENT,
    REAPER_UI_X11_NO_DISPLAY,
    REAPER_UI_X11_SYSTEM_ERROR,
    REAPER_UI_X11_CAPACITY_EXCEEDED
} ReaperUiX11Result;

typedef enum {
    REAPER_UI_X11_POINTER_MOVE = 0,
    REAPER_UI_X11_POINTER_DOWN,
    REAPER_UI_X11_POINTER_UP
} ReaperUiX11PointerKind;

typedef struct {
    void (*resized)(void *context, uint32_t width, uint32_t height);
    void (*exposed)(void *context, const ReaperUiRect *region);
    void (*pointer)(void *context, ReaperUiX11PointerKind kind,
                    double x, double y, uint32_t button, uint32_t modifiers);
    void (*key)(void *context, uint64_t key_symbol, const char *utf8,
                size_t utf8_bytes, uint32_t modifiers);
    void (*closed)(void *context);
} ReaperUiX11Callbacks;

/* Native X11 window and event loop. The calling thread owns all host operations. */
ReaperUiX11Result reaper_ui_x11_host_create(const char *display_name, const char *title,
                                            uint32_t width, uint32_t height,
                                            const ReaperUiX11Callbacks *callbacks,
                                            void *context, ReaperUiX11Host **out_host);
void reaper_ui_x11_host_destroy(ReaperUiX11Host *host);
ReaperUiX11Result reaper_ui_x11_host_pump(ReaperUiX11Host *host, size_t maximum_events,
                                           size_t *out_processed);
ReaperUiX11Result reaper_ui_x11_host_invalidate(ReaperUiX11Host *host,
                                                 const ReaperUiRect *physical_region);
/* Upload a physical-pixel RGBA8 frame and present only supplied dirty rectangles.
 * dirty_count==0 requests a full-frame upload. */
ReaperUiX11Result reaper_ui_x11_host_present_rgba8(ReaperUiX11Host *host,
                                                    const uint8_t *pixels,
                                                    uint32_t width, uint32_t height,
                                                    size_t stride,
                                                    const ReaperUiRect *dirty_regions,
                                                    size_t dirty_count);
uint64_t reaper_ui_x11_host_window_id(const ReaperUiX11Host *host);
const char *reaper_ui_x11_result_name(ReaperUiX11Result result);

#ifdef __cplusplus
}
#endif
#endif
