#include "reaper/web_render_plan.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static ReaperWebDocument make_document(ReaperWebNode *nodes, size_t node_count) {
    ReaperWebDocument document;
    document.nodes = nodes;
    document.node_count = node_count;
    return document;
}

static void test_builds_deterministic_semantic_plan(void) {
    static const char heading_text[] = "<script>is text, not markup</script>";
    static const char button_name[] = "Run action";
    ReaperWebProperty button_properties[] = {
        {.key = REAPER_WEB_PROPERTY_ACCESSIBLE_NAME, .value_kind = REAPER_WEB_VALUE_TEXT,
         .value.text = {button_name, sizeof(button_name) - 1u}},
        {.key = REAPER_WEB_PROPERTY_DISABLED, .value_kind = REAPER_WEB_VALUE_BOOLEAN,
         .value.boolean = 0u}
    };
    ReaperWebStyle button_styles[] = {
        {.key = REAPER_WEB_STYLE_SURFACE, .value_kind = REAPER_WEB_STYLE_TOKEN,
         .value.token = REAPER_WEB_TOKEN_SURFACE_ACTION_PRIMARY},
        {.key = REAPER_WEB_STYLE_PADDING, .value_kind = REAPER_WEB_STYLE_NUMBER,
         .value.number = 12.0}
    };
    ReaperWebHandler button_handlers[] = {
        {.event_kind = REAPER_WEB_EVENT_CLICK, .handler_id = 41u}
    };
    ReaperWebNode nodes[] = {
        {.node_id = 1u, .parent_id = 0u, .depth = 0u, .role = REAPER_WEB_ROLE_SCREEN,
         .source_file_id = 7u, .source_start = 0u, .source_end = 80u},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_HEADING,
         .text = {heading_text, sizeof(heading_text) - 1u},
         .source_file_id = 7u, .source_start = 12u, .source_end = 41u},
        {.node_id = 3u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_BUTTON,
         .properties = button_properties, .property_count = 2u,
         .styles = button_styles, .style_count = 2u,
         .handlers = button_handlers, .handler_count = 1u,
         .source_file_id = 7u, .source_start = 42u, .source_end = 80u}
    };
    ReaperWebInstruction output[16];
    uint32_t scratch[7];
    ReaperWebRenderPlan plan = {0u, 0u};
    ReaperWebPlanDiagnostic diagnostic = {REAPER_WEB_PLAN_INVALID_ARGUMENT, 99u, 99u};
    ReaperWebDocument document = make_document(nodes, 3u);

    assert(reaper_web_plan_build(&document, output, 16u, scratch, 7u, &plan, &diagnostic) == REAPER_WEB_PLAN_OK);
    assert(plan.abi_version == REAPER_WEB_RENDER_PLAN_ABI_VERSION);
    assert(plan.instruction_count == 11u);
    assert(diagnostic.status == REAPER_WEB_PLAN_OK);
    assert(output[0].opcode == REAPER_WEB_OP_CREATE_NODE && output[0].node_id == 1u);
    assert(output[1].opcode == REAPER_WEB_OP_CREATE_NODE && output[1].node_id == 2u);
    assert(output[2].opcode == REAPER_WEB_OP_SET_TEXT);
    assert(output[2].text_length == sizeof(heading_text) - 1u);
    assert(memcmp(output[2].text, heading_text, output[2].text_length) == 0);
    assert(output[3].opcode == REAPER_WEB_OP_APPEND_CHILD);
    assert(output[3].node_id == 1u && output[3].related_node_id == 2u);
    assert(output[5].opcode == REAPER_WEB_OP_SET_PROPERTY);
    assert(output[6].key == REAPER_WEB_PROPERTY_DISABLED && output[6].integer == 0);
    assert(output[7].opcode == REAPER_WEB_OP_SET_STYLE);
    assert(output[7].integer == REAPER_WEB_TOKEN_SURFACE_ACTION_PRIMARY);
    assert(output[9].opcode == REAPER_WEB_OP_BIND_EVENT && output[9].handler_id == 41u);
    assert(output[10].opcode == REAPER_WEB_OP_APPEND_CHILD);
}

static void test_rejects_duplicate_ids_and_invalid_parent_order(void) {
    ReaperWebNode nodes[] = {
        {.node_id = 1u, .depth = 0u, .role = REAPER_WEB_ROLE_SCREEN},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_STACK},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_TEXT,
         .text = {"x", 1u}}
    };
    ReaperWebInstruction output[16];
    uint32_t scratch[7];
    ReaperWebRenderPlan plan;
    ReaperWebDocument document = make_document(nodes, 3u);
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 7u, &plan, NULL) == REAPER_WEB_PLAN_DUPLICATE_NODE_ID);

    nodes[2].node_id = 3u;
    nodes[2].parent_id = 99u;
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 7u, &plan, NULL) == REAPER_WEB_PLAN_INVALID_TREE);
}

static void test_rejects_unsafe_urls_duplicate_keys_and_raw_style_keys(void) {
    static const char bad_url[] = "javascript:alert(1)";
    static const char safe_url[] = "https://example.com/docs";
    ReaperWebProperty properties[2] = {
        {.key = REAPER_WEB_PROPERTY_URL, .value_kind = REAPER_WEB_VALUE_TEXT,
         .value.text = {bad_url, sizeof(bad_url) - 1u}}
    };
    ReaperWebStyle styles[] = {
        {.key = REAPER_WEB_STYLE_SURFACE, .value_kind = REAPER_WEB_STYLE_TOKEN,
         .value.token = REAPER_WEB_TOKEN_SURFACE_PANEL}
    };
    ReaperWebNode nodes[] = {
        {.node_id = 1u, .depth = 0u, .role = REAPER_WEB_ROLE_SCREEN},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_LINK,
         .properties = properties, .property_count = 1u}
    };
    ReaperWebInstruction output[16];
    uint32_t scratch[5];
    ReaperWebRenderPlan plan;
    ReaperWebDocument document = make_document(nodes, 2u);
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_UNSAFE_URL);

    properties[0].value.text.data = safe_url;
    properties[0].value.text.length = sizeof(safe_url) - 1u;
    properties[0].key = REAPER_WEB_PROPERTY_URL;
    nodes[1].role = REAPER_WEB_ROLE_BUTTON;
    nodes[1].styles = styles;
    nodes[1].style_count = 1u;
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_OK);

    properties[1] = properties[0];
    nodes[1].property_count = 2u;
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_DUPLICATE_PROPERTY);

    nodes[1].property_count = 0u;
    styles[0].key = UINT16_C(999);
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_INVALID_STYLE);
}

static void test_failure_is_atomic_and_reports_capacity(void) {
    static const char title[] = "Welcome";
    ReaperWebNode nodes[] = {
        {.node_id = 1u, .depth = 0u, .role = REAPER_WEB_ROLE_SCREEN},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_TEXT,
         .text = {title, sizeof(title) - 1u}}
    };
    ReaperWebInstruction output[3];
    uint32_t scratch[5];
    ReaperWebRenderPlan plan = {99u, 99u};
    ReaperWebDocument document = make_document(nodes, 2u);
    memset(output, 0xa5, sizeof(output));

    assert(reaper_web_plan_build(&document, output, 3u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_OUTPUT_TOO_SMALL);
    assert(plan.abi_version == 0u && plan.instruction_count == 0u);
    for (size_t index = 0u; index < sizeof(output); ++index) {
        assert(((const unsigned char *)output)[index] == 0xa5u);
    }
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 4u, &plan, NULL) == REAPER_WEB_PLAN_SCRATCH_TOO_SMALL);
}

static void test_rejects_invalid_utf8_non_finite_and_missing_handlers(void) {
    static const char invalid_utf8[] = {(char)0xc0, (char)0xaf};
    ReaperWebHandler handlers[] = {{.event_kind = REAPER_WEB_EVENT_CLICK, .handler_id = 0u}};
    ReaperWebStyle invalid_styles[] = {{.key = REAPER_WEB_STYLE_OPACITY,
        .value_kind = REAPER_WEB_STYLE_NUMBER, .value.number = NAN}};
    ReaperWebNode nodes[] = {
        {.node_id = 1u, .depth = 0u, .role = REAPER_WEB_ROLE_SCREEN},
        {.node_id = 2u, .parent_id = 1u, .depth = 1u, .role = REAPER_WEB_ROLE_TEXT,
         .text = {invalid_utf8, sizeof(invalid_utf8)}}
    };
    ReaperWebInstruction output[16];
    uint32_t scratch[5];
    ReaperWebRenderPlan plan;
    ReaperWebDocument document = make_document(nodes, 2u);
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_INVALID_TEXT);

    nodes[1].role = REAPER_WEB_ROLE_BUTTON;
    nodes[1].text.data = NULL;
    nodes[1].text.length = 0u;
    nodes[1].handlers = handlers;
    nodes[1].handler_count = 1u;
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_INVALID_EVENT);

    handlers[0].handler_id = 9u;
    nodes[1].handlers = NULL;
    nodes[1].handler_count = 0u;
    nodes[1].styles = invalid_styles;
    nodes[1].style_count = 1u;
    assert(reaper_web_plan_build(&document, output, 16u, scratch, 5u, &plan, NULL) == REAPER_WEB_PLAN_INVALID_STYLE);
}

static void test_depth_and_document_limits(void) {
    ReaperWebNode nodes[REAPER_WEB_PLAN_MAX_DEPTH + 1u];
    ReaperWebInstruction output[8];
    uint32_t scratch[2u * (REAPER_WEB_PLAN_MAX_DEPTH + 1u) + 1u];
    ReaperWebRenderPlan plan;
    ReaperWebDocument document;

    memset(nodes, 0, sizeof(nodes));
    nodes[0].node_id = 1u;
    nodes[0].role = REAPER_WEB_ROLE_SCREEN;
    for (size_t index = 1u; index < REAPER_WEB_PLAN_MAX_DEPTH + 1u; ++index) {
        nodes[index].node_id = (uint32_t)(index + 1u);
        nodes[index].parent_id = (uint32_t)index;
        nodes[index].depth = (uint16_t)index;
        nodes[index].role = REAPER_WEB_ROLE_STACK;
    }
    document = make_document(nodes, REAPER_WEB_PLAN_MAX_DEPTH + 1u);
    assert(reaper_web_plan_build(&document, output, 8u,
                                 scratch, sizeof(scratch) / sizeof(scratch[0]), &plan, NULL) ==
           REAPER_WEB_PLAN_DEPTH_LIMIT);
    document.node_count = REAPER_WEB_PLAN_MAX_NODES + 1u;
    assert(reaper_web_plan_build(&document, output, 8u,
                                 scratch, sizeof(scratch) / sizeof(scratch[0]), &plan, NULL) ==
           REAPER_WEB_PLAN_NODE_LIMIT);
}

int main(void) {
    test_builds_deterministic_semantic_plan();
    test_rejects_duplicate_ids_and_invalid_parent_order();
    test_rejects_unsafe_urls_duplicate_keys_and_raw_style_keys();
    test_failure_is_atomic_and_reports_capacity();
    test_rejects_invalid_utf8_non_finite_and_missing_handlers();
    test_depth_and_document_limits();
    puts("Reaper web render-plan tests passed.");
    return 0;
}
