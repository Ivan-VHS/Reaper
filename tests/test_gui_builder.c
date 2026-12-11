#include "reaper/gui_builder.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void add_child(RguiDocument *document, uint32_t id, uint32_t parent_id,
                      RguiComponentKind kind, double width, double height) {
    RguiNode node;
    assert(rgui_node_init(&node, id, parent_id, kind) == RGUI_STATUS_OK);
    node.frame.width = width;
    node.frame.height = height;
    assert(rgui_document_add(document, &node) == RGUI_STATUS_OK);
}

static void test_catalogue_and_templates(void) {
    const RguiComponentDescriptor *descriptor = NULL;
    size_t index;
    assert(rgui_component_catalog_count() >= 100u);
    assert(rgui_template_catalog_count() == (size_t)RGUI_TEMPLATE_COUNT);
    assert(rgui_component_find_name("file_grid", &descriptor) == RGUI_STATUS_OK);
    assert(descriptor != NULL && descriptor->kind == RGUI_COMPONENT_FILE_GRID);
    assert(rgui_component_find_name("missing_component", &descriptor) == RGUI_STATUS_UNKNOWN_COMPONENT);
    assert(rgui_component_catalog_at(rgui_component_catalog_count()) == NULL);
    for (index = 0u; index < rgui_component_catalog_count(); ++index) {
        const RguiComponentDescriptor *item = rgui_component_catalog_at(index);
        assert(item != NULL && item->name != NULL && item->name[0] != '\0');
        assert(item->kind > 0 && item->kind < RGUI_COMPONENT_COUNT);
    }
    assert(strcmp(rgui_template_catalog_at(RGUI_TEMPLATE_FILE_MANAGER)->name, "file-manager") == 0);
}

static void test_capabilities(void) {
    uint32_t missing = 0u;
    assert(rgui_component_authorize(RGUI_COMPONENT_FILE_GRID, 0u, 0, &missing) ==
           RGUI_STATUS_CAPABILITY_REQUIRED);
    assert(missing == RGUI_CAP_FILESYSTEM);
    assert(rgui_component_authorize(RGUI_COMPONENT_FIREWALL_RULES,
                                    RGUI_CAP_SECURITY | RGUI_CAP_NETWORK, 0, &missing) ==
           RGUI_STATUS_CONFIRMATION_REQUIRED);
    assert(missing == 0u);
    assert(rgui_component_authorize(RGUI_COMPONENT_FIREWALL_RULES,
                                    RGUI_CAP_SECURITY | RGUI_CAP_NETWORK, 1, &missing) ==
           RGUI_STATUS_OK);
    assert(rgui_component_authorize(RGUI_COMPONENT_BUTTON, 0u, 2, &missing) ==
           RGUI_STATUS_INVALID_ARGUMENT);
}

static void test_document_validation(void) {
    RguiDocument document;
    RguiNode node;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 900.0, 600.0) ==
           RGUI_STATUS_OK);
    assert(rgui_document_validate(&document) == RGUI_STATUS_OK);

    assert(rgui_node_init(&node, 2u, 1u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.child_layout = RGUI_LAYOUT_VERTICAL;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_DUPLICATE_ID);

    assert(rgui_node_init(&node, 3u, 99u, RGUI_COMPONENT_BUTTON) == RGUI_STATUS_OK);
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_MISSING_PARENT);

    assert(rgui_node_init(&node, 4u, 1u, RGUI_COMPONENT_BUTTON) == RGUI_STATUS_OK);
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);
    assert(rgui_node_init(&node, 5u, 4u, RGUI_COMPONENT_LABEL) == RGUI_STATUS_OK);
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_INVALID_PARENT);

    document.nodes[1].parent_id = 4u;
    document.nodes[2].parent_id = 2u;
    assert(rgui_document_validate(&document) == RGUI_STATUS_INVALID_PARENT);
}

static void test_horizontal_layout(void) {
    RguiDocument document;
    RguiLayoutItem items[4];
    RguiRect viewport = {0.0, 0.0, 800.0, 480.0};
    size_t written = 0u;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 800.0, 480.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_HORIZONTAL;
    document.nodes[0].gap = 10.0;
    add_child(&document, 2u, 1u, RGUI_COMPONENT_PANEL, 200.0, 0.0);
    add_child(&document, 3u, 1u, RGUI_COMPONENT_PANEL, 0.0, 0.0);
    assert(rgui_layout_children(&document, 1u, &viewport, items, 4u, &written) == RGUI_STATUS_OK);
    assert(written == 2u);
    assert(items[0].frame.x == 0.0 && items[0].frame.width == 200.0);
    assert(items[1].frame.x == 210.0 && items[1].frame.width == 590.0);
    assert(items[0].frame.height == 480.0);
}

static void test_grid_layout(void) {
    RguiDocument document;
    RguiLayoutItem items[8];
    RguiRect viewport = {10.0, 20.0, 410.0, 320.0};
    size_t written = 0u;
    size_t index;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 410.0, 320.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_GRID;
    document.nodes[0].grid_columns = 2u;
    document.nodes[0].gap = 10.0;
    for (index = 0u; index < 5u; ++index) {
        add_child(&document, (uint32_t)(index + 2u), 1u, RGUI_COMPONENT_CARD, 0.0, 0.0);
    }
    assert(rgui_layout_children(&document, 1u, &viewport, items, 8u, &written) == RGUI_STATUS_OK);
    assert(written == 5u);
    assert(items[0].frame.x == 10.0 && items[0].frame.y == 20.0);
    assert(items[1].frame.x > items[0].frame.x);
    assert(items[4].frame.y > items[2].frame.y);
}

static void test_vertical_and_flow_layout(void) {
    RguiDocument document;
    RguiLayoutItem items[8];
    RguiRect viewport = {0.0, 0.0, 400.0, 500.0};
    size_t written = 0u;
    size_t index;

    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 400.0, 500.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_VERTICAL;
    document.nodes[0].gap = 8.0;
    add_child(&document, 2u, 1u, RGUI_COMPONENT_PANEL, 0.0, 100.0);
    add_child(&document, 3u, 1u, RGUI_COMPONENT_PANEL, 0.0, 0.0);
    assert(rgui_layout_children(&document, 1u, &viewport, items, 8u, &written) == RGUI_STATUS_OK);
    assert(written == 2u);
    assert(items[0].frame.height == 100.0);
    assert(items[0].frame.width == 400.0);
    assert(items[1].frame.y == 108.0 && items[1].frame.height == 392.0);

    assert(rgui_document_init(&document, 10u, RGUI_COMPONENT_APPLICATION_WINDOW, 330.0, 300.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_FLOW;
    document.nodes[0].gap = 10.0;
    for (index = 0u; index < 4u; ++index) {
        RguiNode node;
        assert(rgui_node_init(&node, (uint32_t)(11u + index), 10u, RGUI_COMPONENT_CARD) ==
               RGUI_STATUS_OK);
        node.frame.width = 0.0;
        node.frame.height = 0.0;
        node.min_width = 100.0;
        assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);
    }
    viewport.width = 90.0;
    viewport.height = 40.0;
    assert(rgui_layout_children(&document, 10u, &viewport, items, 8u, &written) ==
           RGUI_STATUS_LAYOUT_OVERFLOW);
    viewport.width = 330.0;
    viewport.height = 300.0;
    assert(rgui_layout_children(&document, 10u, &viewport, items, 8u, &written) == RGUI_STATUS_OK);
    assert(written == 4u);
    assert(items[1].frame.x > items[0].frame.x);
    assert(items[2].frame.y > items[0].frame.y);
}

static void test_dock_layout(void) {
    RguiDocument document;
    RguiNode node;
    RguiLayoutItem items[4];
    RguiRect viewport = {0.0, 0.0, 800.0, 600.0};
    size_t written = 0u;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 800.0, 600.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_DOCK;
    document.nodes[0].gap = 10.0;

    assert(rgui_node_init(&node, 2u, 1u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.dock_edge = RGUI_DOCK_LEFT;
    node.frame.width = 100.0;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);

    assert(rgui_node_init(&node, 3u, 1u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.dock_edge = RGUI_DOCK_TOP;
    node.frame.height = 50.0;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);

    assert(rgui_node_init(&node, 4u, 1u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.dock_edge = RGUI_DOCK_FILL;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);

    assert(rgui_layout_children(&document, 1u, &viewport, items, 4u, &written) == RGUI_STATUS_OK);
    assert(written == 3u);
    assert(items[0].frame.width == 100.0);
    assert(items[1].frame.height == 50.0);
    assert(items[2].frame.x == 110.0 && items[2].frame.y == 60.0);
    assert(items[2].frame.width == 690.0 && items[2].frame.height == 540.0);
}

static void test_absolute_and_dock_constraints(void) {
    RguiDocument document;
    RguiNode node;
    RguiLayoutItem items[4];
    RguiRect viewport = {0.0, 0.0, 400.0, 300.0};
    size_t written = 0u;

    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 400.0, 300.0) ==
           RGUI_STATUS_OK);
    add_child(&document, 2u, 1u, RGUI_COMPONENT_BUTTON, 60.0, 24.0);
    document.nodes[1].min_width = 80.0;
    assert(rgui_layout_children(&document, 1u, &viewport, items, 4u, &written) ==
           RGUI_STATUS_INVALID_GEOMETRY);

    assert(rgui_document_init(&document, 10u, RGUI_COMPONENT_APPLICATION_WINDOW, 400.0, 300.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_DOCK;
    document.nodes[0].gap = 10.0;

    assert(rgui_node_init(&node, 11u, 10u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.dock_edge = RGUI_DOCK_LEFT;
    node.frame.width = 100.0;
    node.max_height = 100.0;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);

    assert(rgui_node_init(&node, 12u, 10u, RGUI_COMPONENT_PANEL) == RGUI_STATUS_OK);
    node.dock_edge = RGUI_DOCK_FILL;
    node.max_width = 120.0;
    assert(rgui_document_add(&document, &node) == RGUI_STATUS_OK);

    assert(rgui_layout_children(&document, 10u, &viewport, items, 4u, &written) == RGUI_STATUS_OK);
    assert(written == 2u);
    assert(items[0].frame.width == 100.0 && items[0].frame.height == 100.0);
    assert(items[1].frame.x == 110.0);
    assert(items[1].frame.width == 120.0 && items[1].frame.height == 300.0);
}

static void test_layout_failures(void) {
    RguiDocument document;
    RguiLayoutItem item;
    RguiRect viewport = {0.0, 0.0, 100.0, 60.0};
    size_t written = 77u;
    assert(rgui_document_init(&document, 1u, RGUI_COMPONENT_APPLICATION_WINDOW, 100.0, 60.0) ==
           RGUI_STATUS_OK);
    document.nodes[0].child_layout = RGUI_LAYOUT_HORIZONTAL;
    add_child(&document, 2u, 1u, RGUI_COMPONENT_PANEL, 90.0, 0.0);
    add_child(&document, 3u, 1u, RGUI_COMPONENT_PANEL, 90.0, 0.0);
    assert(rgui_layout_children(&document, 1u, &viewport, &item, 1u, &written) ==
           RGUI_STATUS_CAPACITY);
    assert(written == 77u);
    assert(rgui_layout_children(&document, 1u, &viewport, &item, 2u, &written) ==
           RGUI_STATUS_LAYOUT_OVERFLOW);
    assert(written == 77u);
}

int main(void) {
    test_catalogue_and_templates();
    test_capabilities();
    test_document_validation();
    test_horizontal_layout();
    test_grid_layout();
    test_vertical_and_flow_layout();
    test_dock_layout();
    test_absolute_and_dock_constraints();
    test_layout_failures();
    puts("Reaper GUI Builder tests passed.");
    return 0;
}
