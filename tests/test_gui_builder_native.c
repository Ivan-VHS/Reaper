#include "reaper/gui_builder_native.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    RguiNativeEvent next_event;
    int event_ready;
    int create_count;
    int destroy_count;
    int begin_count;
    int draw_count;
    int present_count;
    int dispatch_count;
    int fail_draw;
    uint32_t last_node_id;
    RguiRect last_frame;
    uint32_t last_draw_node;
    char last_action[64];
    char last_message[256];
} FakeHost;

static int fake_create(void *context, const char *title, double width,
                       double height, void **surface) {
    FakeHost *fake = (FakeHost *)context;
    assert(title != NULL && title[0] != '\0');
    assert(width > 0.0 && height > 0.0);
    ++fake->create_count;
    *surface = context;
    return 0;
}

static void fake_destroy(void *context, void *surface) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    ++fake->destroy_count;
}

static int fake_begin(void *context, void *surface, const RguiNativeThemeV1 *theme) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    assert(theme->abi_version == RGUI_NATIVE_HOST_ABI_V1);
    ++fake->begin_count;
    return 0;
}

static int fake_draw(void *context, void *surface,
                     const RguiNativeDrawCommand *command,
                     const RguiNativeThemeV1 *theme) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    assert(command->struct_size == sizeof(*command));
    assert(command->abi_version == RGUI_NATIVE_HOST_ABI_V1);
    assert(command->caption != NULL);
    assert(theme->surface != 0u);
    ++fake->draw_count;
    if (command->node_id == 2u && strcmp(command->caption, "Launch") == 0) {
        assert(strcmp(command->action_name, "show-message") == 0);
    }
    if (command->node_id == 3u) {
        fake->last_frame = command->frame;
        fake->last_draw_node = command->node_id;
    }
    return fake->fail_draw ? -1 : 0;
}

static int fake_present(void *context, void *surface) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    ++fake->present_count;
    return 0;
}

static int fake_poll(void *context, void *surface, RguiNativeEvent *event) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    if (!fake->event_ready) return 0;
    *event = fake->next_event;
    fake->event_ready = 0;
    return 1;
}

static int fake_dispatch(void *context, void *surface, uint32_t node_id,
                         const char *action_name, const char *message) {
    FakeHost *fake = (FakeHost *)context;
    assert(surface == context);
    ++fake->dispatch_count;
    fake->last_node_id = node_id;
    (void)snprintf(fake->last_action, sizeof(fake->last_action), "%s", action_name);
    (void)snprintf(fake->last_message, sizeof(fake->last_message), "%s", message);
    return 0;
}

static RguiNativeThemeV1 make_theme(void) {
    RguiNativeThemeV1 theme = {0};
    theme.struct_size = (uint32_t)sizeof(theme);
    theme.abi_version = RGUI_NATIVE_HOST_ABI_V1;
    theme.canvas = 0x111820u;
    theme.surface = 0x1b2732u;
    theme.text = 0xf3f5f7u;
    theme.muted = 0xaab6c2u;
    theme.accent = 0xb9e46du;
    theme.border = 0x344453u;
    theme.button_text = 0x182012u;
    return theme;
}

static RguiNativeHostV1 make_host(FakeHost *fake) {
    RguiNativeHostV1 host = {0};
    host.struct_size = (uint32_t)sizeof(host);
    host.abi_version = RGUI_NATIVE_HOST_ABI_V1;
    host.granted_capabilities = RGUI_CAP_DISPLAY;
    host.context = fake;
    host.create_surface = fake_create;
    host.destroy_surface = fake_destroy;
    host.begin_frame = fake_begin;
    host.draw_component = fake_draw;
    host.present = fake_present;
    host.poll_event = fake_poll;
    host.dispatch_action = fake_dispatch;
    return host;
}

static void make_document(RguiDocument *document) {
    RguiNode button;
    assert(rgui_document_init(document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW,
                              640.0, 480.0) == RGUI_STATUS_OK);
    assert(rgui_node_init(&button, 2u, 1u, RGUI_COMPONENT_BUTTON) == RGUI_STATUS_OK);
    button.frame = (RguiRect){24.0, 32.0, 180.0, 44.0};
    (void)snprintf(button.text, sizeof(button.text), "Launch");
    (void)snprintf(button.on_click, sizeof(button.on_click), "show-message");
    (void)snprintf(button.event_message, sizeof(button.event_message), "RGUI action reached the host");
    assert(rgui_document_add(document, &button) == RGUI_STATUS_OK);
}

static void test_host_render_and_release(void) {
    FakeHost fake = {0};
    RguiNativeHostV1 host = make_host(&fake);
    RguiNativeThemeV1 theme = make_theme();
    RguiDocument document;
    void *surface = NULL;

    make_document(&document);
    assert(rgui_native_host_validate(&host) == RGUI_NATIVE_STATUS_OK);
    assert(rgui_native_theme_validate(&theme) == RGUI_NATIVE_STATUS_OK);
    assert(rgui_native_open_surface(&host, "RGUI test", &document, &surface) == RGUI_NATIVE_STATUS_OK);
    assert(surface == &fake && fake.create_count == 1);
    assert(rgui_native_render_document(&host, surface, &document, &theme) == RGUI_NATIVE_STATUS_OK);
    assert(fake.begin_count == 1 && fake.draw_count == 2 && fake.present_count == 1);
    rgui_native_close_surface(&host, surface);
    assert(fake.destroy_count == 1);
}

static void test_host_render_uses_resolved_layout(void) {
    FakeHost fake = {0};
    RguiNativeHostV1 host = make_host(&fake);
    RguiNativeThemeV1 theme = make_theme();
    RguiDocument document;
    RguiNode first;
    RguiNode second;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW,
                              800.0, 400.0) == RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_HORIZONTAL;
    document.nodes[0].gap = 10.0;

    assert(rgui_node_init(&first, 2u, 1u, RGUI_COMPONENT_BUTTON) == RGUI_STATUS_OK);
    first.frame.width = 100.0;
    first.frame.height = 40.0;
    (void)snprintf(first.text, sizeof(first.text), "First");
    assert(rgui_document_add(&document, &first) == RGUI_STATUS_OK);

    assert(rgui_node_init(&second, 3u, 1u, RGUI_COMPONENT_BUTTON) == RGUI_STATUS_OK);
    second.frame.width = 0.0;
    second.frame.height = 40.0;
    (void)snprintf(second.text, sizeof(second.text), "Second");
    assert(rgui_document_add(&document, &second) == RGUI_STATUS_OK);

    assert(rgui_native_render_document(&host, &fake, &document, &theme) == RGUI_NATIVE_STATUS_OK);
    assert(fake.draw_count == 3);
    assert(fake.last_draw_node == 3u);
    assert(fake.last_frame.x == 110.0);
    assert(fake.last_frame.width == 690.0);
}

static void test_capability_and_abi_failures(void) {
    FakeHost fake = {0};
    RguiNativeHostV1 host = make_host(&fake);
    RguiNativeThemeV1 theme = make_theme();
    RguiDocument document;
    void *surface = NULL;

    make_document(&document);
    host.granted_capabilities = 0u;
    assert(rgui_native_host_validate(&host) == RGUI_NATIVE_STATUS_ACCESS_DENIED);
    assert(rgui_native_open_surface(&host, "Denied", &document, &surface) ==
           RGUI_NATIVE_STATUS_ACCESS_DENIED);
    host = make_host(&fake);
    host.abi_version = 2u;
    assert(rgui_native_host_validate(&host) == RGUI_NATIVE_STATUS_UNSUPPORTED_ABI);
    host = make_host(&fake);
    theme.reserved = 1u;
    assert(rgui_native_theme_validate(&theme) == RGUI_NATIVE_STATUS_UNSUPPORTED_ABI);
    theme = make_theme();
    theme.canvas = 0xff000000u;
    assert(rgui_native_theme_validate(&theme) == RGUI_NATIVE_STATUS_INVALID_ARGUMENT);
}

static void test_event_dispatch_and_denial(void) {
    FakeHost fake = {0};
    RguiNativeHostV1 host = make_host(&fake);
    RguiNativeEvent event = {0};
    RguiDocument document;

    make_document(&document);
    event.struct_size = (uint32_t)sizeof(event);
    event.abi_version = RGUI_NATIVE_HOST_ABI_V1;
    event.kind = RGUI_NATIVE_EVENT_ACTIVATE;
    event.target_id = 2u;
    (void)snprintf(event.text, sizeof(event.text), "left-click");
    fake.next_event = event;
    fake.event_ready = 1;
    assert(rgui_native_pump_event(&host, &fake, &document, &event) == RGUI_NATIVE_STATUS_OK);
    assert(fake.dispatch_count == 1 && fake.last_node_id == 2u);
    assert(strcmp(fake.last_action, "show-message") == 0);
    assert(strcmp(fake.last_message, "RGUI action reached the host") == 0);

    event.target_id = 1u;
    fake.next_event = event;
    fake.event_ready = 1;
    assert(rgui_native_pump_event(&host, &fake, &document, &event) ==
           RGUI_NATIVE_STATUS_ACTION_DENIED);

    event.target_id = 999u;
    fake.next_event = event;
    fake.event_ready = 1;
    assert(rgui_native_pump_event(&host, &fake, &document, &event) ==
           RGUI_NATIVE_STATUS_INVALID_EVENT);

    assert(rgui_native_pump_event(&host, &fake, &document, &event) ==
           RGUI_NATIVE_STATUS_NO_EVENT);
}

static void test_invalid_host_callback_contract(void) {
    FakeHost fake = {0};
    RguiNativeHostV1 host = make_host(&fake);
    host.poll_event = NULL;
    assert(rgui_native_host_validate(&host) == RGUI_NATIVE_STATUS_INVALID_ARGUMENT);
    host = make_host(&fake);
    host.dispatch_action = NULL;
    assert(rgui_native_host_validate(&host) == RGUI_NATIVE_STATUS_INVALID_ARGUMENT);
}

int main(void) {
    test_host_render_and_release();
    test_host_render_uses_resolved_layout();
    test_capability_and_abi_failures();
    test_event_dispatch_and_denial();
    test_invalid_host_callback_contract();
    puts("Reaper GUI Builder native host tests passed.");
    return 0;
}
