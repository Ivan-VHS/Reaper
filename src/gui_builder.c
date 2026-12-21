#include "reaper/gui_builder.h"

#include <math.h>
#include <string.h>

#define COMPONENT(kind_value, category_value, flag_value, capability_value, name_value, width_value, height_value) \
    {kind_value, category_value, flag_value, capability_value, name_value, width_value, height_value}

static const RguiComponentDescriptor component_catalog[] = {
    COMPONENT(RGUI_COMPONENT_BUTTON, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "button", 112.0, 36.0),
    COMPONENT(RGUI_COMPONENT_ICON_BUTTON, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "icon_button", 36.0, 36.0),
    COMPONENT(RGUI_COMPONENT_TOGGLE_BUTTON, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "toggle_button", 112.0, 36.0),
    COMPONENT(RGUI_COMPONENT_LABEL, RGUI_CATEGORY_CORE, 0u, 0u, "label", 80.0, 24.0),
    COMPONENT(RGUI_COMPONENT_RICH_TEXT, RGUI_CATEGORY_CORE, 0u, 0u, "rich_text", 240.0, 120.0),
    COMPONENT(RGUI_COMPONENT_TEXT_FIELD, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "text_field", 220.0, 36.0),
    COMPONENT(RGUI_COMPONENT_PASSWORD_FIELD, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "password_field", 220.0, 36.0),
    COMPONENT(RGUI_COMPONENT_NUMBER_FIELD, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "number_field", 120.0, 36.0),
    COMPONENT(RGUI_COMPONENT_SEARCH_FIELD, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "search_field", 240.0, 36.0),
    COMPONENT(RGUI_COMPONENT_CHECKBOX, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "checkbox", 180.0, 28.0),
    COMPONENT(RGUI_COMPONENT_RADIO_BUTTON, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "radio_button", 180.0, 28.0),
    COMPONENT(RGUI_COMPONENT_SWITCH, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "switch", 72.0, 32.0),
    COMPONENT(RGUI_COMPONENT_COMBO_BOX, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "combo_box", 180.0, 36.0),
    COMPONENT(RGUI_COMPONENT_SLIDER, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "slider", 200.0, 28.0),
    COMPONENT(RGUI_COMPONENT_RANGE_SLIDER, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "range_slider", 220.0, 28.0),
    COMPONENT(RGUI_COMPONENT_PROGRESS_BAR, RGUI_CATEGORY_CORE, 0u, 0u, "progress_bar", 200.0, 12.0),
    COMPONENT(RGUI_COMPONENT_PROGRESS_RING, RGUI_CATEGORY_CORE, 0u, 0u, "progress_ring", 32.0, 32.0),
    COMPONENT(RGUI_COMPONENT_SPINNER, RGUI_CATEGORY_CORE, 0u, 0u, "spinner", 24.0, 24.0),
    COMPONENT(RGUI_COMPONENT_CALENDAR, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "calendar", 280.0, 260.0),
    COMPONENT(RGUI_COMPONENT_TIME_PICKER, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "time_picker", 160.0, 36.0),
    COMPONENT(RGUI_COMPONENT_COLOR_PICKER, RGUI_CATEGORY_CORE, RGUI_COMPONENT_INTERACTIVE, 0u, "color_picker", 240.0, 180.0),

    COMPONENT(RGUI_COMPONENT_PANEL, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "panel", 320.0, 220.0),
    COMPONENT(RGUI_COMPONENT_CARD, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "card", 280.0, 160.0),
    COMPONENT(RGUI_COMPONENT_GROUP_BOX, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "group_box", 280.0, 160.0),
    COMPONENT(RGUI_COMPONENT_STACK, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "stack", 240.0, 180.0),
    COMPONENT(RGUI_COMPONENT_SPLIT_VIEW, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "split_view", 480.0, 320.0),
    COMPONENT(RGUI_COMPONENT_SCROLL_VIEW, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "scroll_view", 320.0, 240.0),
    COMPONENT(RGUI_COMPONENT_TABS, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_INTERACTIVE, 0u, "tabs", 360.0, 240.0),
    COMPONENT(RGUI_COMPONENT_BREADCRUMBS, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "breadcrumbs", 320.0, 32.0),
    COMPONENT(RGUI_COMPONENT_PAGINATION, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "pagination", 240.0, 36.0),
    COMPONENT(RGUI_COMPONENT_NAVIGATION_RAIL, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_CONTAINER, 0u, "navigation_rail", 72.0, 320.0),
    COMPONENT(RGUI_COMPONENT_LIST_VIEW, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "list_view", 240.0, 240.0),
    COMPONENT(RGUI_COMPONENT_TREE_VIEW, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "tree_view", 240.0, 280.0),
    COMPONENT(RGUI_COMPONENT_TABLE_VIEW, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "table_view", 520.0, 300.0),
    COMPONENT(RGUI_COMPONENT_GRID_VIEW, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_INTERACTIVE, 0u, "grid_view", 420.0, 300.0),
    COMPONENT(RGUI_COMPONENT_COMMAND_BAR, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "command_bar", 480.0, 40.0),
    COMPONENT(RGUI_COMPONENT_TOOLBAR, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "toolbar", 480.0, 40.0),
    COMPONENT(RGUI_COMPONENT_MENU, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_INTERACTIVE, 0u, "menu", 220.0, 280.0),
    COMPONENT(RGUI_COMPONENT_CONTEXT_MENU, RGUI_CATEGORY_NAVIGATION, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_INTERACTIVE, 0u, "context_menu", 200.0, 220.0),
    COMPONENT(RGUI_COMPONENT_DIALOG, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "dialog", 480.0, 320.0),
    COMPONENT(RGUI_COMPONENT_MODAL_DIALOG, RGUI_CATEGORY_LAYOUT, RGUI_COMPONENT_CONTAINER, 0u, "modal_dialog", 480.0, 320.0),

    COMPONENT(RGUI_COMPONENT_DESKTOP, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "desktop", 1280.0, 800.0),
    COMPONENT(RGUI_COMPONENT_APPLICATION_WINDOW, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "application_window", 960.0, 640.0),
    COMPONENT(RGUI_COMPONENT_DESKTOP_SHELL, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_DISPLAY, "desktop_shell", 1280.0, 800.0),
    COMPONENT(RGUI_COMPONENT_TASKBAR, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "taskbar", 1280.0, 48.0),
    COMPONENT(RGUI_COMPONENT_DOCK, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "dock", 720.0, 72.0),
    COMPONENT(RGUI_COMPONENT_START_MENU, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "start_menu", 520.0, 620.0),
    COMPONENT(RGUI_COMPONENT_APP_LAUNCHER, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "app_launcher", 720.0, 540.0),
    COMPONENT(RGUI_COMPONENT_SYSTEM_TRAY, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "system_tray", 240.0, 36.0),
    COMPONENT(RGUI_COMPONENT_NOTIFICATION_CENTER, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "notification_center", 380.0, 640.0),
    COMPONENT(RGUI_COMPONENT_QUICK_SETTINGS, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "quick_settings", 360.0, 420.0),
    COMPONENT(RGUI_COMPONENT_WIDGET_PANEL, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "widget_panel", 420.0, 640.0),
    COMPONENT(RGUI_COMPONENT_LOCK_SCREEN, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_SECURITY | RGUI_CAP_DISPLAY, "lock_screen", 1280.0, 800.0),
    COMPONENT(RGUI_COMPONENT_LOGIN_SCREEN, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_SECURITY | RGUI_CAP_DISPLAY, "login_screen", 1280.0, 800.0),
    COMPONENT(RGUI_COMPONENT_WINDOW_SWITCHER, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "window_switcher", 720.0, 420.0),
    COMPONENT(RGUI_COMPONENT_VIRTUAL_DESKTOP, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "virtual_desktop", 1280.0, 800.0),
    COMPONENT(RGUI_COMPONENT_SNAP_LAYOUT, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "snap_layout", 640.0, 420.0),
    COMPONENT(RGUI_COMPONENT_STATUS_BAR, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "status_bar", 640.0, 28.0),
    COMPONENT(RGUI_COMPONENT_WINDOW_TITLEBAR, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "window_titlebar", 640.0, 40.0),
    COMPONENT(RGUI_COMPONENT_CONTROL_PANEL, RGUI_CATEGORY_DESKTOP, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "control_panel", 960.0, 640.0),

    COMPONENT(RGUI_COMPONENT_FILE_BROWSER, RGUI_CATEGORY_FILES, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_browser", 960.0, 640.0),
    COMPONENT(RGUI_COMPONENT_DIRECTORY_TREE, RGUI_CATEGORY_FILES, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "directory_tree", 240.0, 420.0),
    COMPONENT(RGUI_COMPONENT_FILE_GRID, RGUI_CATEGORY_FILES, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_grid", 640.0, 480.0),
    COMPONENT(RGUI_COMPONENT_FILE_TABLE, RGUI_CATEGORY_FILES, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_table", 640.0, 480.0),
    COMPONENT(RGUI_COMPONENT_FILE_PREVIEW, RGUI_CATEGORY_FILES, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_preview", 320.0, 360.0),
    COMPONENT(RGUI_COMPONENT_FILE_PROPERTIES, RGUI_CATEGORY_FILES, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_properties", 360.0, 420.0),
    COMPONENT(RGUI_COMPONENT_FILE_SEARCH, RGUI_CATEGORY_FILES, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_search", 280.0, 36.0),
    COMPONENT(RGUI_COMPONENT_FILE_FILTER, RGUI_CATEGORY_FILES, RGUI_COMPONENT_INTERACTIVE, RGUI_CAP_FILESYSTEM, "file_filter", 220.0, 36.0),
    COMPONENT(RGUI_COMPONENT_FILE_TRANSFER_QUEUE, RGUI_CATEGORY_FILES, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "file_transfer_queue", 420.0, 280.0),
    COMPONENT(RGUI_COMPONENT_ARCHIVE_MANAGER, RGUI_CATEGORY_FILES, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "archive_manager", 640.0, 420.0),
    COMPONENT(RGUI_COMPONENT_STORAGE_USAGE, RGUI_CATEGORY_FILES, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "storage_usage", 320.0, 220.0),

    COMPONENT(RGUI_COMPONENT_SETTINGS_PAGE, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_page", 800.0, 600.0),
    COMPONENT(RGUI_COMPONENT_SETTINGS_GROUP, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_group", 640.0, 260.0),
    COMPONENT(RGUI_COMPONENT_SETTINGS_ROW, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_row", 640.0, 56.0),
    COMPONENT(RGUI_COMPONENT_SETTINGS_CARD, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_card", 360.0, 160.0),
    COMPONENT(RGUI_COMPONENT_SETTINGS_SEARCH, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_search", 360.0, 36.0),
    COMPONENT(RGUI_COMPONENT_SETTINGS_ACTION, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "settings_action", 180.0, 36.0),
    COMPONENT(RGUI_COMPONENT_THEME_PICKER, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "theme_picker", 360.0, 240.0),
    COMPONENT(RGUI_COMPONENT_ACCESSIBILITY_PANEL, RGUI_CATEGORY_SETTINGS, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_PRIVACY, "accessibility_panel", 640.0, 420.0),

    COMPONENT(RGUI_COMPONENT_PROCESS_TABLE, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_PROCESS, "process_table", 680.0, 360.0),
    COMPONENT(RGUI_COMPONENT_PROCESS_TREE, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_PROCESS, "process_tree", 520.0, 360.0),
    COMPONENT(RGUI_COMPONENT_RESOURCE_CHART, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_SYSTEM, RGUI_CAP_PROCESS, "resource_chart", 360.0, 220.0),
    COMPONENT(RGUI_COMPONENT_EVENT_LOG, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_SYSTEM, RGUI_CAP_SYSTEM_SETTINGS, "event_log", 680.0, 420.0),
    COMPONENT(RGUI_COMPONENT_SERVICE_LIST, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_PROCESS, "service_list", 620.0, 360.0),
    COMPONENT(RGUI_COMPONENT_PERFORMANCE_DASHBOARD, RGUI_CATEGORY_MONITORING, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_PROCESS, "performance_dashboard", 960.0, 640.0),

    COMPONENT(RGUI_COMPONENT_HARDWARE_TREE, RGUI_CATEGORY_HARDWARE, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DEVICE, "hardware_tree", 320.0, 480.0),
    COMPONENT(RGUI_COMPONENT_SENSOR_DASHBOARD, RGUI_CATEGORY_HARDWARE, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_DEVICE, "sensor_dashboard", 800.0, 520.0),
    COMPONENT(RGUI_COMPONENT_GPU_INFORMATION, RGUI_CATEGORY_HARDWARE, RGUI_COMPONENT_SYSTEM, RGUI_CAP_DEVICE, "gpu_information", 360.0, 240.0),
    COMPONENT(RGUI_COMPONENT_BATTERY_MONITOR, RGUI_CATEGORY_HARDWARE, RGUI_COMPONENT_SYSTEM, RGUI_CAP_POWER | RGUI_CAP_DEVICE, "battery_monitor", 320.0, 220.0),
    COMPONENT(RGUI_COMPONENT_DRIVER_PROPERTIES, RGUI_CATEGORY_HARDWARE, RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_DEVICE, "driver_properties", 420.0, 320.0),

    COMPONENT(RGUI_COMPONENT_FIREWALL_RULES, RGUI_CATEGORY_SECURITY, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_SECURITY | RGUI_CAP_NETWORK, "firewall_rules", 680.0, 420.0),
    COMPONENT(RGUI_COMPONENT_PERMISSION_MATRIX, RGUI_CATEGORY_SECURITY, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_SECURITY, "permission_matrix", 640.0, 420.0),
    COMPONENT(RGUI_COMPONENT_CERTIFICATE_VIEWER, RGUI_CATEGORY_SECURITY, RGUI_COMPONENT_SYSTEM, RGUI_CAP_SECURITY, "certificate_viewer", 640.0, 420.0),
    COMPONENT(RGUI_COMPONENT_SECURITY_DASHBOARD, RGUI_CATEGORY_SECURITY, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_SYSTEM, RGUI_CAP_SECURITY, "security_dashboard", 840.0, 580.0),

    COMPONENT(RGUI_COMPONENT_NETWORK_INTERFACE_LIST, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "network_interface_list", 520.0, 300.0),
    COMPONENT(RGUI_COMPONENT_WIFI_NETWORK_LIST, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "wifi_network_list", 420.0, 360.0),
    COMPONENT(RGUI_COMPONENT_IP_CONFIGURATION, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "ip_configuration", 440.0, 360.0),
    COMPONENT(RGUI_COMPONENT_ROUTING_TABLE, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "routing_table", 640.0, 320.0),
    COMPONENT(RGUI_COMPONENT_VPN_CONNECTION_LIST, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "vpn_connection_list", 480.0, 320.0),
    COMPONENT(RGUI_COMPONENT_PORT_MONITOR, RGUI_CATEGORY_NETWORK, RGUI_COMPONENT_SYSTEM, RGUI_CAP_NETWORK, "port_monitor", 620.0, 360.0),

    COMPONENT(RGUI_COMPONENT_DISK_LIST, RGUI_CATEGORY_STORAGE, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "disk_list", 520.0, 300.0),
    COMPONENT(RGUI_COMPONENT_PARTITION_TABLE, RGUI_CATEGORY_STORAGE, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_FILESYSTEM, "partition_table", 680.0, 360.0),
    COMPONENT(RGUI_COMPONENT_BACKUP_BROWSER, RGUI_CATEGORY_STORAGE, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "backup_browser", 640.0, 420.0),
    COMPONENT(RGUI_COMPONENT_SNAPSHOT_BROWSER, RGUI_CATEGORY_STORAGE, RGUI_COMPONENT_INTERACTIVE | RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM, "snapshot_browser", 640.0, 420.0),

    COMPONENT(RGUI_COMPONENT_TERMINAL_VIEW, RGUI_CATEGORY_DEVELOPER, RGUI_COMPONENT_SYSTEM, RGUI_CAP_PROCESS, "terminal_view", 720.0, 420.0),
    COMPONENT(RGUI_COMPONENT_TERMINAL_TABS, RGUI_CATEGORY_DEVELOPER, RGUI_COMPONENT_CONTAINER | RGUI_COMPONENT_INTERACTIVE, RGUI_CAP_PROCESS, "terminal_tabs", 720.0, 460.0),
    COMPONENT(RGUI_COMPONENT_CODE_EDITOR, RGUI_CATEGORY_DEVELOPER, RGUI_COMPONENT_INTERACTIVE, 0u, "code_editor", 720.0, 480.0),
    COMPONENT(RGUI_COMPONENT_DIAGNOSTIC_LIST, RGUI_CATEGORY_DEVELOPER, RGUI_COMPONENT_SYSTEM, 0u, "diagnostic_list", 520.0, 240.0),

    COMPONENT(RGUI_COMPONENT_SCREEN_READER_SETTINGS, RGUI_CATEGORY_ACCESSIBILITY, RGUI_COMPONENT_SYSTEM, RGUI_CAP_PRIVACY, "screen_reader_settings", 420.0, 300.0),
    COMPONENT(RGUI_COMPONENT_MAGNIFIER_SETTINGS, RGUI_CATEGORY_ACCESSIBILITY, RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "magnifier_settings", 420.0, 300.0),
    COMPONENT(RGUI_COMPONENT_CAPTION_EDITOR, RGUI_CATEGORY_ACCESSIBILITY, RGUI_COMPONENT_INTERACTIVE, RGUI_CAP_PRIVACY, "caption_editor", 520.0, 320.0),
    COMPONENT(RGUI_COMPONENT_COLOR_FILTER_SETTINGS, RGUI_CATEGORY_ACCESSIBILITY, RGUI_COMPONENT_SYSTEM, RGUI_CAP_DISPLAY, "color_filter_settings", 420.0, 280.0),

    COMPONENT(RGUI_COMPONENT_IMAGE_VIEWER, RGUI_CATEGORY_MEDIA, RGUI_COMPONENT_SYSTEM, RGUI_CAP_FILESYSTEM | RGUI_CAP_DISPLAY, "image_viewer", 640.0, 480.0),
    COMPONENT(RGUI_COMPONENT_VIDEO_PLAYER, RGUI_CATEGORY_MEDIA, RGUI_COMPONENT_SYSTEM, RGUI_CAP_AUDIO | RGUI_CAP_DISPLAY, "video_player", 720.0, 480.0),
    COMPONENT(RGUI_COMPONENT_AUDIO_PLAYER, RGUI_CATEGORY_MEDIA, RGUI_COMPONENT_SYSTEM, RGUI_CAP_AUDIO, "audio_player", 420.0, 180.0),
    COMPONENT(RGUI_COMPONENT_WAVEFORM_VIEWER, RGUI_CATEGORY_MEDIA, RGUI_COMPONENT_SYSTEM, RGUI_CAP_AUDIO, "waveform_viewer", 640.0, 220.0),
    COMPONENT(RGUI_COMPONENT_SCREEN_RECORDER, RGUI_CATEGORY_MEDIA, RGUI_COMPONENT_SYSTEM | RGUI_COMPONENT_PRIVILEGED, RGUI_CAP_DISPLAY | RGUI_CAP_PRIVACY, "screen_recorder", 420.0, 280.0),

    COMPONENT(RGUI_COMPONENT_CLOCK_WIDGET, RGUI_CATEGORY_PRODUCTIVITY, RGUI_COMPONENT_SYSTEM, 0u, "clock_widget", 180.0, 80.0),
    COMPONENT(RGUI_COMPONENT_CALENDAR_WIDGET, RGUI_CATEGORY_PRODUCTIVITY, RGUI_COMPONENT_SYSTEM, 0u, "calendar_widget", 280.0, 280.0),
    COMPONENT(RGUI_COMPONENT_CALCULATOR, RGUI_CATEGORY_PRODUCTIVITY, RGUI_COMPONENT_INTERACTIVE, 0u, "calculator", 280.0, 360.0),
    COMPONENT(RGUI_COMPONENT_UNIT_CONVERTER, RGUI_CATEGORY_PRODUCTIVITY, RGUI_COMPONENT_INTERACTIVE, 0u, "unit_converter", 360.0, 240.0),
    COMPONENT(RGUI_COMPONENT_TASK_LIST, RGUI_CATEGORY_PRODUCTIVITY, RGUI_COMPONENT_INTERACTIVE, 0u, "task_list", 320.0, 360.0)
};

static const RguiTemplateDescriptor template_catalog[] = {
    {RGUI_TEMPLATE_BASIC_WINDOW, "basic-window", RGUI_COMPONENT_APPLICATION_WINDOW, RGUI_CAP_DISPLAY,
     "A resizable application window with a content container and status area."},
    {RGUI_TEMPLATE_FILE_MANAGER, "file-manager", RGUI_COMPONENT_FILE_BROWSER, RGUI_CAP_FILESYSTEM | RGUI_CAP_DISPLAY,
     "A file workspace with directory navigation, search, views and a status bar."},
    {RGUI_TEMPLATE_SETTINGS_CENTER, "settings-center", RGUI_COMPONENT_CONTROL_PANEL, RGUI_CAP_SYSTEM_SETTINGS | RGUI_CAP_DISPLAY,
     "A searchable settings shell with categories, groups and typed setting rows."},
    {RGUI_TEMPLATE_TASK_MANAGER, "task-manager", RGUI_COMPONENT_PERFORMANCE_DASHBOARD, RGUI_CAP_PROCESS | RGUI_CAP_DISPLAY,
     "A process table and resource dashboard with read-only inspection by default."},
    {RGUI_TEMPLATE_DEVICE_MANAGER, "device-manager", RGUI_COMPONENT_HARDWARE_TREE, RGUI_CAP_DEVICE | RGUI_CAP_DISPLAY,
     "A hardware tree and device-property workspace."},
    {RGUI_TEMPLATE_NETWORK_CENTER, "network-center", RGUI_COMPONENT_NETWORK_INTERFACE_LIST, RGUI_CAP_NETWORK | RGUI_CAP_DISPLAY,
     "A network interface and connection configuration workspace."},
    {RGUI_TEMPLATE_SECURITY_CENTER, "security-center", RGUI_COMPONENT_SECURITY_DASHBOARD, RGUI_CAP_SECURITY | RGUI_CAP_DISPLAY,
     "A security overview with explicit privilege gates for mutations."},
    {RGUI_TEMPLATE_DESKTOP_SHELL, "desktop-shell", RGUI_COMPONENT_DESKTOP_SHELL, RGUI_CAP_DISPLAY,
     "A desktop root with taskbar, launcher, tray, widgets and notification surfaces."},
    {RGUI_TEMPLATE_NOTIFICATION_CENTER, "notification-center", RGUI_COMPONENT_NOTIFICATION_CENTER, RGUI_CAP_DISPLAY,
     "A notification feed with grouping and focus controls."},
    {RGUI_TEMPLATE_AUDIO_APPLICATION, "audio-application", RGUI_COMPONENT_APPLICATION_WINDOW, RGUI_CAP_AUDIO | RGUI_CAP_DISPLAY,
     "An audio application shell with transport, meter and waveform regions."},
    {RGUI_TEMPLATE_MEDIA_PLAYER, "media-player", RGUI_COMPONENT_APPLICATION_WINDOW, RGUI_CAP_AUDIO | RGUI_CAP_DISPLAY,
     "A media player window with a playback surface and controls."},
    {RGUI_TEMPLATE_TERMINAL, "terminal", RGUI_COMPONENT_TERMINAL_TABS, RGUI_CAP_PROCESS | RGUI_CAP_DISPLAY,
     "A tabbed terminal workspace; command execution remains capability-gated."},
    {RGUI_TEMPLATE_LOGIN_MANAGER, "login-manager", RGUI_COMPONENT_LOGIN_SCREEN, RGUI_CAP_SECURITY | RGUI_CAP_DISPLAY,
     "A sign-in surface that delegates authentication to the platform security service."},
    {RGUI_TEMPLATE_CONTROL_PANEL, "control-panel", RGUI_COMPONENT_CONTROL_PANEL, RGUI_CAP_SYSTEM_SETTINGS | RGUI_CAP_DISPLAY,
     "A classic category-based system administration workspace."}
};

static int finite_between(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int valid_frame(const RguiRect *frame) {
    return frame != NULL &&
        finite_between(frame->x, -RGUI_GEOMETRY_MAX, RGUI_GEOMETRY_MAX) &&
        finite_between(frame->y, -RGUI_GEOMETRY_MAX, RGUI_GEOMETRY_MAX) &&
        finite_between(frame->width, 0.0, RGUI_GEOMETRY_MAX) &&
        finite_between(frame->height, 0.0, RGUI_GEOMETRY_MAX);
}

static int valid_action_name(const char *action) {
    return action != NULL &&
        (action[0] == '\0' ||
         strcmp(action, "show-message") == 0 ||
         strcmp(action, "close-window") == 0);
}

static int valid_node(const RguiNode *node) {
    const uint32_t known_flags = RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED;
    const RguiComponentDescriptor *descriptor;
    if (node == NULL || node->id == 0u ||
        node->kind <= 0 || node->kind >= RGUI_COMPONENT_COUNT) return 0;
    descriptor = rgui_component_find(node->kind);
    if (descriptor == NULL ||
        memchr(node->text, '\0', sizeof(node->text)) == NULL ||
        memchr(node->on_click, '\0', sizeof(node->on_click)) == NULL ||
        memchr(node->event_message, '\0', sizeof(node->event_message)) == NULL ||
        !valid_action_name(node->on_click)) return 0;
    if (node->on_click[0] != '\0' &&
        (descriptor->flags & RGUI_COMPONENT_INTERACTIVE) == 0u) return 0;
    return
        node->child_layout >= RGUI_LAYOUT_ABSOLUTE && node->child_layout < RGUI_LAYOUT_COUNT &&
        node->dock_edge >= RGUI_DOCK_NONE && node->dock_edge <= RGUI_DOCK_FILL &&
        (node->flags & ~known_flags) == 0u &&
        node->grid_columns <= RGUI_MAX_NODES &&
        finite_between(node->gap, 0.0, RGUI_MAX_GAP) &&
        valid_frame(&node->frame) &&
        finite_between(node->min_width, 0.0, RGUI_GEOMETRY_MAX) &&
        finite_between(node->min_height, 0.0, RGUI_GEOMETRY_MAX) &&
        finite_between(node->max_width, 0.0, RGUI_GEOMETRY_MAX) &&
        finite_between(node->max_height, 0.0, RGUI_GEOMETRY_MAX) &&
        node->min_width <= node->max_width &&
        node->min_height <= node->max_height;
}

static size_t find_node_index(const RguiDocument *document, uint32_t id) {
    size_t index;
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == id) return index;
    }
    return RGUI_MAX_NODES;
}

static double clamp_size(double preferred, double minimum, double maximum) {
    double result = preferred;
    if (result < minimum) result = minimum;
    if (result > maximum) result = maximum;
    return result;
}

static RguiStatus resolve_size(double preferred, double minimum, double maximum,
                               double available, double *resolved) {
    double candidate;
    if (resolved == NULL || !finite_between(available, 0.0, RGUI_GEOMETRY_MAX) ||
        !finite_between(preferred, 0.0, RGUI_GEOMETRY_MAX) ||
        !finite_between(minimum, 0.0, RGUI_GEOMETRY_MAX) ||
        !finite_between(maximum, minimum, RGUI_GEOMETRY_MAX)) {
        return RGUI_STATUS_INVALID_GEOMETRY;
    }
    if (available < minimum) return RGUI_STATUS_LAYOUT_OVERFLOW;
    candidate = preferred > 0.0 ? preferred : available;
    candidate = clamp_size(candidate, minimum, maximum);
    if (candidate > available) return RGUI_STATUS_LAYOUT_OVERFLOW;
    *resolved = candidate;
    return RGUI_STATUS_OK;
}

size_t rgui_component_catalog_count(void) {
    return sizeof(component_catalog) / sizeof(component_catalog[0]);
}

const RguiComponentDescriptor *rgui_component_catalog_at(size_t index) {
    if (index >= rgui_component_catalog_count()) return NULL;
    return &component_catalog[index];
}

const RguiComponentDescriptor *rgui_component_find(RguiComponentKind kind) {
    size_t index;
    for (index = 0u; index < rgui_component_catalog_count(); ++index) {
        if (component_catalog[index].kind == kind) return &component_catalog[index];
    }
    return NULL;
}

RguiStatus rgui_component_find_name(const char *name, const RguiComponentDescriptor **descriptor) {
    size_t index;
    if (name == NULL || descriptor == NULL || name[0] == '\0') return RGUI_STATUS_INVALID_ARGUMENT;
    for (index = 0u; index < rgui_component_catalog_count(); ++index) {
        if (strcmp(component_catalog[index].name, name) == 0) {
            *descriptor = &component_catalog[index];
            return RGUI_STATUS_OK;
        }
    }
    return RGUI_STATUS_UNKNOWN_COMPONENT;
}

size_t rgui_template_catalog_count(void) {
    return sizeof(template_catalog) / sizeof(template_catalog[0]);
}

const RguiTemplateDescriptor *rgui_template_catalog_at(size_t index) {
    if (index >= rgui_template_catalog_count()) return NULL;
    return &template_catalog[index];
}

RguiStatus rgui_component_authorize(RguiComponentKind kind, uint32_t granted_capabilities,
                                    int confirmed, uint32_t *missing_capabilities) {
    const RguiComponentDescriptor *descriptor = rgui_component_find(kind);
    uint32_t missing;
    if (descriptor == NULL || missing_capabilities == NULL || (confirmed != 0 && confirmed != 1)) {
        return RGUI_STATUS_INVALID_ARGUMENT;
    }
    missing = descriptor->required_capabilities & ~granted_capabilities;
    *missing_capabilities = missing;
    if (missing != 0u) return RGUI_STATUS_CAPABILITY_REQUIRED;
    if ((descriptor->flags & RGUI_COMPONENT_PRIVILEGED) != 0u && confirmed == 0) {
        return RGUI_STATUS_CONFIRMATION_REQUIRED;
    }
    return RGUI_STATUS_OK;
}

RguiStatus rgui_node_init(RguiNode *node, uint32_t id, uint32_t parent_id, RguiComponentKind kind) {
    const RguiComponentDescriptor *descriptor;
    if (node == NULL || id == 0u) return RGUI_STATUS_INVALID_ARGUMENT;
    descriptor = rgui_component_find(kind);
    if (descriptor == NULL) return RGUI_STATUS_UNKNOWN_COMPONENT;
    memset(node, 0, sizeof(*node));
    node->id = id;
    node->parent_id = parent_id;
    node->kind = kind;
    node->child_layout = RGUI_LAYOUT_ABSOLUTE;
    node->flags = RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED;
    node->frame.width = descriptor->default_width;
    node->frame.height = descriptor->default_height;
    node->max_width = RGUI_GEOMETRY_MAX;
    node->max_height = RGUI_GEOMETRY_MAX;
    return RGUI_STATUS_OK;
}

RguiStatus rgui_document_init(RguiDocument *document, uint32_t root_id, RguiComponentKind root_kind,
                              double viewport_width, double viewport_height) {
    RguiNode root;
    const RguiComponentDescriptor *descriptor;
    RguiStatus status;
    if (document == NULL || root_id == 0u ||
        !finite_between(viewport_width, 1.0, RGUI_GEOMETRY_MAX) ||
        !finite_between(viewport_height, 1.0, RGUI_GEOMETRY_MAX)) {
        return RGUI_STATUS_INVALID_ARGUMENT;
    }
    descriptor = rgui_component_find(root_kind);
    if (descriptor == NULL) return RGUI_STATUS_UNKNOWN_COMPONENT;
    if ((descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) return RGUI_STATUS_INVALID_ROOT;
    status = rgui_node_init(&root, root_id, 0u, root_kind);
    if (status != RGUI_STATUS_OK) return status;
    root.frame.x = 0.0;
    root.frame.y = 0.0;
    root.frame.width = viewport_width;
    root.frame.height = viewport_height;
    memset(document, 0, sizeof(*document));
    document->nodes[0] = root;
    document->node_count = 1u;
    document->root_id = root_id;
    document->viewport_width = viewport_width;
    document->viewport_height = viewport_height;
    return RGUI_STATUS_OK;
}

RguiStatus rgui_document_validate(const RguiDocument *document) {
    size_t root_index;
    size_t index;
    if (document == NULL || document->node_count == 0u || document->node_count > RGUI_MAX_NODES ||
        document->root_id == 0u ||
        !finite_between(document->viewport_width, 1.0, RGUI_GEOMETRY_MAX) ||
        !finite_between(document->viewport_height, 1.0, RGUI_GEOMETRY_MAX)) {
        return RGUI_STATUS_INVALID_ARGUMENT;
    }
    root_index = find_node_index(document, document->root_id);
    if (root_index == RGUI_MAX_NODES) return RGUI_STATUS_INVALID_ROOT;
    if (document->nodes[root_index].parent_id != 0u ||
        rgui_component_find(document->nodes[root_index].kind) == NULL ||
        (rgui_component_find(document->nodes[root_index].kind)->flags & RGUI_COMPONENT_CONTAINER) == 0u) {
        return RGUI_STATUS_INVALID_ROOT;
    }

    for (index = 0u; index < document->node_count; ++index) {
        const RguiNode *node = &document->nodes[index];
        const RguiComponentDescriptor *descriptor = rgui_component_find(node->kind);
        size_t other;
        if (descriptor == NULL) return RGUI_STATUS_UNKNOWN_COMPONENT;
        if (!valid_node(node)) return RGUI_STATUS_INVALID_GEOMETRY;
        for (other = index + 1u; other < document->node_count; ++other) {
            if (node->id == document->nodes[other].id) return RGUI_STATUS_DUPLICATE_ID;
        }
        if (node->id != document->root_id) {
            size_t parent_index;
            const RguiComponentDescriptor *parent_descriptor;
            if (node->parent_id == 0u) return RGUI_STATUS_INVALID_ROOT;
            parent_index = find_node_index(document, node->parent_id);
            if (parent_index == RGUI_MAX_NODES) return RGUI_STATUS_MISSING_PARENT;
            parent_descriptor = rgui_component_find(document->nodes[parent_index].kind);
            if (parent_descriptor == NULL ||
                (parent_descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) {
                return RGUI_STATUS_INVALID_PARENT;
            }
            if (document->nodes[parent_index].child_layout == RGUI_LAYOUT_DOCK) {
                if (node->dock_edge == RGUI_DOCK_NONE) return RGUI_STATUS_INVALID_LAYOUT;
            } else if (node->dock_edge != RGUI_DOCK_NONE) {
                return RGUI_STATUS_INVALID_LAYOUT;
            }
        }

        /* Parent links are bounded by node_count; a longer walk proves a cycle. */
        {
            uint32_t ancestor = node->parent_id;
            size_t depth = 0u;
            while (ancestor != 0u) {
                size_t ancestor_index;
                if (ancestor == node->id) return RGUI_STATUS_INVALID_PARENT;
                ancestor_index = find_node_index(document, ancestor);
                if (ancestor_index == RGUI_MAX_NODES) return RGUI_STATUS_MISSING_PARENT;
                ancestor = document->nodes[ancestor_index].parent_id;
                ++depth;
                if (depth > document->node_count) return RGUI_STATUS_INVALID_PARENT;
            }
        }
    }

    /* Dock fill consumes the remaining rectangle and therefore must be the final child. */
    for (index = 0u; index < document->node_count; ++index) {
        const RguiNode *parent = &document->nodes[index];
        size_t child_index;
        size_t fill_count = 0u;
        size_t last_child = RGUI_MAX_NODES;
        if (parent->child_layout != RGUI_LAYOUT_DOCK) continue;
        for (child_index = 0u; child_index < document->node_count; ++child_index) {
            if (document->nodes[child_index].parent_id == parent->id) {
                last_child = child_index;
                if (document->nodes[child_index].dock_edge == RGUI_DOCK_FILL) ++fill_count;
            }
        }
        if (fill_count > 1u) return RGUI_STATUS_INVALID_LAYOUT;
        if (fill_count == 1u && document->nodes[last_child].dock_edge != RGUI_DOCK_FILL) {
            return RGUI_STATUS_INVALID_LAYOUT;
        }
    }
    return RGUI_STATUS_OK;
}

RguiStatus rgui_document_add(RguiDocument *document, const RguiNode *node) {
    size_t parent_index;
    const RguiComponentDescriptor *parent_descriptor;
    RguiStatus status;
    if (document == NULL || node == NULL) return RGUI_STATUS_INVALID_ARGUMENT;
    status = rgui_document_validate(document);
    if (status != RGUI_STATUS_OK) return status;
    if (rgui_component_find(node->kind) == NULL) return RGUI_STATUS_UNKNOWN_COMPONENT;
    if (!valid_node(node)) return RGUI_STATUS_INVALID_GEOMETRY;
    if (find_node_index(document, node->id) != RGUI_MAX_NODES) return RGUI_STATUS_DUPLICATE_ID;
    if (document->node_count >= RGUI_MAX_NODES) return RGUI_STATUS_CAPACITY;
    parent_index = find_node_index(document, node->parent_id);
    if (parent_index == RGUI_MAX_NODES) return RGUI_STATUS_MISSING_PARENT;
    parent_descriptor = rgui_component_find(document->nodes[parent_index].kind);
    if (parent_descriptor == NULL || (parent_descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) {
        return RGUI_STATUS_INVALID_PARENT;
    }
    document->nodes[document->node_count] = *node;
    ++document->node_count;
    status = rgui_document_validate(document);
    if (status != RGUI_STATUS_OK) {
        --document->node_count;
        memset(&document->nodes[document->node_count], 0, sizeof(document->nodes[0]));
        return status;
    }
    return RGUI_STATUS_OK;
}

static RguiStatus layout_absolute(const RguiDocument *document, const RguiNode *parent,
                                  const RguiRect *available, const size_t *children,
                                  size_t child_count, RguiLayoutItem *items) {
    size_t index;
    (void)parent;
    for (index = 0u; index < child_count; ++index) {
        const RguiNode *child = &document->nodes[children[index]];
        RguiRect frame = {
            available->x + child->frame.x,
            available->y + child->frame.y,
            child->frame.width,
            child->frame.height
        };
        if (!valid_frame(&frame) ||
            !finite_between(frame.x + frame.width, -RGUI_GEOMETRY_MAX, RGUI_GEOMETRY_MAX) ||
            !finite_between(frame.y + frame.height, -RGUI_GEOMETRY_MAX, RGUI_GEOMETRY_MAX) ||
            !finite_between(frame.width, child->min_width, child->max_width) ||
            !finite_between(frame.height, child->min_height, child->max_height)) {
            return RGUI_STATUS_INVALID_GEOMETRY;
        }
        items[index].id = child->id;
        items[index].frame = frame;
    }
    return RGUI_STATUS_OK;
}

static RguiStatus layout_flex(const RguiDocument *document, const RguiNode *parent,
                              const RguiRect *available, const size_t *children,
                              size_t child_count, int horizontal, RguiLayoutItem *items) {
    size_t index;
    size_t flexible_count = 0u;
    double fixed_total = 0.0;
    double main_available = horizontal ? available->width : available->height;
    double cross_available = horizontal ? available->height : available->width;
    double gaps = child_count > 1u ? parent->gap * (double)(child_count - 1u) : 0.0;
    double flexible_size = 0.0;
    double cursor = horizontal ? available->x : available->y;

    for (index = 0u; index < child_count; ++index) {
        const RguiNode *child = &document->nodes[children[index]];
        double preferred = horizontal ? child->frame.width : child->frame.height;
        double minimum = horizontal ? child->min_width : child->min_height;
        double maximum = horizontal ? child->max_width : child->max_height;
        if (preferred <= 0.0) ++flexible_count;
        else fixed_total += clamp_size(preferred, minimum, maximum);
    }
    if (fixed_total + gaps > main_available) return RGUI_STATUS_LAYOUT_OVERFLOW;
    if (flexible_count > 0u) {
        flexible_size = (main_available - fixed_total - gaps) / (double)flexible_count;
    }

    for (index = 0u; index < child_count; ++index) {
        const RguiNode *child = &document->nodes[children[index]];
        double preferred_main = horizontal ? child->frame.width : child->frame.height;
        double minimum_main = horizontal ? child->min_width : child->min_height;
        double maximum_main = horizontal ? child->max_width : child->max_height;
        double preferred_cross = horizontal ? child->frame.height : child->frame.width;
        double minimum_cross = horizontal ? child->min_height : child->min_width;
        double maximum_cross = horizontal ? child->max_height : child->max_width;
        double main_size;
        double cross_size;
        RguiStatus status = resolve_size(preferred_main, minimum_main, maximum_main,
                                         preferred_main > 0.0 ? main_available : flexible_size,
                                         &main_size);
        if (status != RGUI_STATUS_OK) return status;
        status = resolve_size(preferred_cross, minimum_cross, maximum_cross, cross_available, &cross_size);
        if (status != RGUI_STATUS_OK) return status;

        items[index].id = child->id;
        if (horizontal) {
            items[index].frame = (RguiRect){cursor, available->y, main_size, cross_size};
        } else {
            items[index].frame = (RguiRect){available->x, cursor, cross_size, main_size};
        }
        cursor += main_size + parent->gap;
    }
    return RGUI_STATUS_OK;
}

static RguiStatus layout_grid(const RguiDocument *document, const RguiNode *parent,
                              const RguiRect *available, const size_t *children,
                              size_t child_count, int flow, RguiLayoutItem *items) {
    size_t columns = parent->grid_columns;
    size_t rows;
    size_t index;
    double cell_width;
    double cell_height;
    double horizontal_gaps;
    double vertical_gaps;

    if (columns == 0u) {
        if (flow) {
            double minimum_item_width = 160.0;
            size_t candidate;
            for (index = 0u; index < child_count; ++index) {
                const RguiNode *child = &document->nodes[children[index]];
                if (child->min_width > minimum_item_width) minimum_item_width = child->min_width;
            }
            candidate = (size_t)floor((available->width + parent->gap) /
                                      (minimum_item_width + parent->gap));
            columns = candidate > 0u ? candidate : 1u;
        } else {
            columns = (size_t)ceil(sqrt((double)child_count));
        }
    }
    if (columns == 0u) columns = 1u;
    if (columns > child_count) columns = child_count;
    rows = (child_count + columns - 1u) / columns;
    horizontal_gaps = columns > 1u ? parent->gap * (double)(columns - 1u) : 0.0;
    vertical_gaps = rows > 1u ? parent->gap * (double)(rows - 1u) : 0.0;
    if (horizontal_gaps > available->width || vertical_gaps > available->height) {
        return RGUI_STATUS_LAYOUT_OVERFLOW;
    }
    cell_width = (available->width - horizontal_gaps) / (double)columns;
    cell_height = (available->height - vertical_gaps) / (double)rows;

    for (index = 0u; index < child_count; ++index) {
        const RguiNode *child = &document->nodes[children[index]];
        size_t column = index % columns;
        size_t row = index / columns;
        double width;
        double height;
        RguiStatus status = resolve_size(child->frame.width, child->min_width,
                                         child->max_width, cell_width, &width);
        if (status != RGUI_STATUS_OK) return status;
        status = resolve_size(child->frame.height, child->min_height,
                              child->max_height, cell_height, &height);
        if (status != RGUI_STATUS_OK) return status;
        items[index].id = child->id;
        items[index].frame = (RguiRect){
            available->x + (double)column * (cell_width + parent->gap),
            available->y + (double)row * (cell_height + parent->gap),
            width,
            height
        };
    }
    return RGUI_STATUS_OK;
}

static RguiStatus layout_dock(const RguiDocument *document, const RguiNode *parent,
                              const RguiRect *available, const size_t *children,
                              size_t child_count, RguiLayoutItem *items) {
    RguiRect remaining = *available;
    size_t index;
    for (index = 0u; index < child_count; ++index) {
        const RguiNode *child = &document->nodes[children[index]];
        RguiRect frame = remaining;
        double primary_size;
        double cross_size;
        RguiStatus status;
        switch (child->dock_edge) {
            case RGUI_DOCK_LEFT:
            case RGUI_DOCK_RIGHT:
                status = resolve_size(child->frame.width, child->min_width, child->max_width,
                                       remaining.width, &primary_size);
                if (status != RGUI_STATUS_OK) return status;
                status = resolve_size(0.0, child->min_height, child->max_height,
                                      remaining.height, &cross_size);
                if (status != RGUI_STATUS_OK) return status;
                frame.width = primary_size;
                frame.height = cross_size;
                if (child->dock_edge == RGUI_DOCK_RIGHT) frame.x = remaining.x + remaining.width - primary_size;
                remaining.width -= primary_size;
                if (child->dock_edge == RGUI_DOCK_LEFT) remaining.x += primary_size;
                break;
            case RGUI_DOCK_TOP:
            case RGUI_DOCK_BOTTOM:
                status = resolve_size(child->frame.height, child->min_height, child->max_height,
                                       remaining.height, &primary_size);
                if (status != RGUI_STATUS_OK) return status;
                status = resolve_size(0.0, child->min_width, child->max_width,
                                      remaining.width, &cross_size);
                if (status != RGUI_STATUS_OK) return status;
                frame.height = primary_size;
                frame.width = cross_size;
                if (child->dock_edge == RGUI_DOCK_BOTTOM) frame.y = remaining.y + remaining.height - primary_size;
                remaining.height -= primary_size;
                if (child->dock_edge == RGUI_DOCK_TOP) remaining.y += primary_size;
                break;
            case RGUI_DOCK_FILL:
                status = resolve_size(0.0, child->min_width, child->max_width,
                                      remaining.width, &frame.width);
                if (status != RGUI_STATUS_OK) return status;
                status = resolve_size(0.0, child->min_height, child->max_height,
                                      remaining.height, &frame.height);
                if (status != RGUI_STATUS_OK) return status;
                break;
            default:
                return RGUI_STATUS_INVALID_LAYOUT;
        }
        items[index].id = child->id;
        items[index].frame = frame;
        if (index + 1u < child_count && child->dock_edge != RGUI_DOCK_FILL) {
            /* The gap belongs to the remaining client area, not to the docked child. */
            if (child->dock_edge == RGUI_DOCK_LEFT || child->dock_edge == RGUI_DOCK_RIGHT) {
                if (remaining.width < parent->gap) return RGUI_STATUS_LAYOUT_OVERFLOW;
                if (child->dock_edge == RGUI_DOCK_LEFT) remaining.x += parent->gap;
                remaining.width -= parent->gap;
            } else {
                if (remaining.height < parent->gap) return RGUI_STATUS_LAYOUT_OVERFLOW;
                if (child->dock_edge == RGUI_DOCK_TOP) remaining.y += parent->gap;
                remaining.height -= parent->gap;
            }
        }
    }
    return RGUI_STATUS_OK;
}

RguiStatus rgui_layout_children(const RguiDocument *document, uint32_t parent_id,
                                const RguiRect *available, RguiLayoutItem *items,
                                size_t item_capacity, size_t *items_written) {
    size_t parent_index;
    size_t children[RGUI_MAX_NODES];
    size_t child_count = 0u;
    size_t index;
    const RguiNode *parent;
    const RguiComponentDescriptor *parent_descriptor;
    RguiStatus status;
    if (document == NULL || available == NULL || items_written == NULL ||
        !valid_frame(available) || parent_id == 0u) {
        return RGUI_STATUS_INVALID_ARGUMENT;
    }
    status = rgui_document_validate(document);
    if (status != RGUI_STATUS_OK) return status;
    parent_index = find_node_index(document, parent_id);
    if (parent_index == RGUI_MAX_NODES) return RGUI_STATUS_MISSING_PARENT;
    parent = &document->nodes[parent_index];
    parent_descriptor = rgui_component_find(parent->kind);
    if (parent_descriptor == NULL || (parent_descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) {
        return RGUI_STATUS_INVALID_PARENT;
    }
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].parent_id == parent_id) children[child_count++] = index;
    }
    if (child_count > item_capacity || (child_count > 0u && items == NULL)) {
        return RGUI_STATUS_CAPACITY;
    }
    if (child_count == 0u) {
        *items_written = 0u;
        return RGUI_STATUS_OK;
    }

    switch (parent->child_layout) {
        case RGUI_LAYOUT_ABSOLUTE:
            status = layout_absolute(document, parent, available, children, child_count, items);
            break;
        case RGUI_LAYOUT_HORIZONTAL:
            status = layout_flex(document, parent, available, children, child_count, 1, items);
            break;
        case RGUI_LAYOUT_VERTICAL:
            status = layout_flex(document, parent, available, children, child_count, 0, items);
            break;
        case RGUI_LAYOUT_GRID:
            status = layout_grid(document, parent, available, children, child_count, 0, items);
            break;
        case RGUI_LAYOUT_FLOW:
            status = layout_grid(document, parent, available, children, child_count, 1, items);
            break;
        case RGUI_LAYOUT_DOCK:
            status = layout_dock(document, parent, available, children, child_count, items);
            break;
        default:
            status = RGUI_STATUS_INVALID_LAYOUT;
            break;
    }
    if (status == RGUI_STATUS_OK) *items_written = child_count;
    return status;
}

const char *rgui_status_name(RguiStatus status) {
    static const char *const names[] = {
        "ok",
        "invalid_argument",
        "capacity",
        "duplicate_id",
        "unknown_component",
        "missing_parent",
        "invalid_parent",
        "invalid_root",
        "invalid_geometry",
        "invalid_layout",
        "layout_overflow",
        "capability_required",
        "confirmation_required"
    };
    if ((int)status < 0 || (size_t)status >= sizeof(names) / sizeof(names[0])) {
        return "unknown_status";
    }
    return names[(size_t)status];
}
