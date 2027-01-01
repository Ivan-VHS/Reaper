#ifndef REAPER_GUI_BUILDER_WIN32_H
#define REAPER_GUI_BUILDER_WIN32_H

#include "reaper/gui_builder_native.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*RguiWin32ActionCallback)(void *context, uint32_t node_id,
                                       const char *action_name, const char *message);

typedef struct {
    uint32_t struct_size;
    const char *title;
    RguiNativeThemeV1 theme;
    uint32_t resizable;
    RguiWin32ActionCallback on_action;
    void *context;
} RguiWin32Options;

/* Runs a real Win32/GDI message loop. This symbol is built on Windows only. */
int rgui_win32_run(const RguiDocument *document, const RguiWin32Options *options);

#ifdef __cplusplus
}
#endif

#endif
