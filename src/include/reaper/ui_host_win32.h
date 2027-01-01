#ifndef REAPER_UI_HOST_WIN32_H
#define REAPER_UI_HOST_WIN32_H

#include "reaper/ui_extent.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ReaperUiWin32Host ReaperUiWin32Host;

typedef enum {
    REAPER_UI_WIN32_OK = 0,
    REAPER_UI_WIN32_INVALID_ARGUMENT,
    REAPER_UI_WIN32_SYSTEM_ERROR,
    REAPER_UI_WIN32_CAPACITY_EXCEEDED
} ReaperUiWin32Result;

typedef struct {
    void (*resized)(void *context, uint32_t width, uint32_t height);
    void (*exposed)(void *context, const ReaperUiRect *region);
    void (*pointer)(void *context, uint32_t event_kind, double x, double y,
                    uint32_t button, uint32_t modifiers);
    void (*key)(void *context, uint32_t virtual_key_or_utf16, uint32_t modifiers);
    void (*closed)(void *context);
} ReaperUiWin32Callbacks;

/* Native Win32 HWND, message pump and partial BitBlt-style presentation. */
ReaperUiWin32Result reaper_ui_win32_host_create(const char *title, uint32_t width,
                                                 uint32_t height,
                                                 const ReaperUiWin32Callbacks *callbacks,
                                                 void *context, ReaperUiWin32Host **out_host);
void reaper_ui_win32_host_destroy(ReaperUiWin32Host *host);
ReaperUiWin32Result reaper_ui_win32_host_pump(ReaperUiWin32Host *host,
                                               size_t maximum_messages,
                                               size_t *out_processed);
ReaperUiWin32Result reaper_ui_win32_host_invalidate(ReaperUiWin32Host *host,
                                                     const ReaperUiRect *physical_region);
ReaperUiWin32Result reaper_ui_win32_host_present_rgba8(ReaperUiWin32Host *host,
                                                        const uint8_t *pixels,
                                                        uint32_t width, uint32_t height,
                                                        size_t stride,
                                                        const ReaperUiRect *dirty_regions,
                                                        size_t dirty_count);
uintptr_t reaper_ui_win32_host_native_window(const ReaperUiWin32Host *host);
const char *reaper_ui_win32_result_name(ReaperUiWin32Result result);

#ifdef __cplusplus
}
#endif
#endif
