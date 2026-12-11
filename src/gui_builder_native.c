#include "reaper/gui_builder_native.h"

#include <string.h>

static int valid_color(uint32_t color) {
    return (color & 0xFF000000u) == 0u;
}

static size_t find_node_index(const RguiDocument *document, uint32_t id) {
    size_t index;
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == id) return index;
    }
    return RGUI_MAX_NODES;
}

static RguiNativeStatus resolve_document_frames(
    const RguiDocument *document,
    RguiRect frames[RGUI_MAX_NODES]
) {
    unsigned char resolved[RGUI_MAX_NODES] = {0};
    size_t root_index = find_node_index(document, document->root_id);
    size_t pass;
    size_t index;
    if (root_index == RGUI_MAX_NODES) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    frames[root_index] = (RguiRect){0.0, 0.0, document->viewport_width, document->viewport_height};
    resolved[root_index] = 1u;
    for (pass = 0u; pass < document->node_count; ++pass) {
        int progress = 0;
        for (index = 0u; index < document->node_count; ++index) {
            const RguiNode *parent = &document->nodes[index];
            const RguiComponentDescriptor *descriptor;
            RguiLayoutItem children[RGUI_MAX_NODES];
            size_t child_count = 0u;
            size_t child_index;
            if (resolved[index] == 0u) continue;
            descriptor = rgui_component_find(parent->kind);
            if (descriptor == NULL) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
            if ((descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) continue;
            if (rgui_layout_children(document, parent->id, &frames[index],
                                     children, RGUI_MAX_NODES, &child_count) != RGUI_STATUS_OK) {
                return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
            }
            for (child_index = 0u; child_index < child_count; ++child_index) {
                size_t node_index = find_node_index(document, children[child_index].id);
                if (node_index == RGUI_MAX_NODES) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
                if (resolved[node_index] == 0u) {
                    frames[node_index] = children[child_index].frame;
                    resolved[node_index] = 1u;
                    progress = 1;
                }
            }
        }
        if (!progress) break;
    }
    for (index = 0u; index < document->node_count; ++index) {
        if (resolved[index] == 0u) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    return RGUI_NATIVE_STATUS_OK;
}

RguiNativeStatus rgui_native_theme_validate(const RguiNativeThemeV1 *theme) {
    if (theme == NULL) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    if (theme->struct_size != (uint32_t)sizeof(*theme) ||
        theme->abi_version != RGUI_NATIVE_HOST_ABI_V1 || theme->reserved != 0u) {
        return RGUI_NATIVE_STATUS_UNSUPPORTED_ABI;
    }
    if (!valid_color(theme->canvas) || !valid_color(theme->surface) ||
        !valid_color(theme->text) || !valid_color(theme->muted) ||
        !valid_color(theme->accent) || !valid_color(theme->border) ||
        !valid_color(theme->button_text)) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    return RGUI_NATIVE_STATUS_OK;
}

RguiNativeStatus rgui_native_host_validate(const RguiNativeHostV1 *host) {
    if (host == NULL) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    if (host->struct_size != (uint32_t)sizeof(*host) ||
        host->abi_version != RGUI_NATIVE_HOST_ABI_V1 || host->reserved != 0u) {
        return RGUI_NATIVE_STATUS_UNSUPPORTED_ABI;
    }
    if ((host->granted_capabilities & ~RGUI_NATIVE_KNOWN_CAPABILITIES) != 0u ||
        host->create_surface == NULL || host->destroy_surface == NULL ||
        host->begin_frame == NULL || host->draw_component == NULL ||
        host->present == NULL) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    if ((host->poll_event == NULL) != (host->dispatch_action == NULL)) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    if ((host->granted_capabilities & RGUI_CAP_DISPLAY) == 0u) {
        return RGUI_NATIVE_STATUS_ACCESS_DENIED;
    }
    return RGUI_NATIVE_STATUS_OK;
}

RguiNativeStatus rgui_native_open_surface(const RguiNativeHostV1 *host,
                                          const char *title,
                                          const RguiDocument *document,
                                          void **surface) {
    RguiNativeStatus status;
    if (title == NULL || document == NULL || surface == NULL) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    *surface = NULL;
    status = rgui_native_host_validate(host);
    if (status != RGUI_NATIVE_STATUS_OK) return status;
    if (rgui_document_validate(document) != RGUI_STATUS_OK) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    if (host->create_surface(host->context, title, document->viewport_width,
                             document->viewport_height, surface) != 0 ||
        *surface == NULL) {
        *surface = NULL;
        return RGUI_NATIVE_STATUS_HOST_FAILURE;
    }
    return RGUI_NATIVE_STATUS_OK;
}

void rgui_native_close_surface(const RguiNativeHostV1 *host, void *surface) {
    /* Teardown must remain possible after a runtime capability has been revoked. */
    if (host == NULL || surface == NULL || host->destroy_surface == NULL) return;
    if (host->struct_size != (uint32_t)sizeof(*host) ||
        host->abi_version != RGUI_NATIVE_HOST_ABI_V1) return;
    host->destroy_surface(host->context, surface);
}

RguiNativeStatus rgui_native_render_document(const RguiNativeHostV1 *host,
                                             void *surface,
                                             const RguiDocument *document,
                                             const RguiNativeThemeV1 *theme) {
    RguiNativeStatus status;
    RguiRect frames[RGUI_MAX_NODES];
    size_t index;
    if (surface == NULL || document == NULL) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    status = rgui_native_host_validate(host);
    if (status != RGUI_NATIVE_STATUS_OK) return status;
    status = rgui_native_theme_validate(theme);
    if (status != RGUI_NATIVE_STATUS_OK) return status;
    if (rgui_document_validate(document) != RGUI_STATUS_OK) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    status = resolve_document_frames(document, frames);
    if (status != RGUI_NATIVE_STATUS_OK) return status;
    if (host->begin_frame(host->context, surface, theme) != 0) {
        return RGUI_NATIVE_STATUS_HOST_FAILURE;
    }
    for (index = 0u; index < document->node_count; ++index) {
        const RguiNode *node = &document->nodes[index];
        const RguiComponentDescriptor *descriptor = rgui_component_find(node->kind);
        RguiNativeDrawCommand command;
        if ((node->flags & RGUI_NODE_VISIBLE) == 0u) continue;
        if (descriptor == NULL) return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
        memset(&command, 0, sizeof(command));
        command.struct_size = (uint32_t)sizeof(command);
        command.abi_version = RGUI_NATIVE_HOST_ABI_V1;
        command.node_id = node->id;
        command.component = node->kind;
        command.flags = node->flags;
        command.frame = frames[index];
        command.caption = node->text[0] != '\0' ? node->text : descriptor->name;
        command.action_name = node->on_click;
        command.action_message = node->event_message;
        if (host->draw_component(host->context, surface, &command, theme) != 0) {
            return RGUI_NATIVE_STATUS_HOST_FAILURE;
        }
    }
    if (host->present(host->context, surface) != 0) {
        return RGUI_NATIVE_STATUS_HOST_FAILURE;
    }
    return RGUI_NATIVE_STATUS_OK;
}

RguiNativeStatus rgui_native_pump_event(const RguiNativeHostV1 *host,
                                        void *surface,
                                        const RguiDocument *document,
                                        RguiNativeEvent *event) {
    RguiNativeStatus status;
    const RguiNode *target = NULL;
    size_t index;
    int result;
    if (surface == NULL || document == NULL || event == NULL) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    status = rgui_native_host_validate(host);
    if (status != RGUI_NATIVE_STATUS_OK) return status;
    if (host->poll_event == NULL || host->dispatch_action == NULL) {
        return RGUI_NATIVE_STATUS_UNSUPPORTED_ABI;
    }
    if (rgui_document_validate(document) != RGUI_STATUS_OK) {
        return RGUI_NATIVE_STATUS_INVALID_ARGUMENT;
    }
    memset(event, 0, sizeof(*event));
    event->struct_size = (uint32_t)sizeof(*event);
    event->abi_version = RGUI_NATIVE_HOST_ABI_V1;
    result = host->poll_event(host->context, surface, event);
    if (result == 0) return RGUI_NATIVE_STATUS_NO_EVENT;
    if (result < 0) return RGUI_NATIVE_STATUS_HOST_FAILURE;
    if (event->struct_size != (uint32_t)sizeof(*event) ||
        event->abi_version != RGUI_NATIVE_HOST_ABI_V1 ||
        event->kind != RGUI_NATIVE_EVENT_ACTIVATE ||
        memchr(event->text, '\0', sizeof(event->text)) == NULL) {
        return RGUI_NATIVE_STATUS_INVALID_EVENT;
    }
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == event->target_id) {
            target = &document->nodes[index];
            break;
        }
    }
    if (target == NULL || (target->flags & (RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED)) !=
                          (RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED)) {
        return RGUI_NATIVE_STATUS_INVALID_EVENT;
    }
    {
        const RguiComponentDescriptor *descriptor = rgui_component_find(target->kind);
        if (descriptor == NULL ||
            (descriptor->flags & RGUI_COMPONENT_INTERACTIVE) == 0u ||
            target->on_click[0] == '\0') {
            return RGUI_NATIVE_STATUS_ACTION_DENIED;
        }
    }
    if (host->dispatch_action(host->context, surface, target->id,
                              target->on_click, target->event_message) != 0) {
        return RGUI_NATIVE_STATUS_HOST_FAILURE;
    }
    return RGUI_NATIVE_STATUS_OK;
}

const char *rgui_native_status_name(RguiNativeStatus status) {
    switch (status) {
        case RGUI_NATIVE_STATUS_OK: return "ok";
        case RGUI_NATIVE_STATUS_INVALID_ARGUMENT: return "invalid-argument";
        case RGUI_NATIVE_STATUS_UNSUPPORTED_ABI: return "unsupported-abi";
        case RGUI_NATIVE_STATUS_ACCESS_DENIED: return "access-denied";
        case RGUI_NATIVE_STATUS_HOST_FAILURE: return "host-failure";
        case RGUI_NATIVE_STATUS_NO_EVENT: return "no-event";
        case RGUI_NATIVE_STATUS_INVALID_EVENT: return "invalid-event";
        case RGUI_NATIVE_STATUS_ACTION_DENIED: return "action-denied";
    }
    return "unknown-status";
}
