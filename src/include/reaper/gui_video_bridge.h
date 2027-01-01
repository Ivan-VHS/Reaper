#ifndef REAPER_GUI_VIDEO_BRIDGE_H
#define REAPER_GUI_VIDEO_BRIDGE_H

#include "reaper/gui_builder.h"
#include "reaper/video_engine.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RGUI_VIDEO_BRIDGE_ABI_V1 1u

typedef enum {
    RGUI_VIDEO_STATUS_OK = 0,
    RGUI_VIDEO_STATUS_INVALID_ARGUMENT,
    RGUI_VIDEO_STATUS_UNSUPPORTED_ABI,
    RGUI_VIDEO_STATUS_NOT_VIDEO_WIDGET,
    RGUI_VIDEO_STATUS_WIDGET_DISABLED,
    RGUI_VIDEO_STATUS_END_OF_STREAM,
    RGUI_VIDEO_STATUS_VIDEO_FAILURE,
    RGUI_VIDEO_STATUS_PRESENT_FAILURE
} RguiVideoStatus;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    void *context;
    /* Frame storage is borrowed and valid only for this callback. */
    int (*present_frame)(void *context, uint32_t node_id, const RguiRect *rect,
                         const RveFrameV1 *frame);
} RguiVideoPresenterV1;

RguiVideoStatus rgui_video_widget_present(const RguiDocument *document,
                                         uint32_t node_id,
                                         const RguiRect *resolved_rect,
                                         RveSessionV1 *session,
                                         const RguiVideoPresenterV1 *presenter);

#ifdef __cplusplus
}
#endif

#endif
