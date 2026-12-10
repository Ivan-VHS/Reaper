#ifndef REAPER_COMPUTE_H
#define REAPER_COMPUTE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_COMPUTE_ABI_VERSION 1u

typedef enum ReaperComputeStatus {
    REAPER_COMPUTE_OK = 0,
    REAPER_COMPUTE_INVALID_ARGUMENT,
    REAPER_COMPUTE_CAPACITY,
    REAPER_COMPUTE_OVERFLOW,
    REAPER_COMPUTE_SHAPE_MISMATCH,
    REAPER_COMPUTE_UNSUPPORTED,
    REAPER_COMPUTE_NOT_READY
} ReaperComputeStatus;

typedef struct ReaperArena {
    unsigned char *memory;
    size_t capacity;
    size_t used;
} ReaperArena;

void reaper_arena_init(ReaperArena *arena, void *memory, size_t capacity);
void reaper_arena_reset(ReaperArena *arena);
void *reaper_arena_alloc(ReaperArena *arena, size_t size, size_t alignment);

typedef enum ReaperComputeOp {
    REAPER_OP_INPUT_F32 = 1,
    REAPER_OP_FILL_F32,
    REAPER_OP_ADD_F32,
    REAPER_OP_MUL_F32,
    REAPER_OP_MATMUL_F32
} ReaperComputeOp;

typedef struct ReaperComputeNode {
    uint32_t id;
    ReaperComputeOp op;
    uint32_t lhs;
    uint32_t rhs;
    size_t rows;
    size_t cols;
    const float *input_data;
    float fill_value;
    float *output_data;
} ReaperComputeNode;

typedef struct ReaperComputeGraph {
    ReaperComputeNode *nodes;
    size_t capacity;
    size_t count;
} ReaperComputeGraph;

void reaper_graph_init(ReaperComputeGraph *graph,
                       ReaperComputeNode *storage,
                       size_t capacity);
ReaperComputeStatus reaper_graph_add_input(ReaperComputeGraph *graph,
                                           size_t rows,
                                           size_t cols,
                                           const float *data,
                                           uint32_t *node_id);
ReaperComputeStatus reaper_graph_add_fill(ReaperComputeGraph *graph,
                                          size_t rows,
                                          size_t cols,
                                          float value,
                                          uint32_t *node_id);
ReaperComputeStatus reaper_graph_add_binary(ReaperComputeGraph *graph,
                                            ReaperComputeOp op,
                                            uint32_t lhs,
                                            uint32_t rhs,
                                            uint32_t *node_id);
ReaperComputeStatus reaper_graph_validate(const ReaperComputeGraph *graph);
ReaperComputeStatus reaper_graph_execute(ReaperComputeGraph *graph,
                                         ReaperArena *arena);
ReaperComputeStatus reaper_graph_backward(const ReaperComputeGraph *graph,
                                          ReaperArena *arena,
                                          uint32_t output_node,
                                          float **gradient_by_node,
                                          size_t gradient_capacity);

ReaperComputeStatus reaper_matmul_f32(const float *lhs,
                                      const float *rhs,
                                      float *output,
                                      size_t rows,
                                      size_t inner,
                                      size_t cols);

size_t reaper_quantized_size(size_t element_count, unsigned bits_per_value);
ReaperComputeStatus reaper_quantize_signed(const float *input,
                                           size_t element_count,
                                           unsigned bits_per_value,
                                           uint8_t *packed_output,
                                           size_t packed_capacity,
                                           float *scale_out);
ReaperComputeStatus reaper_dequantize_signed(const uint8_t *packed_input,
                                             size_t element_count,
                                             unsigned bits_per_value,
                                             float scale,
                                             float *output,
                                             size_t output_capacity);

typedef struct ReaperKvCache {
    float *keys;
    float *values;
    size_t capacity_tokens;
    size_t head_dimension;
    size_t length;
} ReaperKvCache;

ReaperComputeStatus reaper_kv_cache_init(ReaperKvCache *cache,
                                         float *key_storage,
                                         float *value_storage,
                                         size_t capacity_tokens,
                                         size_t head_dimension);
ReaperComputeStatus reaper_kv_cache_append(ReaperKvCache *cache,
                                           const float *key,
                                           const float *value);
ReaperComputeStatus reaper_kv_cache_read(const ReaperKvCache *cache,
                                         size_t token_index,
                                         float *key_out,
                                         float *value_out,
                                         size_t output_capacity);
ReaperComputeStatus reaper_sample_greedy(const float *logits,
                                         size_t token_count,
                                         size_t *token_index_out);
const char *reaper_compute_status_name(ReaperComputeStatus status);

#ifdef __cplusplus
}
#endif

#endif
