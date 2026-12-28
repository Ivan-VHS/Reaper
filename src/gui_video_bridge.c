#include "reaper/gui_video_bridge.h"

#include <string.h>

RguiVideoStatus rgui_video_widget_present(const RguiDocument *document,
                                          uint32_t node_id,
                                          const RguiRect *resolved_rect,
                                          RveSessionV1 *session,
                                          const RguiVideoPresenterV1 *presenter) {
    const RguiNode *node = NULL;
    RveFrameV1 frame;
    RveStatus status;
    size_t index;
    if (document == NULL || resolved_rect == NULL || session == NULL || presenter == NULL ||
        node_id == 0u || resolved_rect->width <= 0.0 || resolved_rect->height <= 0.0) {
        return RGUI_VIDEO_STATUS_INVALID_ARGUMENT;
    }
    if (presenter->struct_size != (uint32_t)sizeof(*presenter) ||
        presenter->abi_version != RGUI_VIDEO_BRIDGE_ABI_V1 ||
        presenter->reserved != 0u) return RGUI_VIDEO_STATUS_UNSUPPORTED_ABI;
    if (presenter->present_frame == NULL) return RGUI_VIDEO_STATUS_INVALID_ARGUMENT;
    if (rgui_document_validate(document) != RGUI_STATUS_OK) {
        return RGUI_VIDEO_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == node_id) {
            node = &document->nodes[index];
            break;
        }
    }
    if (node == NULL || node->kind != RGUI_COMPONENT_VIDEO_PLAYER) {
        return RGUI_VIDEO_STATUS_NOT_VIDEO_WIDGET;
    }
    if ((node->flags & RGUI_NODE_VISIBLE) == 0u ||
        (node->flags & RGUI_NODE_ENABLED) == 0u) {
        return RGUI_VIDEO_STATUS_WIDGET_DISABLED;
    }
    status = rve_session_next_frame(session, &frame);
    if (status == RVE_STATUS_END_OF_STREAM) return RGUI_VIDEO_STATUS_END_OF_STREAM;
    if (status != RVE_STATUS_OK) return RGUI_VIDEO_STATUS_VIDEO_FAILURE;
    if (presenter->present_frame(presenter->context, node_id, resolved_rect, &frame) != 0) {
        return RGUI_VIDEO_STATUS_PRESENT_FAILURE;
    }
    return RGUI_VIDEO_STATUS_OK;
}
