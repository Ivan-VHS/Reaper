#include "reaper/web_wasm.h"
#include "reaper/web_render_plan.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const uint32_t layout_info[REAPER_WEB_WASM_LAYOUT_ENTRY_COUNT] = {
    REAPER_WEB_WASM_ABI_VERSION,
    (uint32_t)sizeof(ReaperWebDocument),
    (uint32_t)sizeof(ReaperWebNode),
    (uint32_t)sizeof(ReaperWebString),
    (uint32_t)sizeof(ReaperWebProperty),
    (uint32_t)sizeof(ReaperWebStyle),
    (uint32_t)sizeof(ReaperWebHandler),
    (uint32_t)sizeof(ReaperWebInstruction),
    (uint32_t)sizeof(ReaperWebRenderPlan),
    (uint32_t)sizeof(ReaperWebPlanDiagnostic),
    (uint32_t)offsetof(ReaperWebDocument, nodes),
    (uint32_t)offsetof(ReaperWebDocument, node_count),
    (uint32_t)offsetof(ReaperWebNode, node_id),
    (uint32_t)offsetof(ReaperWebNode, parent_id),
    (uint32_t)offsetof(ReaperWebNode, depth),
    (uint32_t)offsetof(ReaperWebNode, role),
    (uint32_t)offsetof(ReaperWebNode, text),
    (uint32_t)offsetof(ReaperWebNode, properties),
    (uint32_t)offsetof(ReaperWebNode, property_count),
    (uint32_t)offsetof(ReaperWebNode, styles),
    (uint32_t)offsetof(ReaperWebNode, style_count),
    (uint32_t)offsetof(ReaperWebNode, handlers),
    (uint32_t)offsetof(ReaperWebNode, handler_count),
    (uint32_t)offsetof(ReaperWebString, data),
    (uint32_t)offsetof(ReaperWebString, length),
    (uint32_t)offsetof(ReaperWebProperty, key),
    (uint32_t)offsetof(ReaperWebProperty, value_kind),
    (uint32_t)offsetof(ReaperWebProperty, value),
    (uint32_t)offsetof(ReaperWebStyle, key),
    (uint32_t)offsetof(ReaperWebStyle, value_kind),
    (uint32_t)offsetof(ReaperWebStyle, value),
    (uint32_t)offsetof(ReaperWebHandler, event_kind),
    (uint32_t)offsetof(ReaperWebHandler, handler_id),
    (uint32_t)offsetof(ReaperWebInstruction, opcode),
    (uint32_t)offsetof(ReaperWebInstruction, key),
    (uint32_t)offsetof(ReaperWebInstruction, value_kind),
    (uint32_t)offsetof(ReaperWebInstruction, node_id),
    (uint32_t)offsetof(ReaperWebInstruction, related_node_id),
    (uint32_t)offsetof(ReaperWebInstruction, handler_id),
    (uint32_t)offsetof(ReaperWebInstruction, integer),
    (uint32_t)offsetof(ReaperWebInstruction, number),
    (uint32_t)offsetof(ReaperWebInstruction, text),
    (uint32_t)offsetof(ReaperWebInstruction, text_length),
    (uint32_t)offsetof(ReaperWebRenderPlan, abi_version),
    (uint32_t)offsetof(ReaperWebRenderPlan, instruction_count),
    (uint32_t)offsetof(ReaperWebPlanDiagnostic, status),
    (uint32_t)offsetof(ReaperWebPlanDiagnostic, node_index),
    (uint32_t)offsetof(ReaperWebPlanDiagnostic, field)
};

static uint64_t linear_memory_bytes(void) {
#if defined(__wasm__)
    return (uint64_t)__builtin_wasm_memory_size(0) * UINT64_C(65536);
#else
    return UINT64_C(0);
#endif
}

static int linear_range_valid(uint32_t offset, uint64_t size) {
    const uint64_t memory_size = linear_memory_bytes();
    const uint64_t end = (uint64_t)offset + size;
    return memory_size != 0u && offset != 0u && end >= offset && end <= memory_size;
}

static int linear_span_valid(const void *pointer, size_t length) {
    const uint64_t memory_size = linear_memory_bytes();
    const uint64_t start = (uint64_t)(uintptr_t)pointer;
    const uint64_t end = start + (uint64_t)length;
    if (length == 0u) return pointer == NULL || (memory_size != 0u && start <= memory_size);
    return pointer != NULL && memory_size != 0u && end >= start && end <= memory_size;
}

static int document_pointer_ranges_valid(const ReaperWebDocument *document) {
    size_t node_index;
    if (document->nodes == NULL || document->node_count == 0u ||
        document->node_count > REAPER_WEB_PLAN_MAX_NODES ||
        !linear_span_valid(document->nodes, document->node_count * sizeof(*document->nodes))) {
        return 0;
    }

    for (node_index = 0u; node_index < document->node_count; ++node_index) {
        const ReaperWebNode *node = &document->nodes[node_index];
        size_t property_index;
        if (node->property_count > REAPER_WEB_PLAN_MAX_PROPERTIES ||
            node->style_count > REAPER_WEB_PLAN_MAX_STYLES ||
            node->handler_count > REAPER_WEB_PLAN_MAX_EVENTS ||
            !linear_span_valid(node->text.data, node->text.length) ||
            (node->property_count != 0u &&
             !linear_span_valid(node->properties, node->property_count * sizeof(*node->properties))) ||
            (node->style_count != 0u &&
             !linear_span_valid(node->styles, node->style_count * sizeof(*node->styles))) ||
            (node->handler_count != 0u &&
             !linear_span_valid(node->handlers, node->handler_count * sizeof(*node->handlers)))) {
            return 0;
        }
        for (property_index = 0u; property_index < node->property_count; ++property_index) {
            const ReaperWebProperty *property = &node->properties[property_index];
            if (property->value_kind == REAPER_WEB_VALUE_TEXT &&
                !linear_span_valid(property->value.text.data, property->value.text.length)) {
                return 0;
            }
        }
    }
    return 1;
}

uint32_t reaper_web_wasm_abi_version(void) {
    return REAPER_WEB_WASM_ABI_VERSION;
}

uint32_t reaper_web_wasm_layout_ptr(void) {
    return (uint32_t)(uintptr_t)layout_info;
}

uint32_t reaper_web_wasm_layout_count(void) {
    return (uint32_t)REAPER_WEB_WASM_LAYOUT_ENTRY_COUNT;
}

uint32_t reaper_web_wasm_plan_build(
    uint32_t document_offset,
    uint32_t instruction_offset,
    uint32_t instruction_capacity,
    uint32_t scratch_offset,
    uint32_t scratch_capacity,
    uint32_t plan_offset,
    uint32_t diagnostic_offset
) {
    const uint64_t instruction_bytes =
        (uint64_t)instruction_capacity * (uint64_t)sizeof(ReaperWebInstruction);
    const uint64_t scratch_bytes =
        (uint64_t)scratch_capacity * (uint64_t)sizeof(uint32_t);

    if (!linear_range_valid(document_offset, sizeof(ReaperWebDocument)) ||
        !linear_range_valid(instruction_offset, instruction_bytes) ||
        !linear_range_valid(scratch_offset, scratch_bytes) ||
        !linear_range_valid(plan_offset, sizeof(ReaperWebRenderPlan)) ||
        !linear_range_valid(diagnostic_offset, sizeof(ReaperWebPlanDiagnostic))) {
        return (uint32_t)REAPER_WEB_PLAN_INVALID_ARGUMENT;
    }
    if (instruction_capacity > REAPER_WEB_PLAN_MAX_INSTRUCTIONS ||
        scratch_capacity > REAPER_WEB_PLAN_MAX_NODES * 2u + 1u ||
        !document_pointer_ranges_valid((const ReaperWebDocument *)(uintptr_t)document_offset)) {
        return (uint32_t)REAPER_WEB_PLAN_INVALID_ARGUMENT;
    }

    return (uint32_t)reaper_web_plan_build(
        (const ReaperWebDocument *)(uintptr_t)document_offset,
        (ReaperWebInstruction *)(uintptr_t)instruction_offset,
        instruction_capacity,
        (uint32_t *)(uintptr_t)scratch_offset,
        scratch_capacity,
        (ReaperWebRenderPlan *)(uintptr_t)plan_offset,
        (ReaperWebPlanDiagnostic *)(uintptr_t)diagnostic_offset
    );
}

uint32_t reaper_web_wasm_plan_smoke(void) {
    static const char title[] = "Reaper WebAssembly";
    static ReaperWebNode nodes[2];
    static ReaperWebDocument document;
    static ReaperWebInstruction instructions[8];
    static uint32_t scratch[5];
    static ReaperWebRenderPlan plan;
    static ReaperWebPlanDiagnostic diagnostic;

    memset(nodes, 0, sizeof(nodes));
    memset(instructions, 0, sizeof(instructions));
    memset(&plan, 0, sizeof(plan));
    memset(&diagnostic, 0, sizeof(diagnostic));

    nodes[0].node_id = 1u;
    nodes[0].depth = 0u;
    nodes[0].role = REAPER_WEB_ROLE_SCREEN;

    nodes[1].node_id = 2u;
    nodes[1].parent_id = 1u;
    nodes[1].depth = 1u;
    nodes[1].role = REAPER_WEB_ROLE_HEADING;
    nodes[1].text.data = title;
    nodes[1].text.length = sizeof(title) - 1u;

    document.nodes = nodes;
    document.node_count = 2u;

    if (reaper_web_plan_build(
            &document, instructions, 8u, scratch, 5u, &plan, &diagnostic
        ) != REAPER_WEB_PLAN_OK) {
        return (uint32_t)diagnostic.status;
    }
    if (plan.abi_version != REAPER_WEB_RENDER_PLAN_ABI_VERSION ||
        plan.instruction_count != 4u ||
        instructions[0].opcode != REAPER_WEB_OP_CREATE_NODE ||
        instructions[1].opcode != REAPER_WEB_OP_CREATE_NODE ||
        instructions[2].opcode != REAPER_WEB_OP_SET_TEXT ||
        instructions[3].opcode != REAPER_WEB_OP_APPEND_CHILD) {
        return (uint32_t)REAPER_WEB_PLAN_INVALID_TREE;
    }
    return (uint32_t)REAPER_WEB_PLAN_OK;
}
