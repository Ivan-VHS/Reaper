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

typedef struct {
    uint32_t offset;
    uint64_t length;
} ReaperWebWasmWritableRange;

static int ranges_overlap(uint64_t first_start, uint64_t first_length,
                          uint64_t second_start, uint64_t second_length) {
    const uint64_t first_end = first_start + first_length;
    const uint64_t second_end = second_start + second_length;
    if (first_length == 0u || second_length == 0u ||
        first_end < first_start || second_end < second_start) {
        return 0;
    }
    return first_start < second_end && second_start < first_end;
}

static int linear_span_read_only_valid(
    const void *pointer,
    size_t length,
    const ReaperWebWasmWritableRange *writable_ranges,
    size_t writable_count
) {
    const uint64_t start = (uint64_t)(uintptr_t)pointer;
    size_t index;
    if (!linear_span_valid(pointer, length)) return 0;
    if (length == 0u) return 1;
    for (index = 0u; index < writable_count; ++index) {
        if (ranges_overlap(start, (uint64_t)length,
                           writable_ranges[index].offset, writable_ranges[index].length)) {
            return 0;
        }
    }
    return 1;
}

static int pointer_aligned(const void *pointer, size_t alignment) {
    return pointer != NULL && alignment != 0u &&
           ((uintptr_t)pointer % (uintptr_t)alignment) == 0u;
}

static int writable_ranges_valid(
    const ReaperWebWasmWritableRange *ranges,
    size_t range_count
) {
    size_t first;
    for (first = 0u; first < range_count; ++first) {
        size_t second;
        for (second = first + 1u; second < range_count; ++second) {
            if (ranges_overlap(ranges[first].offset, ranges[first].length,
                               ranges[second].offset, ranges[second].length)) {
                return 0;
            }
        }
    }
    return 1;
}

static int document_pointer_ranges_valid(
    const ReaperWebDocument *document,
    const ReaperWebWasmWritableRange *writable_ranges,
    size_t writable_count
) {
    size_t node_index;
    if (document->nodes == NULL || document->node_count == 0u ||
        document->node_count > REAPER_WEB_PLAN_MAX_NODES ||
        !pointer_aligned(document->nodes, _Alignof(ReaperWebNode)) ||
        !linear_span_read_only_valid(document->nodes,
            document->node_count * sizeof(*document->nodes),
            writable_ranges, writable_count)) {
        return 0;
    }

    for (node_index = 0u; node_index < document->node_count; ++node_index) {
        const ReaperWebNode *node = &document->nodes[node_index];
        size_t property_index;
        if (node->property_count > REAPER_WEB_PLAN_MAX_PROPERTIES ||
            node->style_count > REAPER_WEB_PLAN_MAX_STYLES ||
            node->handler_count > REAPER_WEB_PLAN_MAX_EVENTS ||
            !linear_span_read_only_valid(node->text.data, node->text.length,
                writable_ranges, writable_count) ||
            (node->property_count != 0u &&
             (!pointer_aligned(node->properties, _Alignof(ReaperWebProperty)) ||
              !linear_span_read_only_valid(node->properties,
                  node->property_count * sizeof(*node->properties),
                  writable_ranges, writable_count))) ||
            (node->style_count != 0u &&
             (!pointer_aligned(node->styles, _Alignof(ReaperWebStyle)) ||
              !linear_span_read_only_valid(node->styles,
                  node->style_count * sizeof(*node->styles),
                  writable_ranges, writable_count))) ||
            (node->handler_count != 0u &&
             (!pointer_aligned(node->handlers, _Alignof(ReaperWebHandler)) ||
              !linear_span_read_only_valid(node->handlers,
                  node->handler_count * sizeof(*node->handlers),
                  writable_ranges, writable_count)))) {
            return 0;
        }
        for (property_index = 0u; property_index < node->property_count; ++property_index) {
            const ReaperWebProperty *property = &node->properties[property_index];
            if (property->value_kind == REAPER_WEB_VALUE_TEXT &&
                !linear_span_read_only_valid(property->value.text.data,
                    property->value.text.length, writable_ranges, writable_count)) {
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
    const ReaperWebWasmWritableRange writable_ranges[4] = {
        {instruction_offset, instruction_bytes},
        {scratch_offset, scratch_bytes},
        {plan_offset, sizeof(ReaperWebRenderPlan)},
        {diagnostic_offset, sizeof(ReaperWebPlanDiagnostic)}
    };
    const ReaperWebDocument *document =
        (const ReaperWebDocument *)(uintptr_t)document_offset;

    if (!linear_range_valid(document_offset, sizeof(ReaperWebDocument)) ||
        !linear_range_valid(instruction_offset, instruction_bytes) ||
        !linear_range_valid(scratch_offset, scratch_bytes) ||
        !linear_range_valid(plan_offset, sizeof(ReaperWebRenderPlan)) ||
        !linear_range_valid(diagnostic_offset, sizeof(ReaperWebPlanDiagnostic)) ||
        (document_offset % (uint32_t)_Alignof(ReaperWebDocument)) != 0u ||
        (instruction_offset % (uint32_t)_Alignof(ReaperWebInstruction)) != 0u ||
        (scratch_offset % (uint32_t)_Alignof(uint32_t)) != 0u ||
        (plan_offset % (uint32_t)_Alignof(ReaperWebRenderPlan)) != 0u ||
        (diagnostic_offset % (uint32_t)_Alignof(ReaperWebPlanDiagnostic)) != 0u ||
        ranges_overlap(document_offset, sizeof(ReaperWebDocument),
                       instruction_offset, instruction_bytes) ||
        ranges_overlap(document_offset, sizeof(ReaperWebDocument),
                       scratch_offset, scratch_bytes) ||
        ranges_overlap(document_offset, sizeof(ReaperWebDocument),
                       plan_offset, sizeof(ReaperWebRenderPlan)) ||
        ranges_overlap(document_offset, sizeof(ReaperWebDocument),
                       diagnostic_offset, sizeof(ReaperWebPlanDiagnostic)) ||
        !writable_ranges_valid(writable_ranges, 4u)) {
        return (uint32_t)REAPER_WEB_PLAN_INVALID_ARGUMENT;
    }
    if (instruction_capacity > REAPER_WEB_PLAN_MAX_INSTRUCTIONS ||
        scratch_capacity > REAPER_WEB_PLAN_MAX_NODES * 2u + 1u ||
        !document_pointer_ranges_valid(document, writable_ranges, 4u)) {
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
