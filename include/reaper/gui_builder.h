#ifndef REAPER_GUI_BUILDER_H
#define REAPER_GUI_BUILDER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RGUI_MAX_NODES 128u
#define RGUI_GEOMETRY_MAX 1000000.0
#define RGUI_MAX_GAP 256.0
#define RGUI_NODE_TEXT_CAPACITY 128u
#define RGUI_NODE_ACTION_CAPACITY 64u
#define RGUI_NODE_MESSAGE_CAPACITY 513u

typedef enum {
    RGUI_CATEGORY_CORE = 0,
    RGUI_CATEGORY_LAYOUT,
    RGUI_CATEGORY_NAVIGATION,
    RGUI_CATEGORY_DESKTOP,
    RGUI_CATEGORY_FILES,
    RGUI_CATEGORY_SETTINGS,
    RGUI_CATEGORY_MONITORING,
    RGUI_CATEGORY_HARDWARE,
    RGUI_CATEGORY_SECURITY,
    RGUI_CATEGORY_NETWORK,
    RGUI_CATEGORY_STORAGE,
    RGUI_CATEGORY_DEVELOPER,
    RGUI_CATEGORY_ACCESSIBILITY,
    RGUI_CATEGORY_MEDIA,
    RGUI_CATEGORY_PRODUCTIVITY,
    RGUI_CATEGORY_COUNT
} RguiComponentCategory;

typedef enum {
    RGUI_COMPONENT_BUTTON = 1,
    RGUI_COMPONENT_ICON_BUTTON,
    RGUI_COMPONENT_TOGGLE_BUTTON,
    RGUI_COMPONENT_LABEL,
    RGUI_COMPONENT_RICH_TEXT,
    RGUI_COMPONENT_TEXT_FIELD,
    RGUI_COMPONENT_PASSWORD_FIELD,
    RGUI_COMPONENT_NUMBER_FIELD,
    RGUI_COMPONENT_SEARCH_FIELD,
    RGUI_COMPONENT_CHECKBOX,
    RGUI_COMPONENT_RADIO_BUTTON,
    RGUI_COMPONENT_SWITCH,
    RGUI_COMPONENT_COMBO_BOX,
    RGUI_COMPONENT_SLIDER,
    RGUI_COMPONENT_RANGE_SLIDER,
    RGUI_COMPONENT_PROGRESS_BAR,
    RGUI_COMPONENT_PROGRESS_RING,
    RGUI_COMPONENT_SPINNER,
    RGUI_COMPONENT_CALENDAR,
    RGUI_COMPONENT_TIME_PICKER,
    RGUI_COMPONENT_COLOR_PICKER,

    RGUI_COMPONENT_PANEL,
    RGUI_COMPONENT_CARD,
    RGUI_COMPONENT_GROUP_BOX,
    RGUI_COMPONENT_STACK,
    RGUI_COMPONENT_SPLIT_VIEW,
    RGUI_COMPONENT_SCROLL_VIEW,
    RGUI_COMPONENT_TABS,
    RGUI_COMPONENT_BREADCRUMBS,
    RGUI_COMPONENT_PAGINATION,
    RGUI_COMPONENT_NAVIGATION_RAIL,
    RGUI_COMPONENT_LIST_VIEW,
    RGUI_COMPONENT_TREE_VIEW,
    RGUI_COMPONENT_TABLE_VIEW,
    RGUI_COMPONENT_GRID_VIEW,
    RGUI_COMPONENT_COMMAND_BAR,
    RGUI_COMPONENT_TOOLBAR,
    RGUI_COMPONENT_MENU,
    RGUI_COMPONENT_CONTEXT_MENU,
    RGUI_COMPONENT_DIALOG,
    RGUI_COMPONENT_MODAL_DIALOG,

    RGUI_COMPONENT_DESKTOP,
    RGUI_COMPONENT_APPLICATION_WINDOW,
    RGUI_COMPONENT_DESKTOP_SHELL,
    RGUI_COMPONENT_TASKBAR,
    RGUI_COMPONENT_DOCK,
    RGUI_COMPONENT_START_MENU,
    RGUI_COMPONENT_APP_LAUNCHER,
    RGUI_COMPONENT_SYSTEM_TRAY,
    RGUI_COMPONENT_NOTIFICATION_CENTER,
    RGUI_COMPONENT_QUICK_SETTINGS,
    RGUI_COMPONENT_WIDGET_PANEL,
    RGUI_COMPONENT_LOCK_SCREEN,
    RGUI_COMPONENT_LOGIN_SCREEN,
    RGUI_COMPONENT_WINDOW_SWITCHER,
    RGUI_COMPONENT_VIRTUAL_DESKTOP,
    RGUI_COMPONENT_SNAP_LAYOUT,
    RGUI_COMPONENT_STATUS_BAR,
    RGUI_COMPONENT_WINDOW_TITLEBAR,
    RGUI_COMPONENT_CONTROL_PANEL,

    RGUI_COMPONENT_FILE_BROWSER,
    RGUI_COMPONENT_DIRECTORY_TREE,
    RGUI_COMPONENT_FILE_GRID,
    RGUI_COMPONENT_FILE_TABLE,
    RGUI_COMPONENT_FILE_PREVIEW,
    RGUI_COMPONENT_FILE_PROPERTIES,
    RGUI_COMPONENT_FILE_SEARCH,
    RGUI_COMPONENT_FILE_FILTER,
    RGUI_COMPONENT_FILE_TRANSFER_QUEUE,
    RGUI_COMPONENT_ARCHIVE_MANAGER,
    RGUI_COMPONENT_STORAGE_USAGE,

    RGUI_COMPONENT_SETTINGS_PAGE,
    RGUI_COMPONENT_SETTINGS_GROUP,
    RGUI_COMPONENT_SETTINGS_ROW,
    RGUI_COMPONENT_SETTINGS_CARD,
    RGUI_COMPONENT_SETTINGS_SEARCH,
    RGUI_COMPONENT_SETTINGS_ACTION,
    RGUI_COMPONENT_THEME_PICKER,
    RGUI_COMPONENT_ACCESSIBILITY_PANEL,

    RGUI_COMPONENT_PROCESS_TABLE,
    RGUI_COMPONENT_PROCESS_TREE,
    RGUI_COMPONENT_RESOURCE_CHART,
    RGUI_COMPONENT_EVENT_LOG,
    RGUI_COMPONENT_SERVICE_LIST,
    RGUI_COMPONENT_PERFORMANCE_DASHBOARD,

    RGUI_COMPONENT_HARDWARE_TREE,
    RGUI_COMPONENT_SENSOR_DASHBOARD,
    RGUI_COMPONENT_GPU_INFORMATION,
    RGUI_COMPONENT_BATTERY_MONITOR,
    RGUI_COMPONENT_DRIVER_PROPERTIES,

    RGUI_COMPONENT_FIREWALL_RULES,
    RGUI_COMPONENT_PERMISSION_MATRIX,
    RGUI_COMPONENT_CERTIFICATE_VIEWER,
    RGUI_COMPONENT_SECURITY_DASHBOARD,

    RGUI_COMPONENT_NETWORK_INTERFACE_LIST,
    RGUI_COMPONENT_WIFI_NETWORK_LIST,
    RGUI_COMPONENT_IP_CONFIGURATION,
    RGUI_COMPONENT_ROUTING_TABLE,
    RGUI_COMPONENT_VPN_CONNECTION_LIST,
    RGUI_COMPONENT_PORT_MONITOR,

    RGUI_COMPONENT_DISK_LIST,
    RGUI_COMPONENT_PARTITION_TABLE,
    RGUI_COMPONENT_BACKUP_BROWSER,
    RGUI_COMPONENT_SNAPSHOT_BROWSER,

    RGUI_COMPONENT_TERMINAL_VIEW,
    RGUI_COMPONENT_TERMINAL_TABS,
    RGUI_COMPONENT_CODE_EDITOR,
    RGUI_COMPONENT_DIAGNOSTIC_LIST,

    RGUI_COMPONENT_SCREEN_READER_SETTINGS,
    RGUI_COMPONENT_MAGNIFIER_SETTINGS,
    RGUI_COMPONENT_CAPTION_EDITOR,
    RGUI_COMPONENT_COLOR_FILTER_SETTINGS,

    RGUI_COMPONENT_IMAGE_VIEWER,
    RGUI_COMPONENT_VIDEO_PLAYER,
    RGUI_COMPONENT_AUDIO_PLAYER,
    RGUI_COMPONENT_WAVEFORM_VIEWER,
    RGUI_COMPONENT_SCREEN_RECORDER,

    RGUI_COMPONENT_CLOCK_WIDGET,
    RGUI_COMPONENT_CALENDAR_WIDGET,
    RGUI_COMPONENT_CALCULATOR,
    RGUI_COMPONENT_UNIT_CONVERTER,
    RGUI_COMPONENT_TASK_LIST,

    RGUI_COMPONENT_COUNT
} RguiComponentKind;

enum {
    RGUI_COMPONENT_CONTAINER = 1u << 0,
    RGUI_COMPONENT_INTERACTIVE = 1u << 1,
    RGUI_COMPONENT_SYSTEM = 1u << 2,
    RGUI_COMPONENT_PRIVILEGED = 1u << 3
};

enum {
    RGUI_CAP_FILESYSTEM = 1u << 0,
    RGUI_CAP_NETWORK = 1u << 1,
    RGUI_CAP_PROCESS = 1u << 2,
    RGUI_CAP_DEVICE = 1u << 3,
    RGUI_CAP_SECURITY = 1u << 4,
    RGUI_CAP_POWER = 1u << 5,
    RGUI_CAP_DISPLAY = 1u << 6,
    RGUI_CAP_AUDIO = 1u << 7,
    RGUI_CAP_PRIVACY = 1u << 8,
    RGUI_CAP_SYSTEM_SETTINGS = 1u << 9
};

typedef struct {
    RguiComponentKind kind;
    RguiComponentCategory category;
    uint32_t flags;
    uint32_t required_capabilities;
    const char *name;
    double default_width;
    double default_height;
} RguiComponentDescriptor;

typedef enum {
    RGUI_TEMPLATE_BASIC_WINDOW = 0,
    RGUI_TEMPLATE_FILE_MANAGER,
    RGUI_TEMPLATE_SETTINGS_CENTER,
    RGUI_TEMPLATE_TASK_MANAGER,
    RGUI_TEMPLATE_DEVICE_MANAGER,
    RGUI_TEMPLATE_NETWORK_CENTER,
    RGUI_TEMPLATE_SECURITY_CENTER,
    RGUI_TEMPLATE_DESKTOP_SHELL,
    RGUI_TEMPLATE_NOTIFICATION_CENTER,
    RGUI_TEMPLATE_AUDIO_APPLICATION,
    RGUI_TEMPLATE_MEDIA_PLAYER,
    RGUI_TEMPLATE_TERMINAL,
    RGUI_TEMPLATE_LOGIN_MANAGER,
    RGUI_TEMPLATE_CONTROL_PANEL,
    RGUI_TEMPLATE_COUNT
} RguiTemplateKind;

typedef struct {
    RguiTemplateKind kind;
    const char *name;
    RguiComponentKind root_component;
    uint32_t required_capabilities;
    const char *summary;
} RguiTemplateDescriptor;

typedef enum {
    RGUI_LAYOUT_ABSOLUTE = 0,
    RGUI_LAYOUT_HORIZONTAL,
    RGUI_LAYOUT_VERTICAL,
    RGUI_LAYOUT_GRID,
    RGUI_LAYOUT_DOCK,
    RGUI_LAYOUT_FLOW,
    RGUI_LAYOUT_COUNT
} RguiLayoutKind;

typedef enum {
    RGUI_DOCK_NONE = 0,
    RGUI_DOCK_LEFT,
    RGUI_DOCK_RIGHT,
    RGUI_DOCK_TOP,
    RGUI_DOCK_BOTTOM,
    RGUI_DOCK_FILL
} RguiDockEdge;

enum {
    RGUI_NODE_VISIBLE = 1u << 0,
    RGUI_NODE_ENABLED = 1u << 1
};

typedef enum {
    RGUI_STATUS_OK = 0,
    RGUI_STATUS_INVALID_ARGUMENT,
    RGUI_STATUS_CAPACITY,
    RGUI_STATUS_DUPLICATE_ID,
    RGUI_STATUS_UNKNOWN_COMPONENT,
    RGUI_STATUS_MISSING_PARENT,
    RGUI_STATUS_INVALID_PARENT,
    RGUI_STATUS_INVALID_ROOT,
    RGUI_STATUS_INVALID_GEOMETRY,
    RGUI_STATUS_INVALID_LAYOUT,
    RGUI_STATUS_LAYOUT_OVERFLOW,
    RGUI_STATUS_CAPABILITY_REQUIRED,
    RGUI_STATUS_CONFIRMATION_REQUIRED
} RguiStatus;

typedef struct {
    double x;
    double y;
    double width;
    double height;
} RguiRect;

typedef struct {
    uint32_t id;
    uint32_t parent_id;
    RguiComponentKind kind;
    RguiLayoutKind child_layout;
    uint32_t flags;
    RguiDockEdge dock_edge;
    uint16_t grid_columns;
    double gap;
    RguiRect frame;
    double min_width;
    double min_height;
    double max_width;
    double max_height;
    char text[RGUI_NODE_TEXT_CAPACITY];
    char on_click[RGUI_NODE_ACTION_CAPACITY];
    char event_message[RGUI_NODE_MESSAGE_CAPACITY];
} RguiNode;

typedef struct {
    RguiNode nodes[RGUI_MAX_NODES];
    size_t node_count;
    uint32_t root_id;
    double viewport_width;
    double viewport_height;
} RguiDocument;

typedef struct {
    uint32_t id;
    RguiRect frame;
} RguiLayoutItem;

/* The catalogue is immutable and safe to read concurrently. */
size_t rgui_component_catalog_count(void);
const RguiComponentDescriptor *rgui_component_catalog_at(size_t index);
const RguiComponentDescriptor *rgui_component_find(RguiComponentKind kind);
RguiStatus rgui_component_find_name(const char *name, const RguiComponentDescriptor **descriptor);
size_t rgui_template_catalog_count(void);
const RguiTemplateDescriptor *rgui_template_catalog_at(size_t index);
RguiStatus rgui_component_authorize(RguiComponentKind kind, uint32_t granted_capabilities,
                                    int confirmed, uint32_t *missing_capabilities);

/* Initialize nodes/documents before adding them to a design tree. */
RguiStatus rgui_node_init(RguiNode *node, uint32_t id, uint32_t parent_id, RguiComponentKind kind);
RguiStatus rgui_document_init(RguiDocument *document, uint32_t root_id, RguiComponentKind root_kind,
                              double viewport_width, double viewport_height);
RguiStatus rgui_document_add(RguiDocument *document, const RguiNode *node);
RguiStatus rgui_document_validate(const RguiDocument *document);

/* Resolve the direct children of one container. Call recursively for nested containers. */
RguiStatus rgui_layout_children(const RguiDocument *document, uint32_t parent_id,
                                const RguiRect *available, RguiLayoutItem *items,
                                size_t item_capacity, size_t *items_written);

const char *rgui_status_name(RguiStatus status);

#ifdef __cplusplus
}
#endif

#endif
