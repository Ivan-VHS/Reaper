#include "hyr/techniques.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_catalogue_and_offline_policy(void) {
    size_t count = 0u;
    const HyrTechniqueInfo *items = hyr_technique_catalog(&count);
    assert(items != NULL && count == 35u);
    for (size_t i = 0u; i < count; ++i) {
        assert((size_t)items[i].id == i + 1u);
        assert(items[i].slug != NULL && items[i].implementation != NULL);
    }
    assert(hyr_technique_allowed_offline(HYR_TECH_SCANLINE_SPANS));
    assert(hyr_technique_allowed_offline(HYR_TECH_RAYCAST_25D));
    assert(!hyr_technique_allowed_offline(HYR_TECH_SELF_MODIFYING_CODE));
    assert(!hyr_technique_allowed_offline(HYR_TECH_CLIENT_PREDICTION));
    assert(!hyr_technique_allowed_offline(HYR_TECH_SERVER_BROWSER));
    assert(!hyr_technique_allowed_offline(HYR_TECH_TIMEWARP));
    assert(!hyr_technique_allowed_offline(HYR_TECH_STEREO));
    assert(!hyr_technique_allowed_offline((HyrTechniqueId)99));
}

static void test_dirty_tile_invalidation(void) {
    HyrDirtyTiles set;
    HyrRectI tile;
    assert(hyr_dirty_tiles_init(&set, 130u, 65u, 64u) == HYR_OK);
    assert(hyr_dirty_tiles_mark(&set, (HyrRectI){63, 63, 3, 3}) == HYR_OK);
    assert(set.dirty_count == 4u);
    assert(hyr_dirty_tiles_mark(&set, (HyrRectI){63, 63, 3, 3}) == HYR_OK);
    assert(set.dirty_count == 4u);
    assert(hyr_dirty_tiles_pop(&set, &tile) == HYR_OK);
    assert(tile.x == 0 && tile.y == 0 && tile.width == 64 && tile.height == 64);
    assert(hyr_dirty_tiles_pop(&set, &tile) == HYR_OK);
    assert(tile.x == 64 && tile.y == 0);
    assert(hyr_dirty_tiles_mark(&set, (HyrRectI){-10, -10, 5, 5}) == HYR_OK);
    assert(set.dirty_count == 2u);
    hyr_dirty_tiles_clear(&set);
    assert(set.dirty_count == 0u);
    assert(hyr_dirty_tiles_pop(&set, &tile) == HYR_STALE);
    assert(hyr_dirty_tiles_mark(&set, (HyrRectI){0, 0, -1, 1}) == HYR_INVALID);
}

static void test_grid_raycast(void) {
    const uint8_t cells[16] = {
        0, 0, 7, 0,
        0, 0, 7, 0,
        0, 0, 7, 0,
        0, 0, 7, 0
    };
    const HyrGridView grid = {cells, 16u, 4u, 4u, HYR_Q16_ONE};
    HyrRayHit hit;
    assert(hyr_raycast_grid(&grid, HYR_Q16_ONE / 2, HYR_Q16_ONE + HYR_Q16_ONE / 2,
        HYR_Q16_ONE, 0, 4 * HYR_Q16_ONE, 16u, &hit) == HYR_OK);
    assert(hit.material == 7u && hit.cell_x == 2u && hit.cell_y == 1u);
    assert(hit.side == 0u && hit.steps == 2u);
    assert(hit.distance == HYR_Q16_ONE + HYR_Q16_ONE / 2);
    assert(hyr_raycast_grid(&grid, HYR_Q16_ONE / 2, HYR_Q16_ONE / 2,
        0, 0, 4 * HYR_Q16_ONE, 16u, &hit) == HYR_INVALID);
}

static void test_bsp_front_to_back_and_cycle_rejection(void) {
    const HyrBspNode nodes[3] = {
        {0u, 0u, 1u, 2u, 0, 0u},
        {1u, 0u, UINT16_MAX, UINT16_MAX, 0, 11u},
        {1u, 0u, UINT16_MAX, UINT16_MAX, 0, 22u}
    };
    uint16_t leaves[2] = {0u, 0u};
    size_t required = 0u;
    assert(hyr_bsp_front_to_back(nodes, 3u, 0u, HYR_Q16_ONE, 0,
        leaves, 2u, &required) == HYR_OK);
    assert(required == 2u && leaves[0] == 11u && leaves[1] == 22u);
    assert(hyr_bsp_front_to_back(nodes, 3u, 0u, -HYR_Q16_ONE, 0,
        leaves, 2u, &required) == HYR_OK);
    assert(leaves[0] == 22u && leaves[1] == 11u);
    assert(hyr_bsp_front_to_back(nodes, 3u, 0u, 0, 0,
        leaves, 1u, &required) == HYR_BUFFER_SMALL);
    const HyrBspNode cyclic[2] = {
        {0u, 0u, 1u, 1u, 0, 0u},
        {0u, 0u, 0u, 0u, 0, 0u}
    };
    assert(hyr_bsp_front_to_back(cyclic, 2u, 0u, 0, 0,
        leaves, 2u, &required) == HYR_INVALID);
}

static void test_visplane_span_merge(void) {
    const HyrPlaneSpan input[5] = {
        {3, 4, 8, 2u}, {3, 0, 4, 2u}, {3, 8, 10, 2u},
        {3, 0, 2, 1u}, {4, 0, 2, 1u}
    };
    HyrPlaneSpan output[5];
    size_t required = 0u;
    assert(hyr_visplane_merge(input, 5u, output, 5u, &required) == HYR_OK);
    assert(required == 3u);
    assert(output[0].plane_id == 1u && output[0].y == 3);
    assert(output[1].plane_id == 1u && output[1].y == 4);
    assert(output[2].plane_id == 2u && output[2].x_begin == 0 && output[2].x_end == 10);
    assert(hyr_visplane_merge(input, 5u, output, 2u, &required) == HYR_BUFFER_SMALL);
}

static void test_pvs_transitive_visibility(void) {
    const uint64_t adjacency[3] = {
        (UINT64_C(1) << 1u),
        (UINT64_C(1) << 2u),
        0u
    };
    uint64_t pvs[3] = {0u, 0u, 0u};
    assert(hyr_pvs_build(adjacency, 3u, pvs, 3u) == HYR_OK);
    assert(hyr_pvs_visible(pvs, 3u, 1u, 0u, 0u));
    assert(hyr_pvs_visible(pvs, 3u, 1u, 1u, 1u));
    assert(hyr_pvs_visible(pvs, 3u, 1u, 0u, 1u));
    assert(hyr_pvs_visible(pvs, 3u, 1u, 0u, 2u));
    assert(hyr_pvs_visible(pvs, 3u, 1u, 1u, 2u));
    assert(!hyr_pvs_visible(pvs, 3u, 1u, 2u, 0u));
    uint64_t aliased[3] = {adjacency[0], adjacency[1], adjacency[2]};
    assert(hyr_pvs_build(aliased, 3u, aliased, 3u) == HYR_OK);
    assert(hyr_pvs_visible(aliased, 3u, 1u, 0u, 2u));
    assert(hyr_pvs_build(adjacency, 3u, pvs, 2u) == HYR_BUFFER_SMALL);
}

static void test_generation_aware_resource_cache(void) {
    HyrResourceCache cache;
    uint32_t resource = 0u;
    uint64_t evicted = 0u;
    hyr_resource_cache_init(&cache);
    assert(hyr_resource_cache_find(&cache, 1u, 1u, &resource) == HYR_STALE);
    assert(hyr_resource_cache_insert(&cache, 1u, 1u, 77u, &evicted) == HYR_OK);
    assert(evicted == 0u);
    assert(hyr_resource_cache_find(&cache, 1u, 1u, &resource) == HYR_OK);
    assert(resource == 77u && cache.hits == 1u);
    assert(hyr_resource_cache_find(&cache, 1u, 2u, &resource) == HYR_STALE);
    hyr_resource_cache_invalidate(&cache, 1u, 1u);
    assert(hyr_resource_cache_find(&cache, 1u, 1u, &resource) == HYR_STALE);
    for (uint64_t key = 1u; key <= HYR_TECH_MAX_CACHE_ENTRIES; ++key) {
        assert(hyr_resource_cache_insert(&cache, key, 1u, (uint32_t)key, NULL) == HYR_OK);
    }
    assert(hyr_resource_cache_insert(&cache, 100u, 1u, 100u, &evicted) == HYR_OK);
    assert(evicted != 0u && cache.evictions == 1u);
}

static void test_triangle_spans_and_four_lane_fill(void) {
    const HyrPoint2 triangle[3] = {{1, 1}, {5, 1}, {1, 5}};
    HyrSpan spans[8] = {{0, 0, 0}};
    size_t required = 0u;
    HyrSpanReport report;
    assert(hyr_triangle_spans(triangle, 8u, 8u, spans, 8u, &required, &report) == HYR_OK);
    assert(required == 3u && report.rows_tested == 4u && report.spans_written == 3u);
    assert(spans[0].y == 1 && spans[0].x_begin == 1 && spans[0].x_end == 4);
    assert(spans[1].y == 2 && spans[1].x_begin == 1 && spans[1].x_end == 3);
    assert(spans[2].y == 3 && spans[2].x_begin == 1 && spans[2].x_end == 2);
    HyrSpan too_small[2] = {{77, 77, 77}, {88, 88, 88}};
    assert(hyr_triangle_spans(triangle, 8u, 8u, too_small, 2u, &required, NULL) == HYR_BUFFER_SMALL);
    assert(too_small[0].y == 77 && too_small[1].x_end == 88);

    uint32_t pixels[8u * 8u];
    memset(pixels, 0, sizeof pixels);
    const HyrSurface surface = {pixels, sizeof pixels, 8u, 8u, 8u};
    const HyrSpan row = {2, 0, 8};
    assert(hyr_fill_spans(surface, &row, 1u, UINT32_C(0xffff0000)) == HYR_OK);
    for (size_t x = 0u; x < 8u; ++x) assert(pixels[2u * 8u + x] == UINT32_C(0xffff0000));
    const HyrSpan invalid = {8, 0, 8};
    assert(hyr_fill_spans(surface, &invalid, 1u, UINT32_C(0xffffffff)) == HYR_INVALID);
}

static void test_bezier_tessellation(void) {
    const HyrPoint2 control[4] = {{0, 0}, {0, 65536}, {65536, 65536}, {65536, 0}};
    HyrPoint2 points[5];
    size_t required = 0u;
    assert(hyr_bezier_cubic(control, 4u, points, 5u, &required) == HYR_OK);
    assert(required == 5u);
    assert(points[0].x == 0 && points[0].y == 0);
    assert(points[2].x == 32768 && points[2].y == 49152);
    assert(points[4].x == 65536 && points[4].y == 0);
    HyrPoint2 aliased[5] = {control[0], control[1], control[2], control[3], {0, 0}};
    assert(hyr_bezier_cubic(aliased, 4u, aliased, 5u, &required) == HYR_OK);
    assert(aliased[0].x == 0 && aliased[4].x == 65536);
    assert(hyr_bezier_cubic(control, 4u, points, 4u, &required) == HYR_BUFFER_SMALL);
}

static void test_material_descriptor_validation(void) {
    const HyrMaterialPass passes[2] = {
        {1u, 7u, 0u, (uint8_t)HYR_BLEND_SOURCE_OVER, 0u, 0u},
        {2u, 7u, 1u, (uint8_t)HYR_BLEND_ADD, 0u, 0u}
    };
    const HyrMaterialScript script = {passes, 2u};
    assert(hyr_material_script_validate(&script) == HYR_OK);
    const HyrMaterialPass bad[2] = {
        {1u, 7u, 1u, (uint8_t)HYR_BLEND_SOURCE_OVER, 0u, 0u},
        {1u, 7u, 0u, (uint8_t)HYR_BLEND_ADD, 0u, 0u}
    };
    const HyrMaterialScript invalid = {bad, 2u};
    assert(hyr_material_script_validate(&invalid) == HYR_INVALID);
}

static void test_fixed_point_and_trigonometry(void) {
    int32_t result = 0;
    assert(hyr_q16_add(HYR_Q16_ONE, HYR_Q16_ONE, &result) == HYR_OK);
    assert(result == 2 * HYR_Q16_ONE);
    assert(hyr_q16_mul(2 * HYR_Q16_ONE, 3 * HYR_Q16_ONE, &result) == HYR_OK);
    assert(result == 6 * HYR_Q16_ONE);
    assert(hyr_q16_div(3 * HYR_Q16_ONE, 2 * HYR_Q16_ONE, &result) == HYR_OK);
    assert(result == (3 * HYR_Q16_ONE) / 2);
    assert(hyr_q16_sqrt(4 * HYR_Q16_ONE, &result) == HYR_OK);
    assert(result == 2 * HYR_Q16_ONE);
    assert(hyr_q16_rsqrt(HYR_Q16_ONE, &result) == HYR_OK);
    assert(result == HYR_Q16_ONE);
    assert(hyr_q16_div(HYR_Q16_ONE, 0, &result) == HYR_INVALID);
    assert(hyr_q16_add(INT32_MAX, 1, &result) == HYR_OVERFLOW);
    int32_t sine = 0, cosine = 0;
    assert(hyr_sincos_turn(0u, &sine, &cosine) == HYR_OK);
    assert(sine == 0 && cosine == HYR_Q16_ONE);
    assert(hyr_sincos_turn(UINT16_C(16384), &sine, &cosine) == HYR_OK);
    assert(sine == HYR_Q16_ONE && cosine == 0);
    assert(hyr_sincos_turn(UINT16_C(32768), &sine, &cosine) == HYR_OK);
    assert(sine == 0 && cosine == -HYR_Q16_ONE);
}

static void test_software_lightmap(void) {
    uint16_t lightmap[5u * 5u];
    memset(lightmap, 0, sizeof lightmap);
    const HyrLight2D light = {2, 2, 2, UINT16_MAX};
    assert(hyr_lightmap_accumulate(lightmap, 5u, 5u, 5u, &light) == HYR_OK);
    assert(lightmap[2u * 5u + 2u] == UINT16_MAX);
    assert(lightmap[0] == 0u);
    assert(hyr_lightmap_accumulate(lightmap, 5u, 5u, 4u, &light) == HYR_INVALID);
}

static void test_asset_and_frame_budget_contracts(void) {
    const HyrAssetDescriptor asset = {11u, 4096u, 2u,
        (uint32_t)HYR_ASSET_SPRITE, 64u, 64u, 1u};
    assert(hyr_asset_descriptor_validate(&asset) == HYR_OK);
    HyrAssetDescriptor invalid = asset;
    invalid.generation = 0u;
    assert(hyr_asset_descriptor_validate(&invalid) == HYR_INVALID);
    HyrFrameBudget budget;
    assert(hyr_frame_budget_init(&budget, UINT64_C(16666667)) == HYR_OK);
    assert(hyr_frame_budget_record(&budget, UINT64_C(10000000)) == HYR_OK);
    assert(hyr_frame_budget_record(&budget, UINT64_C(20000000)) == HYR_OK);
    assert(budget.frames == 2u && budget.over_budget == 1u);
    assert(budget.maximum_ns == UINT64_C(20000000));
    assert(hyr_frame_budget_init(&budget, 0u) == HYR_INVALID);
}

int main(void) {
    test_catalogue_and_offline_policy();
    test_dirty_tile_invalidation();
    test_grid_raycast();
    test_bsp_front_to_back_and_cycle_rejection();
    test_visplane_span_merge();
    test_pvs_transitive_visibility();
    test_generation_aware_resource_cache();
    test_triangle_spans_and_four_lane_fill();
    test_bezier_tessellation();
    test_material_descriptor_validation();
    test_fixed_point_and_trigonometry();
    test_software_lightmap();
    test_asset_and_frame_budget_contracts();
    puts("HYR Carmack-era technique tests: PASS");
    return 0;
}
