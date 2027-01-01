#include "reaper_compute.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static bool size_mul(size_t a, size_t b, size_t *out)
{
    if (out == NULL || (b != 0u && a > SIZE_MAX / b)) return false;
    *out = a * b;
    return true;
}

static bool valid_shape(size_t rows, size_t cols)
{
    size_t ignored = 0u;
    return rows != 0u && cols != 0u && size_mul(rows, cols, &ignored);
}

void reaper_arena_init(ReaperArena *arena, void *memory, size_t capacity)
{
    if (arena == NULL) return;
    arena->memory = (unsigned char *)memory;
    arena->capacity = memory == NULL ? 0u : capacity;
    arena->used = 0u;
}

void reaper_arena_reset(ReaperArena *arena)
{
    if (arena != NULL) arena->used = 0u;
}

void *reaper_arena_alloc(ReaperArena *arena, size_t size, size_t alignment)
{
    uintptr_t base = 0u, current = 0u, aligned = 0u;
    size_t padding = 0u, end = 0u;
    if (arena == NULL || arena->memory == NULL || size == 0u ||
        alignment == 0u || (alignment & (alignment - 1u)) != 0u) return NULL;
    base = (uintptr_t)arena->memory;
    if (arena->used > arena->capacity || base > UINTPTR_MAX - arena->used) return NULL;
    current = base + arena->used;
    if (current > UINTPTR_MAX - (alignment - 1u)) return NULL;
    aligned = (current + (alignment - 1u)) & ~((uintptr_t)alignment - 1u);
    padding = (size_t)(aligned - current);
    if (padding > SIZE_MAX - arena->used) return NULL;
    end = arena->used + padding;
    if (end > arena->capacity || size > arena->capacity - end) return NULL;
    arena->used = end + size;
    return (void *)aligned;
}

void reaper_graph_init(ReaperComputeGraph *graph, ReaperComputeNode *storage, size_t capacity)
{
    if (graph == NULL) return;
    graph->nodes = storage;
    graph->capacity = storage == NULL ? 0u : capacity;
    graph->count = 0u;
}

static ReaperComputeStatus graph_push(ReaperComputeGraph *graph,
                                      const ReaperComputeNode *node,
                                      uint32_t *node_id)
{
    if (graph == NULL || node == NULL || node_id == NULL || graph->nodes == NULL)
        return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (graph->count >= graph->capacity || graph->count > UINT32_MAX)
        return REAPER_COMPUTE_CAPACITY;
    graph->nodes[graph->count] = *node;
    graph->nodes[graph->count].id = (uint32_t)graph->count;
    *node_id = (uint32_t)graph->count++;
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_graph_add_input(ReaperComputeGraph *graph, size_t rows,
                                           size_t cols, const float *data, uint32_t *node_id)
{
    ReaperComputeNode node = {0};
    if (!valid_shape(rows, cols) || data == NULL) return REAPER_COMPUTE_INVALID_ARGUMENT;
    node.op = REAPER_OP_INPUT_F32;
    node.rows = rows;
    node.cols = cols;
    node.input_data = data;
    return graph_push(graph, &node, node_id);
}

ReaperComputeStatus reaper_graph_add_fill(ReaperComputeGraph *graph, size_t rows,
                                          size_t cols, float value, uint32_t *node_id)
{
    ReaperComputeNode node = {0};
    if (!valid_shape(rows, cols) || !isfinite(value)) return REAPER_COMPUTE_INVALID_ARGUMENT;
    node.op = REAPER_OP_FILL_F32;
    node.rows = rows;
    node.cols = cols;
    node.fill_value = value;
    return graph_push(graph, &node, node_id);
}

ReaperComputeStatus reaper_graph_add_binary(ReaperComputeGraph *graph, ReaperComputeOp op,
                                            uint32_t lhs, uint32_t rhs, uint32_t *node_id)
{
    ReaperComputeNode node = {0};
    const ReaperComputeNode *a = NULL, *b = NULL;
    if (graph == NULL || graph->nodes == NULL || node_id == NULL ||
        lhs >= graph->count || rhs >= graph->count) return REAPER_COMPUTE_INVALID_ARGUMENT;
    a = &graph->nodes[lhs];
    b = &graph->nodes[rhs];
    if (op == REAPER_OP_ADD_F32 || op == REAPER_OP_MUL_F32) {
        if (a->rows != b->rows || a->cols != b->cols) return REAPER_COMPUTE_SHAPE_MISMATCH;
        node.rows = a->rows;
        node.cols = a->cols;
    } else if (op == REAPER_OP_MATMUL_F32) {
        if (a->cols != b->rows) return REAPER_COMPUTE_SHAPE_MISMATCH;
        node.rows = a->rows;
        node.cols = b->cols;
    } else return REAPER_COMPUTE_UNSUPPORTED;
    node.op = op;
    node.lhs = lhs;
    node.rhs = rhs;
    return graph_push(graph, &node, node_id);
}

ReaperComputeStatus reaper_graph_validate(const ReaperComputeGraph *graph)
{
    size_t i = 0u;
    if (graph == NULL || graph->nodes == NULL || graph->count > graph->capacity)
        return REAPER_COMPUTE_INVALID_ARGUMENT;
    for (i = 0u; i < graph->count; ++i) {
        const ReaperComputeNode *node = &graph->nodes[i];
        if (node->id != (uint32_t)i || !valid_shape(node->rows, node->cols))
            return REAPER_COMPUTE_INVALID_ARGUMENT;
        if (node->op == REAPER_OP_INPUT_F32) {
            if (node->input_data == NULL) return REAPER_COMPUTE_INVALID_ARGUMENT;
        } else if (node->op == REAPER_OP_FILL_F32) {
            if (!isfinite(node->fill_value)) return REAPER_COMPUTE_INVALID_ARGUMENT;
        } else if (node->op == REAPER_OP_ADD_F32 || node->op == REAPER_OP_MUL_F32 ||
                   node->op == REAPER_OP_MATMUL_F32) {
            const ReaperComputeNode *a = NULL, *b = NULL;
            if (node->lhs >= i || node->rhs >= i) return REAPER_COMPUTE_INVALID_ARGUMENT;
            a = &graph->nodes[node->lhs];
            b = &graph->nodes[node->rhs];
            if (node->op == REAPER_OP_MATMUL_F32) {
                if (a->cols != b->rows || node->rows != a->rows || node->cols != b->cols)
                    return REAPER_COMPUTE_SHAPE_MISMATCH;
            } else if (a->rows != b->rows || a->cols != b->cols ||
                       node->rows != a->rows || node->cols != a->cols)
                return REAPER_COMPUTE_SHAPE_MISMATCH;
        } else return REAPER_COMPUTE_UNSUPPORTED;
    }
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_matmul_f32(const float *lhs, const float *rhs, float *output,
                                      size_t rows, size_t inner, size_t cols)
{
    size_t i = 0u, j = 0u, k = 0u;
    if (lhs == NULL || rhs == NULL || output == NULL ||
        !valid_shape(rows, inner) || !valid_shape(inner, cols) || !valid_shape(rows, cols))
        return REAPER_COMPUTE_INVALID_ARGUMENT;
    for (i = 0u; i < rows; ++i) {
        for (j = 0u; j < cols; ++j) {
            float sum = 0.0f;
            for (k = 0u; k < inner; ++k) sum += lhs[i * inner + k] * rhs[k * cols + j];
            output[i * cols + j] = sum;
        }
    }
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_graph_execute(ReaperComputeGraph *graph, ReaperArena *arena)
{
    size_t i = 0u;
    ReaperComputeStatus status = reaper_graph_validate(graph);
    if (status != REAPER_COMPUTE_OK || arena == NULL)
        return status == REAPER_COMPUTE_OK ? REAPER_COMPUTE_INVALID_ARGUMENT : status;
    for (i = 0u; i < graph->count; ++i) {
        ReaperComputeNode *node = &graph->nodes[i];
        size_t elements = 0u, bytes = 0u, j = 0u;
        if (node->op == REAPER_OP_INPUT_F32) {
            node->output_data = (float *)node->input_data;
            continue;
        }
        if (!size_mul(node->rows, node->cols, &elements) ||
            !size_mul(elements, sizeof(float), &bytes)) return REAPER_COMPUTE_OVERFLOW;
        node->output_data = (float *)reaper_arena_alloc(arena, bytes, _Alignof(float));
        if (node->output_data == NULL) return REAPER_COMPUTE_CAPACITY;
        if (node->op == REAPER_OP_FILL_F32) {
            for (j = 0u; j < elements; ++j) node->output_data[j] = node->fill_value;
        } else if (node->op == REAPER_OP_ADD_F32 || node->op == REAPER_OP_MUL_F32) {
            const float *a = graph->nodes[node->lhs].output_data;
            const float *b = graph->nodes[node->rhs].output_data;
            if (a == NULL || b == NULL) return REAPER_COMPUTE_NOT_READY;
            for (j = 0u; j < elements; ++j)
                node->output_data[j] = node->op == REAPER_OP_ADD_F32 ? a[j] + b[j] : a[j] * b[j];
        } else if (node->op == REAPER_OP_MATMUL_F32) {
            const ReaperComputeNode *a = &graph->nodes[node->lhs];
            const ReaperComputeNode *b = &graph->nodes[node->rhs];
            status = reaper_matmul_f32(a->output_data, b->output_data, node->output_data,
                                       a->rows, a->cols, b->cols);
            if (status != REAPER_COMPUTE_OK) return status;
        } else return REAPER_COMPUTE_UNSUPPORTED;
    }
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_graph_backward(const ReaperComputeGraph *graph, ReaperArena *arena,
                                          uint32_t output_node, float **gradient_by_node,
                                          size_t gradient_capacity)
{
    size_t i = 0u;
    ReaperComputeStatus status = reaper_graph_validate(graph);
    if (status != REAPER_COMPUTE_OK || arena == NULL || gradient_by_node == NULL ||
        output_node >= graph->count || gradient_capacity < graph->count)
        return status == REAPER_COMPUTE_OK ? REAPER_COMPUTE_INVALID_ARGUMENT : status;
    for (i = 0u; i < graph->count; ++i) {
        size_t elements = 0u, bytes = 0u;
        if (graph->nodes[i].output_data == NULL) return REAPER_COMPUTE_NOT_READY;
        if (!size_mul(graph->nodes[i].rows, graph->nodes[i].cols, &elements) ||
            !size_mul(elements, sizeof(float), &bytes)) return REAPER_COMPUTE_OVERFLOW;
        gradient_by_node[i] = (float *)reaper_arena_alloc(arena, bytes, _Alignof(float));
        if (gradient_by_node[i] == NULL) return REAPER_COMPUTE_CAPACITY;
        memset(gradient_by_node[i], 0, bytes);
    }
    {
        const ReaperComputeNode *out = &graph->nodes[output_node];
        size_t count = out->rows * out->cols;
        for (i = 0u; i < count; ++i) gradient_by_node[output_node][i] = 1.0f;
    }
    for (i = graph->count; i > 0u; --i) {
        const ReaperComputeNode *node = &graph->nodes[i - 1u];
        const float *upstream = gradient_by_node[i - 1u];
        size_t j = 0u;
        if (node->op == REAPER_OP_ADD_F32) {
            size_t count = node->rows * node->cols;
            float *ga = gradient_by_node[node->lhs], *gb = gradient_by_node[node->rhs];
            for (j = 0u; j < count; ++j) { ga[j] += upstream[j]; gb[j] += upstream[j]; }
        } else if (node->op == REAPER_OP_MUL_F32) {
            const float *a = graph->nodes[node->lhs].output_data;
            const float *b = graph->nodes[node->rhs].output_data;
            float *ga = gradient_by_node[node->lhs], *gb = gradient_by_node[node->rhs];
            size_t count = node->rows * node->cols;
            for (j = 0u; j < count; ++j) {
                ga[j] += upstream[j] * b[j];
                gb[j] += upstream[j] * a[j];
            }
        } else if (node->op == REAPER_OP_MATMUL_F32) {
            const ReaperComputeNode *a_node = &graph->nodes[node->lhs];
            const ReaperComputeNode *b_node = &graph->nodes[node->rhs];
            const float *a = a_node->output_data, *b = b_node->output_data;
            float *ga = gradient_by_node[node->lhs], *gb = gradient_by_node[node->rhs];
            size_t row = 0u, col = 0u, inner = 0u;
            for (row = 0u; row < a_node->rows; ++row) {
                for (inner = 0u; inner < a_node->cols; ++inner) {
                    float sum = 0.0f;
                    for (col = 0u; col < b_node->cols; ++col)
                        sum += upstream[row * b_node->cols + col] * b[inner * b_node->cols + col];
                    ga[row * a_node->cols + inner] += sum;
                }
            }
            for (inner = 0u; inner < a_node->cols; ++inner) {
                for (col = 0u; col < b_node->cols; ++col) {
                    float sum = 0.0f;
                    for (row = 0u; row < a_node->rows; ++row)
                        sum += a[row * a_node->cols + inner] * upstream[row * b_node->cols + col];
                    gb[inner * b_node->cols + col] += sum;
                }
            }
        }
    }
    return REAPER_COMPUTE_OK;
}

size_t reaper_quantized_size(size_t element_count, unsigned bits_per_value)
{
    size_t bit_count = 0u;
    if (bits_per_value < 2u || bits_per_value > 7u ||
        !size_mul(element_count, (size_t)bits_per_value, &bit_count) || bit_count > SIZE_MAX - 7u)
        return 0u;
    return (bit_count + 7u) / 8u;
}

ReaperComputeStatus reaper_quantize_signed(const float *input, size_t element_count,
                                           unsigned bits_per_value, uint8_t *packed_output,
                                           size_t packed_capacity, float *scale_out)
{
    size_t required = reaper_quantized_size(element_count, bits_per_value), i = 0u;
    float max_abs = 0.0f, scale = 0.0f;
    int32_t qmax = 0;
    uint32_t mask = 0u;
    if (input == NULL || packed_output == NULL || scale_out == NULL ||
        element_count == 0u || required == 0u) return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (packed_capacity < required) return REAPER_COMPUTE_CAPACITY;
    for (i = 0u; i < element_count; ++i) {
        float magnitude = fabsf(input[i]);
        if (!isfinite(input[i])) return REAPER_COMPUTE_INVALID_ARGUMENT;
        if (magnitude > max_abs) max_abs = magnitude;
    }
    qmax = (int32_t)((1u << (bits_per_value - 1u)) - 1u);
    mask = (1u << bits_per_value) - 1u;
    scale = max_abs == 0.0f ? 0.0f : max_abs / (float)qmax;
    memset(packed_output, 0, required);
    for (i = 0u; i < element_count; ++i) {
        int32_t quantized = 0;
        uint32_t code = 0u, word = 0u;
        size_t bit_index = i * (size_t)bits_per_value;
        size_t byte_index = bit_index / 8u;
        unsigned shift = (unsigned)(bit_index % 8u);
        if (scale != 0.0f) {
            quantized = (int32_t)lrintf(input[i] / scale);
            if (quantized > qmax) quantized = qmax;
            if (quantized < -qmax) quantized = -qmax;
        }
        code = ((uint32_t)quantized) & mask;
        word = code << shift;
        packed_output[byte_index] |= (uint8_t)(word & 0xffu);
        if (shift + bits_per_value > 8u)
            packed_output[byte_index + 1u] |= (uint8_t)((word >> 8u) & 0xffu);
    }
    *scale_out = scale;
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_dequantize_signed(const uint8_t *packed_input, size_t element_count,
                                             unsigned bits_per_value, float scale,
                                             float *output, size_t output_capacity)
{
    size_t i = 0u;
    uint32_t mask = 0u, sign_bit = 0u;
    if (packed_input == NULL || output == NULL || element_count == 0u ||
        reaper_quantized_size(element_count, bits_per_value) == 0u ||
        !isfinite(scale) || scale < 0.0f) return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (output_capacity < element_count) return REAPER_COMPUTE_CAPACITY;
    mask = (1u << bits_per_value) - 1u;
    sign_bit = 1u << (bits_per_value - 1u);
    for (i = 0u; i < element_count; ++i) {
        size_t bit_index = i * (size_t)bits_per_value, byte_index = bit_index / 8u;
        unsigned shift = (unsigned)(bit_index % 8u);
        uint32_t word = packed_input[byte_index], code = 0u;
        int32_t signed_value = 0;
        if (shift + bits_per_value > 8u)
            word |= (uint32_t)packed_input[byte_index + 1u] << 8u;
        code = (word >> shift) & mask;
        signed_value = (code & sign_bit) != 0u ? (int32_t)(code | ~mask) : (int32_t)code;
        output[i] = (float)signed_value * scale;
    }
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_kv_cache_init(ReaperKvCache *cache, float *key_storage,
                                         float *value_storage, size_t capacity_tokens,
                                         size_t head_dimension)
{
    size_t elements = 0u;
    if (cache == NULL || key_storage == NULL || value_storage == NULL ||
        capacity_tokens == 0u || head_dimension == 0u ||
        !size_mul(capacity_tokens, head_dimension, &elements)) return REAPER_COMPUTE_INVALID_ARGUMENT;
    (void)elements;
    cache->keys = key_storage;
    cache->values = value_storage;
    cache->capacity_tokens = capacity_tokens;
    cache->head_dimension = head_dimension;
    cache->length = 0u;
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_kv_cache_append(ReaperKvCache *cache, const float *key, const float *value)
{
    size_t offset = 0u;
    if (cache == NULL || key == NULL || value == NULL || cache->keys == NULL ||
        cache->values == NULL || cache->head_dimension == 0u) return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (cache->length >= cache->capacity_tokens) return REAPER_COMPUTE_CAPACITY;
    offset = cache->length * cache->head_dimension;
    memcpy(&cache->keys[offset], key, cache->head_dimension * sizeof(float));
    memcpy(&cache->values[offset], value, cache->head_dimension * sizeof(float));
    cache->length += 1u;
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_kv_cache_read(const ReaperKvCache *cache, size_t token_index,
                                         float *key_out, float *value_out, size_t output_capacity)
{
    size_t offset = 0u;
    if (cache == NULL || key_out == NULL || value_out == NULL ||
        cache->keys == NULL || cache->values == NULL) return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (token_index >= cache->length) return REAPER_COMPUTE_NOT_READY;
    if (output_capacity < cache->head_dimension) return REAPER_COMPUTE_CAPACITY;
    offset = token_index * cache->head_dimension;
    memcpy(key_out, &cache->keys[offset], cache->head_dimension * sizeof(float));
    memcpy(value_out, &cache->values[offset], cache->head_dimension * sizeof(float));
    return REAPER_COMPUTE_OK;
}

ReaperComputeStatus reaper_sample_greedy(const float *logits, size_t token_count,
                                         size_t *token_index_out)
{
    size_t i = 0u, best = 0u;
    if (logits == NULL || token_index_out == NULL || token_count == 0u)
        return REAPER_COMPUTE_INVALID_ARGUMENT;
    if (!isfinite(logits[0])) return REAPER_COMPUTE_INVALID_ARGUMENT;
    for (i = 1u; i < token_count; ++i) {
        if (!isfinite(logits[i])) return REAPER_COMPUTE_INVALID_ARGUMENT;
        if (logits[i] > logits[best]) best = i;
    }
    *token_index_out = best;
    return REAPER_COMPUTE_OK;
}

const char *reaper_compute_status_name(ReaperComputeStatus status)
{
    switch (status) {
    case REAPER_COMPUTE_OK: return "ok";
    case REAPER_COMPUTE_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_COMPUTE_CAPACITY: return "capacity";
    case REAPER_COMPUTE_OVERFLOW: return "overflow";
    case REAPER_COMPUTE_SHAPE_MISMATCH: return "shape_mismatch";
    case REAPER_COMPUTE_UNSUPPORTED: return "unsupported";
    case REAPER_COMPUTE_NOT_READY: return "not_ready";
    default: return "unknown";
    }
}
