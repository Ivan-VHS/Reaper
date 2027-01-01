#ifndef REAPER_GUI_BUILDER_NATIVE_H
#define REAPER_GUI_BUILDER_NATIVE_H

#include "reaper/gui_builder.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RGUI_NATIVE_HOST_ABI_V1 1u
#define RGUI_NATIVE_EVENT_TEXT_CAPACITY 256u
#define RGUI_NATIVE_KNOWN_CAPABILITIES RGUI_CAP_DISPLAY

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t canvas;
    uint32_t surface;
    uint32_t text;
    uint32_t muted;
    uint32_t accent;
    uint32_t border;
    uint32_t button_text;
} RguiNativeThemeV1;

typedef enum {
    RGUI_NATIVE_STATUS_OK = 0,
    RGUI_NATIVE_STATUS_INVALID_ARGUMENT,
    RGUI_NATIVE_STATUS_UNSUPPORTED_ABI,
    RGUI_NATIVE_STATUS_ACCESS_DENIED,
    RGUI_NATIVE_STATUS_HOST_FAILURE,
    RGUI_NATIVE_STATUS_NO_EVENT,
    RGUI_NATIVE_STATUS_INVALID_EVENT,
    RGUI_NATIVE_STATUS_ACTION_DENIED
} RguiNativeStatus;

typedef enum {
    RGUI_NATIVE_EVENT_NONE = 0,
    RGUI_NATIVE_EVENT_ACTIVATE = 1,
    RGUI_NATIVE_EVENT_CLOSE = 2,
    RGUI_NATIVE_EVENT_RESIZE = 3,
    RGUI_NATIVE_EVENT_KEY = 4
} RguiNativeEventKind;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t kind;
    uint32_t target_id;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    char text[RGUI_NATIVE_EVENT_TEXT_CAPACITY];
} RguiNativeEvent;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t node_id;
    RguiComponentKind component;
    uint32_t flags;
    RguiRect frame;
    const char *caption;
    const char *action_name;
    const char *action_message;
} RguiNativeDrawCommand;

/*
 * Host callbacks are supplied by a trusted desktop provider. The ABI contains
 * no native window pointers in request payloads and cannot mint capabilities.
 * A host must independently enforce process identity and object ownership.
 */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t granted_capabilities;
    void *context;
    int (*create_surface)(void *context, const char *title, double width,
                          double height, void **surface);
    void (*destroy_surface)(void *context, void *surface);
    int (*begin_frame)(void *context, void *surface,
                       const RguiNativeThemeV1 *theme);
    int (*draw_component)(void *context, void *surface,
                          const RguiNativeDrawCommand *command,
                          const RguiNativeThemeV1 *theme);
    int (*present)(void *context, void *surface);
    /* poll_event: 1 = event, 0 = no event, negative = provider failure. */
    int (*poll_event)(void *context, void *surface, RguiNativeEvent *event);
    int (*dispatch_action)(void *context, void *surface, uint32_t node_id,
                           const char *action_name, const char *message);
} RguiNativeHostV1;

RguiNativeStatus rgui_native_host_validate(const RguiNativeHostV1 *host);
RguiNativeStatus rgui_native_theme_validate(const RguiNativeThemeV1 *theme);
RguiNativeStatus rgui_native_open_surface(const RguiNativeHostV1 *host,
                                          const char *title,
                                          const RguiDocument *document,
                                          void **surface);
void rgui_native_close_surface(const RguiNativeHostV1 *host, void *surface);
RguiNativeStatus rgui_native_render_document(const RguiNativeHostV1 *host,
                                             void *surface,
                                             const RguiDocument *document,
                                             const RguiNativeThemeV1 *theme);
RguiNativeStatus rgui_native_pump_event(const RguiNativeHostV1 *host,
                                        void *surface,
                                        const RguiDocument *document,
                                        RguiNativeEvent *event);
const char *rgui_native_status_name(RguiNativeStatus status);

#ifdef __cplusplus
}
#endif

#endif
