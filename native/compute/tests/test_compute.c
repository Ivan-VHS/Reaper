#include "reaper_compute.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; \
} } while (0)

static int test_arena(void)
{
    unsigned char storage[64];
    ReaperArena arena;
    void *first = NULL, *second = NULL;
    reaper_arena_init(&arena, storage, sizeof(storage));
    first = reaper_arena_alloc(&arena, 7u, 8u);
    second = reaper_arena_alloc(&arena, 8u, 16u);
    CHECK(first != NULL && second != NULL);
    CHECK(((uintptr_t)second & 15u) == 0u);
    CHECK(reaper_arena_alloc(&arena, 64u, 8u) == NULL);
    reaper_arena_reset(&arena);
    CHECK(arena.used == 0u);
    return 0;
}

static int test_graph_and_autodiff(void)
{
    ReaperComputeNode nodes[8];
    ReaperComputeGraph graph;
    unsigned char arena_memory[1024];
    ReaperArena arena;
    uint32_t a = 0u, b = 0u, product = 0u, total = 0u;
    const float av[2] = {2.0f, 3.0f}, bv[2] = {4.0f, 5.0f};
    float *gradients[8] = {0};
    reaper_graph_init(&graph, nodes, 8u);
    CHECK(reaper_graph_add_input(&graph, 1u, 2u, av, &a) == REAPER_COMPUTE_OK);
    CHECK(reaper_graph_add_input(&graph, 1u, 2u, bv, &b) == REAPER_COMPUTE_OK);
    CHECK(reaper_graph_add_binary(&graph, REAPER_OP_MUL_F32, a, b, &product) == REAPER_COMPUTE_OK);
    CHECK(reaper_graph_add_binary(&graph, REAPER_OP_ADD_F32, product, product, &total) == REAPER_COMPUTE_OK);
    reaper_arena_init(&arena, arena_memory, sizeof(arena_memory));
    CHECK(reaper_graph_execute(&graph, &arena) == REAPER_COMPUTE_OK);
    CHECK(fabsf(graph.nodes[total].output_data[0] - 16.0f) < 0.0001f);
    CHECK(fabsf(graph.nodes[total].output_data[1] - 30.0f) < 0.0001f);
    CHECK(reaper_graph_backward(&graph, &arena, total, gradients, 8u) == REAPER_COMPUTE_OK);
    CHECK(fabsf(gradients[a][0] - 8.0f) < 0.0001f);
    CHECK(fabsf(gradients[a][1] - 10.0f) < 0.0001f);
    CHECK(fabsf(gradients[b][0] - 4.0f) < 0.0001f);
    CHECK(fabsf(gradients[b][1] - 6.0f) < 0.0001f);
    return 0;
}

static int test_matmul(void)
{
    const float a[6] = {1, 2, 3, 4, 5, 6};
    const float b[6] = {7, 8, 9, 10, 11, 12};
    float out[4] = {0};
    CHECK(reaper_matmul_f32(a, b, out, 2u, 3u, 2u) == REAPER_COMPUTE_OK);
    CHECK(fabsf(out[0] - 58.0f) < 0.0001f);
    CHECK(fabsf(out[1] - 64.0f) < 0.0001f);
    CHECK(fabsf(out[2] - 139.0f) < 0.0001f);
    CHECK(fabsf(out[3] - 154.0f) < 0.0001f);
    return 0;
}

static int test_quantization(void)
{
    const float values[5] = {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f};
    uint8_t packed[8] = {0};
    float decoded[5] = {0}, scale = 0.0f;
    CHECK(reaper_quantized_size(5u, 4u) == 3u);
    CHECK(reaper_quantize_signed(values, 5u, 4u, packed, sizeof(packed), &scale) == REAPER_COMPUTE_OK);
    CHECK(scale > 0.0f);
    CHECK(reaper_dequantize_signed(packed, 5u, 4u, scale, decoded, 5u) == REAPER_COMPUTE_OK);
    CHECK(fabsf(decoded[0] + 1.0f) < 0.08f);
    CHECK(fabsf(decoded[4] - 1.0f) < 0.08f);
    memset(packed, 0, sizeof(packed));
    CHECK(reaper_quantize_signed(values, 5u, 6u, packed, sizeof(packed), &scale) == REAPER_COMPUTE_OK);
    CHECK(reaper_dequantize_signed(packed, 5u, 6u, scale, decoded, 5u) == REAPER_COMPUTE_OK);
    CHECK(fabsf(decoded[1] + 0.5f) < 0.04f);
    return 0;
}

static int test_kv_and_sampler(void)
{
    float keys[4] = {0}, values[4] = {0};
    const float k[2] = {1.0f, 2.0f}, v[2] = {3.0f, 4.0f};
    float out_k[2] = {0}, out_v[2] = {0};
    float logits[3] = {-2.0f, 0.25f, 1.0f};
    size_t token = 0u;
    ReaperKvCache cache;
    CHECK(reaper_kv_cache_init(&cache, keys, values, 2u, 2u) == REAPER_COMPUTE_OK);
    CHECK(reaper_kv_cache_append(&cache, k, v) == REAPER_COMPUTE_OK);
    CHECK(reaper_kv_cache_read(&cache, 0u, out_k, out_v, 2u) == REAPER_COMPUTE_OK);
    CHECK(out_k[1] == 2.0f && out_v[0] == 3.0f);
    CHECK(reaper_sample_greedy(logits, 3u, &token) == REAPER_COMPUTE_OK);
    CHECK(token == 2u);
    return 0;
}

int main(void)
{
    CHECK(test_arena() == 0);
    CHECK(test_graph_and_autodiff() == 0);
    CHECK(test_matmul() == 0);
    CHECK(test_quantization() == 0);
    CHECK(test_kv_and_sampler() == 0);
    (void)puts("Reaper Compute Fabric: all tests passed");
    return 0;
}
