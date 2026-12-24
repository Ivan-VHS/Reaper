#include "hyr/techniques.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define Q16_ONE INT64_C(65536)
#define Q16_HALF INT64_C(32768)
#define BSP_NONE UINT16_MAX

static const HyrTechniqueInfo TECHNIQUES[35] = {
    {HYR_TECH_ADAPTIVE_TILES, HYR_TECH_ADAPTED, "adaptive-tile-refresh", "hyr_dirty_tiles_mark/pop"},
    {HYR_TECH_RAYCAST_25D, HYR_TECH_ADAPTED, "raycasting-2-5d", "hyr_raycast_grid"},
    {HYR_TECH_BSP_ORDER, HYR_TECH_ADAPTED, "bsp-trees", "hyr_bsp_front_to_back"},
    {HYR_TECH_VISPLANE_MERGE, HYR_TECH_ADAPTED, "visplanes", "hyr_visplane_merge"},
    {HYR_TECH_PVS_BITSETS, HYR_TECH_ADAPTED, "pvs-bitsets", "hyr_pvs_build/visible"},
    {HYR_TECH_SURFACE_CACHE, HYR_TECH_ADAPTED, "surface-caching", "hyr_resource_cache_*"},
    {HYR_TECH_SCANLINE_SPANS, HYR_TECH_IMPLEMENTED, "span-buffering", "hyr_triangle_spans/fill_spans"},
    {HYR_TECH_BEZIER_CURVES, HYR_TECH_IMPLEMENTED, "bezier-patches", "hyr_bezier_cubic"},
    {HYR_TECH_MATERIAL_PASSES, HYR_TECH_DESCRIPTOR_ONLY, "shader-scripts", "hyr_material_script_validate"},
    {HYR_TECH_STENCIL_SHADOWS, HYR_TECH_HOST_BACKEND_ONLY, "stencil-shadows-zfail", "no stencil/depth provider in HYR software renderer"},
    {HYR_TECH_FAST_RSQRT, HYR_TECH_IMPLEMENTED, "fast-inverse-square-root", "hyr_q16_rsqrt"},
    {HYR_TECH_FIXED_POINT, HYR_TECH_IMPLEMENTED, "fixed-point-math", "hyr_q16_add/mul/div/sqrt"},
    {HYR_TECH_SPAN_UNROLL, HYR_TECH_IMPLEMENTED, "unrolled-draw-loops", "four-pixel span fill with scalar tail"},
    {HYR_TECH_SELF_MODIFYING_CODE, HYR_TECH_DISABLED_UNSAFE, "self-modifying-assembly", "disabled: immutable code and W^X policy"},
    {HYR_TECH_TRIG_LUT, HYR_TECH_IMPLEMENTED, "lookup-trig-tables", "hyr_sincos_turn"},
    {HYR_TECH_DETERMINISTIC_STATE, HYR_TECH_EXISTING_CORE, "deterministic-gamestate", "hyr_advance + hyr_world_state_hash"},
    {HYR_TECH_VIRTUAL_PAGES, HYR_TECH_ADAPTED, "virtual-texturing", "generation-aware bounded resource/page cache"},
    {HYR_TECH_2D_LIGHTING, HYR_TECH_ADAPTED, "unified-per-pixel-lighting", "hyr_lightmap_accumulate"},
    {HYR_TECH_CLIENT_PREDICTION, HYR_TECH_DISABLED_OFFLINE, "client-side-prediction", "offline profile: networking absent"},
    {HYR_TECH_DELTA_COMPRESSION, HYR_TECH_DISABLED_OFFLINE, "delta-compression", "offline profile: snapshot transport absent"},
    {HYR_TECH_UDP_CHANNEL, HYR_TECH_DISABLED_OFFLINE, "udp-unreliable-channel", "offline profile: no socket or transport API"},
    {HYR_TECH_SNAPSHOT_INTERPOLATION, HYR_TECH_DISABLED_OFFLINE, "snapshot-interpolation", "offline profile: no remote snapshots"},
    {HYR_TECH_SERVER_AUTHORITY, HYR_TECH_DISABLED_OFFLINE, "server-authority", "offline profile: no client/server authority"},
    {HYR_TECH_SERVER_BROWSER, HYR_TECH_DISABLED_OFFLINE, "master-server-browser", "offline profile: no remote discovery"},
    {HYR_TECH_PURE_SLICES, HYR_TECH_ENGINEERING_PRACTICE, "pure-functional-slices", "caller-owned state; no hidden engine globals"},
    {HYR_TECH_LINEAR_HOT_PATHS, HYR_TECH_ENGINEERING_PRACTICE, "inlined-linear-code", "measured direct span and tile loops"},
    {HYR_TECH_STATIC_ANALYSIS, HYR_TECH_ENGINEERING_PRACTICE, "static-analysis-strict", "strict warnings on the HYR target"},
    {HYR_TECH_INVARIANT_CHECKS, HYR_TECH_IMPLEMENTED, "assert-everything", "bounds, generations and capacity validation"},
    {HYR_TECH_DATA_ASSETS, HYR_TECH_IMPLEMENTED, "data-driven-assets", "hyr_asset_descriptor_validate"},
    {HYR_TECH_OPEN_SOURCE, HYR_TECH_ENGINEERING_PRACTICE, "open-source-legacy", "public C17 source, build and test contract"},
    {HYR_TECH_TIMEWARP, HYR_TECH_NOT_APPLICABLE, "asynchronous-timewarp", "no VR compositor or pose provider"},
    {HYR_TECH_STEREO, HYR_TECH_NOT_APPLICABLE, "single-pass-stereo", "2D offline runtime has no stereo device target"},
    {HYR_TECH_LATENCY_BUDGET, HYR_TECH_IMPLEMENTED, "latency-first-budget", "hyr_frame_budget_record"},
    {HYR_TECH_FAST_ITERATION, HYR_TECH_ENGINEERING_PRACTICE, "simple-tools-fast-iter", "standalone CMake + CTest regression target"},
    {HYR_TECH_MEASURED_FIX, HYR_TECH_ENGINEERING_PRACTICE, "pragmatic-engineering", "explicit measurements and bounded contracts"}
};

const HyrTechniqueInfo *hyr_technique_catalog(size_t *count) {
    if (count != NULL) *count = sizeof TECHNIQUES / sizeof TECHNIQUES[0];
    return TECHNIQUES;
}

int hyr_technique_allowed_offline(HyrTechniqueId id) {
    if (id < HYR_TECH_ADAPTIVE_TILES || id > HYR_TECH_MEASURED_FIX) return 0;
    if (id == HYR_TECH_STENCIL_SHADOWS || id == HYR_TECH_SELF_MODIFYING_CODE ||
        (id >= HYR_TECH_CLIENT_PREDICTION && id <= HYR_TECH_SERVER_BROWSER) ||
        id == HYR_TECH_TIMEWARP || id == HYR_TECH_STEREO) return 0;
    return 1;
}

/* C35-01: dirty-tile invalidation. */
static int bit_is_set(const uint64_t *bits, size_t index) {
    const size_t word = index / 64u;
    const unsigned shift = (unsigned)(index % 64u);
    return (bits[word] & (UINT64_C(1) << shift)) != 0u;
}

HyrStatus hyr_dirty_tiles_init(HyrDirtyTiles *set, uint32_t width,
    uint32_t height, uint32_t tile_size) {
    if (set == NULL || width == 0u || height == 0u || tile_size == 0u ||
        width > 32768u || height > 32768u) return HYR_INVALID;
    const uint32_t tiles_x = width / tile_size + (width % tile_size != 0u ? 1u : 0u);
    const uint32_t tiles_y = height / tile_size + (height % tile_size != 0u ? 1u : 0u);
    if ((uint64_t)tiles_x * (uint64_t)tiles_y > HYR_TECH_MAX_TILES) return HYR_CAPACITY;
    memset(set, 0, sizeof *set);
    set->width = width;
    set->height = height;
    set->tile_size = tile_size;
    set->tiles_x = tiles_x;
    set->tiles_y = tiles_y;
    return HYR_OK;
}

HyrStatus hyr_dirty_tiles_mark(HyrDirtyTiles *set, HyrRectI rectangle) {
    if (set == NULL || set->width == 0u || set->height == 0u ||
        set->tile_size == 0u || rectangle.width < 0 || rectangle.height < 0) return HYR_INVALID;
    if (rectangle.width == 0 || rectangle.height == 0) return HYR_OK;

    const int64_t right = (int64_t)rectangle.x + (int64_t)rectangle.width;
    const int64_t bottom = (int64_t)rectangle.y + (int64_t)rectangle.height;
    const int64_t left = rectangle.x < 0 ? 0 : rectangle.x;
    const int64_t top = rectangle.y < 0 ? 0 : rectangle.y;
    const int64_t clipped_right = right > (int64_t)set->width ? (int64_t)set->width : right;
    const int64_t clipped_bottom = bottom > (int64_t)set->height ? (int64_t)set->height : bottom;
    if (left >= clipped_right || top >= clipped_bottom) return HYR_OK;

    const uint32_t first_x = (uint32_t)left / set->tile_size;
    const uint32_t first_y = (uint32_t)top / set->tile_size;
    const uint32_t last_x = (uint32_t)(clipped_right - 1) / set->tile_size;
    const uint32_t last_y = (uint32_t)(clipped_bottom - 1) / set->tile_size;
    for (uint32_t ty = first_y; ty <= last_y; ++ty) {
        for (uint32_t tx = first_x; tx <= last_x; ++tx) {
            const size_t index = (size_t)ty * (size_t)set->tiles_x + (size_t)tx;
            const size_t word = index / 64u;
            const unsigned shift = (unsigned)(index % 64u);
            const uint64_t mask = UINT64_C(1) << shift;
            if ((set->bits[word] & mask) == 0u) {
                set->bits[word] |= mask;
                ++set->dirty_count;
            }
        }
    }
    return HYR_OK;
}

HyrStatus hyr_dirty_tiles_pop(HyrDirtyTiles *set, HyrRectI *tile) {
    if (set == NULL || tile == NULL || set->tile_size == 0u) return HYR_INVALID;
    if (set->dirty_count == 0u) return HYR_STALE;
    const size_t total = (size_t)set->tiles_x * (size_t)set->tiles_y;
    for (size_t index = 0u; index < total; ++index) {
        if (bit_is_set(set->bits, index)) {
            const size_t tx = index % (size_t)set->tiles_x;
            const size_t ty = index / (size_t)set->tiles_x;
            const uint32_t x = (uint32_t)(tx * (size_t)set->tile_size);
            const uint32_t y = (uint32_t)(ty * (size_t)set->tile_size);
            const uint32_t remaining_w = set->width - x;
            const uint32_t remaining_h = set->height - y;
            const uint32_t w = remaining_w < set->tile_size ? remaining_w : set->tile_size;
            const uint32_t h = remaining_h < set->tile_size ? remaining_h : set->tile_size;
            const size_t word = index / 64u;
            const unsigned shift = (unsigned)(index % 64u);
            set->bits[word] &= ~(UINT64_C(1) << shift);
            --set->dirty_count;
            *tile = (HyrRectI){(int32_t)x, (int32_t)y, (int32_t)w, (int32_t)h};
            return HYR_OK;
        }
    }
    return HYR_INVALID;
}

void hyr_dirty_tiles_clear(HyrDirtyTiles *set) {
    if (set != NULL) {
        memset(set->bits, 0, sizeof set->bits);
        set->dirty_count = 0u;
    }
}

/* C35-02: fixed-point grid DDA. */
static int64_t floor_div_i64(int64_t numerator, int64_t denominator) {
    int64_t quotient = numerator / denominator;
    const int64_t remainder = numerator % denominator;
    if (remainder < 0) --quotient;
    return quotient;
}

HyrStatus hyr_raycast_grid(const HyrGridView *grid, int32_t origin_x,
    int32_t origin_y, int32_t direction_x, int32_t direction_y,
    int32_t max_distance, uint32_t max_steps, HyrRayHit *hit) {
    if (grid == NULL || hit == NULL || grid->cells == NULL || grid->width == 0u ||
        grid->height == 0u || grid->width > 4096u || grid->height > 4096u ||
        grid->cell_size <= 0 || max_distance <= 0 || max_steps == 0u ||
        max_steps > 8192u || (direction_x == 0 && direction_y == 0)) return HYR_INVALID;
    const uint64_t cells = (uint64_t)grid->width * (uint64_t)grid->height;
    if (cells != (uint64_t)grid->cell_count) return HYR_INVALID;

    *hit = (HyrRayHit){0u, 0u, 0u, 0, 0u, 0u};
    const int64_t cell = grid->cell_size;
    int64_t map_x = floor_div_i64(origin_x, cell);
    int64_t map_y = floor_div_i64(origin_y, cell);
    if (map_x < 0 || map_y < 0 || map_x >= (int64_t)grid->width ||
        map_y >= (int64_t)grid->height) return HYR_OK;

    const size_t start_index = (size_t)map_y * (size_t)grid->width + (size_t)map_x;
    if (grid->cells[start_index] != 0u) {
        hit->cell_x = (uint32_t)map_x;
        hit->cell_y = (uint32_t)map_y;
        hit->material = grid->cells[start_index];
        return HYR_OK;
    }

    const int step_x = direction_x > 0 ? 1 : (direction_x < 0 ? -1 : 0);
    const int step_y = direction_y > 0 ? 1 : (direction_y < 0 ? -1 : 0);
    const int64_t abs_dx = direction_x < 0 ? -(int64_t)direction_x : (int64_t)direction_x;
    const int64_t abs_dy = direction_y < 0 ? -(int64_t)direction_y : (int64_t)direction_y;
    const int64_t delta_x = step_x == 0 ? INT64_MAX : (cell * Q16_ONE) / abs_dx;
    const int64_t delta_y = step_y == 0 ? INT64_MAX : (cell * Q16_ONE) / abs_dy;
    int64_t next_x = INT64_MAX;
    int64_t next_y = INT64_MAX;
    if (step_x > 0) {
        const int64_t boundary = (map_x + INT64_C(1)) * cell;
        next_x = ((boundary - (int64_t)origin_x) * Q16_ONE) / direction_x;
    } else if (step_x < 0) {
        const int64_t boundary = map_x * cell;
        next_x = ((boundary - (int64_t)origin_x) * Q16_ONE) / direction_x;
    }
    if (step_y > 0) {
        const int64_t boundary = (map_y + INT64_C(1)) * cell;
        next_y = ((boundary - (int64_t)origin_y) * Q16_ONE) / direction_y;
    } else if (step_y < 0) {
        const int64_t boundary = map_y * cell;
        next_y = ((boundary - (int64_t)origin_y) * Q16_ONE) / direction_y;
    }

    for (uint32_t step = 1u; step <= max_steps; ++step) {
        uint8_t side = 0u;
        int64_t distance = 0;
        if (next_x <= next_y) {
            distance = next_x;
            next_x += delta_x;
            map_x += (int64_t)step_x;
            side = 0u;
        } else {
            distance = next_y;
            next_y += delta_y;
            map_y += (int64_t)step_y;
            side = 1u;
        }
        if (distance < 0 || distance > max_distance) return HYR_OK;
        if (map_x < 0 || map_y < 0 || map_x >= (int64_t)grid->width ||
            map_y >= (int64_t)grid->height) return HYR_OK;
        const size_t index = (size_t)map_y * (size_t)grid->width + (size_t)map_x;
        if (grid->cells[index] != 0u) {
            hit->cell_x = (uint32_t)map_x;
            hit->cell_y = (uint32_t)map_y;
            hit->steps = step;
            hit->distance = (int32_t)distance;
            hit->side = side;
            hit->material = grid->cells[index];
            return HYR_OK;
        }
    }
    return HYR_OK;
}

/* C35-03: bounded, deterministic BSP traversal. */
typedef struct HyrBspWalk {
    const HyrBspNode *nodes;
    size_t node_count;
    int32_t camera_x, camera_y;
    uint8_t visited[HYR_TECH_MAX_BSP_NODES];
    uint16_t *output;
    size_t written;
} HyrBspWalk;

static HyrStatus bsp_visit(HyrBspWalk *walk, uint16_t index, size_t depth) {
    if (index >= walk->node_count || depth >= walk->node_count) return HYR_INVALID;
    if (walk->visited[index] != 0u) return HYR_INVALID;
    walk->visited[index] = 1u;
    const HyrBspNode *node = &walk->nodes[index];
    if (node->is_leaf == 1u) {
        if (walk->output != NULL) walk->output[walk->written] = node->leaf_id;
        ++walk->written;
        return HYR_OK;
    }
    if (node->is_leaf != 0u || node->split_axis > 1u ||
        node->front_child == BSP_NONE || node->back_child == BSP_NONE ||
        node->front_child == node->back_child) return HYR_INVALID;
    const int32_t camera = node->split_axis == 0u ? walk->camera_x : walk->camera_y;
    const uint16_t near_child = camera >= node->split_q16 ? node->front_child : node->back_child;
    const uint16_t far_child = camera >= node->split_q16 ? node->back_child : node->front_child;
    HyrStatus status = bsp_visit(walk, near_child, depth + 1u);
    if (status != HYR_OK) return status;
    return bsp_visit(walk, far_child, depth + 1u);
}

HyrStatus hyr_bsp_front_to_back(const HyrBspNode *nodes, size_t node_count,
    uint16_t root, int32_t camera_x, int32_t camera_y,
    uint16_t *leaf_ids, size_t capacity, size_t *required) {
    if (required == NULL || nodes == NULL || node_count == 0u ||
        node_count > HYR_TECH_MAX_BSP_NODES || root >= node_count ||
        (leaf_ids == NULL && capacity != 0u)) return HYR_INVALID;
    HyrBspWalk probe;
    memset(&probe, 0, sizeof probe);
    probe.nodes = nodes;
    probe.node_count = node_count;
    probe.camera_x = camera_x;
    probe.camera_y = camera_y;
    HyrStatus status = bsp_visit(&probe, root, 0u);
    if (status != HYR_OK) return status;
    *required = probe.written;
    if (probe.written > capacity || (probe.written != 0u && leaf_ids == NULL)) {
        return HYR_BUFFER_SMALL;
    }
    HyrBspWalk write;
    memset(&write, 0, sizeof write);
    write.nodes = nodes;
    write.node_count = node_count;
    write.camera_x = camera_x;
    write.camera_y = camera_y;
    write.output = leaf_ids;
    return bsp_visit(&write, root, 0u);
}

/* C35-04: stable visplane ordering and compatible-span merging. */
static int plane_span_compare(const void *left, const void *right) {
    const HyrPlaneSpan *a = (const HyrPlaneSpan *)left;
    const HyrPlaneSpan *b = (const HyrPlaneSpan *)right;
    if (a->plane_id != b->plane_id) return a->plane_id < b->plane_id ? -1 : 1;
    if (a->y != b->y) return a->y < b->y ? -1 : 1;
    if (a->x_begin != b->x_begin) return a->x_begin < b->x_begin ? -1 : 1;
    if (a->x_end != b->x_end) return a->x_end < b->x_end ? -1 : 1;
    return 0;
}

HyrStatus hyr_visplane_merge(const HyrPlaneSpan *input, size_t count,
    HyrPlaneSpan *output, size_t capacity, size_t *required) {
    if (required == NULL || count > HYR_TECH_MAX_SPANS ||
        (input == NULL && count != 0u) || (output == NULL && capacity != 0u)) return HYR_INVALID;
    HyrPlaneSpan work[HYR_TECH_MAX_SPANS];
    for (size_t i = 0u; i < count; ++i) {
        if (input[i].x_begin >= input[i].x_end) return HYR_INVALID;
        work[i] = input[i];
    }
    qsort(work, count, sizeof work[0], plane_span_compare);
    size_t merged = 0u;
    for (size_t i = 0u; i < count; ++i) {
        if (merged != 0u) {
            HyrPlaneSpan *previous = &work[merged - 1u];
            const HyrPlaneSpan *current = &work[i];
            if (previous->plane_id == current->plane_id && previous->y == current->y &&
                current->x_begin <= previous->x_end) {
                if (current->x_end > previous->x_end) previous->x_end = current->x_end;
                continue;
            }
        }
        work[merged] = work[i];
        ++merged;
    }
    *required = merged;
    if (merged > capacity || (merged != 0u && output == NULL)) return HYR_BUFFER_SMALL;
    if (merged != 0u) memcpy(output, work, merged * sizeof work[0]);
    return HYR_OK;
}

/* C35-05: bitset transitive closure. */
HyrStatus hyr_pvs_build(const uint64_t *adjacency, size_t clusters,
    uint64_t *output, size_t output_words) {
    if (adjacency == NULL || output == NULL || clusters == 0u ||
        clusters > HYR_TECH_MAX_CLUSTERS) return HYR_INVALID;
    const size_t words = (clusters + 63u) / 64u;
    const size_t needed = clusters * words;
    if (output_words < needed) return HYR_BUFFER_SMALL;
    memmove(output, adjacency, needed * sizeof output[0]);
    for (size_t row = 0u; row < clusters; ++row) {
        const size_t word = row / 64u;
        const unsigned shift = (unsigned)(row % 64u);
        output[row * words + word] |= UINT64_C(1) << shift;
    }
    const unsigned tail_bits = (unsigned)(clusters % 64u);
    if (tail_bits != 0u) {
        const uint64_t mask = (UINT64_C(1) << tail_bits) - UINT64_C(1);
        for (size_t row = 0u; row < clusters; ++row) output[row * words + words - 1u] &= mask;
    }
    for (size_t k = 0u; k < clusters; ++k) {
        const size_t kw = k / 64u;
        const uint64_t km = UINT64_C(1) << (unsigned)(k % 64u);
        const size_t source = k * words;
        for (size_t row = 0u; row < clusters; ++row) {
            const size_t target = row * words;
            if ((output[target + kw] & km) != 0u) {
                for (size_t word = 0u; word < words; ++word) {
                    output[target + word] |= output[source + word];
                }
            }
        }
    }
    return HYR_OK;
}

int hyr_pvs_visible(const uint64_t *pvs, size_t clusters,
    size_t words_per_row, size_t from, size_t to) {
    if (pvs == NULL || clusters == 0u || clusters > HYR_TECH_MAX_CLUSTERS ||
        words_per_row != (clusters + 63u) / 64u || from >= clusters || to >= clusters) return 0;
    const size_t word = to / 64u;
    const unsigned shift = (unsigned)(to % 64u);
    return (pvs[from * words_per_row + word] & (UINT64_C(1) << shift)) != 0u;
}

/* C35-06/C35-17: surface and virtual-page cache share one explicit policy. */
void hyr_resource_cache_init(HyrResourceCache *cache) {
    if (cache != NULL) memset(cache, 0, sizeof *cache);
}

HyrStatus hyr_resource_cache_find(HyrResourceCache *cache, uint64_t key,
    uint32_t generation, uint32_t *resource_index) {
    if (cache == NULL || key == 0u || generation == 0u || resource_index == NULL) return HYR_INVALID;
    if (cache->clock == UINT64_MAX) return HYR_OVERFLOW;
    ++cache->clock;
    for (size_t i = 0u; i < HYR_TECH_MAX_CACHE_ENTRIES; ++i) {
        HyrCacheEntry *entry = &cache->entries[i];
        if (entry->valid == 1u && entry->key == key && entry->generation == generation) {
            entry->last_used = cache->clock;
            *resource_index = entry->resource_index;
            if (cache->hits != UINT64_MAX) ++cache->hits;
            return HYR_OK;
        }
    }
    if (cache->misses != UINT64_MAX) ++cache->misses;
    return HYR_STALE;
}

HyrStatus hyr_resource_cache_insert(HyrResourceCache *cache, uint64_t key,
    uint32_t generation, uint32_t resource_index, uint64_t *evicted_key) {
    if (cache == NULL || key == 0u || generation == 0u) return HYR_INVALID;
    if (cache->clock == UINT64_MAX) return HYR_OVERFLOW;
    ++cache->clock;
    size_t selected = HYR_TECH_MAX_CACHE_ENTRIES;
    uint64_t oldest = UINT64_MAX;
    for (size_t i = 0u; i < HYR_TECH_MAX_CACHE_ENTRIES; ++i) {
        const HyrCacheEntry *entry = &cache->entries[i];
        if (entry->valid == 1u && entry->key == key && entry->generation == generation) {
            selected = i;
            break;
        }
        if (entry->valid != 1u) {
            selected = i;
            break;
        }
        if (entry->last_used < oldest) {
            oldest = entry->last_used;
            selected = i;
        }
    }
    if (selected == HYR_TECH_MAX_CACHE_ENTRIES) return HYR_INVALID;
    HyrCacheEntry *entry = &cache->entries[selected];
    if (evicted_key != NULL) *evicted_key = entry->valid == 1u ? entry->key : 0u;
    if (entry->valid == 1u && (entry->key != key || entry->generation != generation) &&
        cache->evictions != UINT64_MAX) ++cache->evictions;
    *entry = (HyrCacheEntry){key, cache->clock, generation, resource_index, 1u};
    return HYR_OK;
}

void hyr_resource_cache_invalidate(HyrResourceCache *cache, uint64_t key,
    uint32_t generation) {
    if (cache == NULL || key == 0u || generation == 0u) return;
    for (size_t i = 0u; i < HYR_TECH_MAX_CACHE_ENTRIES; ++i) {
        HyrCacheEntry *entry = &cache->entries[i];
        if (entry->valid == 1u && entry->key == key && entry->generation == generation) {
            entry->valid = 0u;
            entry->key = 0u;
            entry->generation = 0u;
            entry->resource_index = 0u;
            entry->last_used = 0u;
        }
    }
}

/* C35-07: pixel-center triangle spans with top-inclusive/bottom-exclusive edges. */
static int64_t ceil_q16(int64_t value) {
    const int64_t quotient = value / Q16_ONE;
    const int64_t remainder = value % Q16_ONE;
    return remainder > 0 ? quotient + INT64_C(1) : quotient;
}

static int edge_intersection(const HyrPoint2 *a, const HyrPoint2 *b,
    int32_t row, int64_t *x_q16) {
    if (a->y == b->y) return 0;
    const HyrPoint2 *top = a;
    const HyrPoint2 *bottom = b;
    if (top->y > bottom->y) {
        top = b;
        bottom = a;
    }
    const int64_t sample_y2 = (int64_t)row * INT64_C(2) + INT64_C(1);
    if (sample_y2 < (int64_t)top->y * INT64_C(2) ||
        sample_y2 >= (int64_t)bottom->y * INT64_C(2)) return 0;
    const int64_t dx = (int64_t)bottom->x - (int64_t)top->x;
    const int64_t dy = (int64_t)bottom->y - (int64_t)top->y;
    const int64_t offset2 = sample_y2 - (int64_t)top->y * INT64_C(2);
    *x_q16 = (int64_t)top->x * Q16_ONE + (dx * offset2 * Q16_HALF) / dy;
    return 1;
}

static int triangle_span_at(const HyrPoint2 vertices[3], uint32_t width,
    int32_t row, HyrSpan *span) {
    int64_t intersections[3] = {0, 0, 0};
    size_t count = 0u;
    for (size_t edge = 0u; edge < 3u; ++edge) {
        const size_t next = edge == 2u ? 0u : edge + 1u;
        int64_t value = 0;
        if (edge_intersection(&vertices[edge], &vertices[next], row, &value)) {
            intersections[count] = value;
            ++count;
        }
    }
    if (count < 2u) return 0;
    int64_t left = intersections[0];
    int64_t right = intersections[1];
    if (left > right) {
        const int64_t temporary = left;
        left = right;
        right = temporary;
    }
    for (size_t i = 2u; i < count; ++i) {
        if (intersections[i] < left) left = intersections[i];
        if (intersections[i] > right) right = intersections[i];
    }
    int64_t begin = ceil_q16(left - Q16_HALF);
    int64_t end = ceil_q16(right - Q16_HALF);
    if (begin < 0) begin = 0;
    if (end > (int64_t)width) end = (int64_t)width;
    if (begin >= end) return 0;
    *span = (HyrSpan){row, (int32_t)begin, (int32_t)end};
    return 1;
}

HyrStatus hyr_triangle_spans(const HyrPoint2 vertices[3],
    uint32_t width, uint32_t height, HyrSpan *spans, size_t capacity,
    size_t *required, HyrSpanReport *report) {
    if (report != NULL) *report = (HyrSpanReport){0u, 0u};
    if (vertices == NULL || required == NULL || width == 0u || height == 0u ||
        width > 32768u || height > 32768u || (spans == NULL && capacity != 0u)) return HYR_INVALID;
    HyrPoint2 points[3] = {vertices[0], vertices[1], vertices[2]};
    int32_t minimum_y = points[0].y;
    int32_t maximum_y = points[0].y;
    for (size_t i = 0u; i < 3u; ++i) {
        if (points[i].x < -32768 || points[i].x > 32768 ||
            points[i].y < -32768 || points[i].y > 32768) return HYR_INVALID;
        if (points[i].y < minimum_y) minimum_y = points[i].y;
        if (points[i].y > maximum_y) maximum_y = points[i].y;
    }
    const int32_t first = minimum_y < 0 ? 0 : minimum_y;
    const int32_t last = maximum_y > (int32_t)height ? (int32_t)height : maximum_y;
    if (first >= last) {
        *required = 0u;
        return HYR_OK;
    }
    size_t count = 0u;
    for (int32_t row = first; row < last; ++row) {
        HyrSpan ignored = {0, 0, 0};
        if (triangle_span_at(points, width, row, &ignored)) ++count;
    }
    *required = count;
    if (report != NULL) report->rows_tested = (size_t)(last - first);
    if (count > capacity || (count != 0u && spans == NULL)) return HYR_BUFFER_SMALL;
    size_t written = 0u;
    for (int32_t row = first; row < last; ++row) {
        HyrSpan span = {0, 0, 0};
        if (triangle_span_at(points, width, row, &span)) {
            spans[written] = span;
            ++written;
        }
    }
    if (report != NULL) report->spans_written = written;
    return HYR_OK;
}

static uint32_t blend_argb(uint32_t destination, uint32_t source) {
    const uint32_t source_alpha = source >> 24u;
    const uint32_t destination_alpha = destination >> 24u;
    const uint32_t inverse = 255u - source_alpha;
    const uint32_t output_alpha = source_alpha + (destination_alpha * inverse + 127u) / 255u;
    if (output_alpha == 0u) return 0u;
    const uint32_t red_premultiplied = ((source >> 16u) & 255u) * source_alpha +
        ((((destination >> 16u) & 255u) * destination_alpha * inverse + 127u) / 255u);
    const uint32_t green_premultiplied = ((source >> 8u) & 255u) * source_alpha +
        ((((destination >> 8u) & 255u) * destination_alpha * inverse + 127u) / 255u);
    const uint32_t blue_premultiplied = (source & 255u) * source_alpha +
        (((destination & 255u) * destination_alpha * inverse + 127u) / 255u);
    const uint32_t red = (red_premultiplied + output_alpha / 2u) / output_alpha;
    const uint32_t green = (green_premultiplied + output_alpha / 2u) / output_alpha;
    const uint32_t blue = (blue_premultiplied + output_alpha / 2u) / output_alpha;
    return (output_alpha << 24u) | (red << 16u) | (green << 8u) | blue;
}

static int surface_valid(HyrSurface surface) {
    if (surface.pixels == NULL || surface.width == 0u || surface.height == 0u ||
        surface.width > 16384u || surface.height > 16384u ||
        surface.pitch_pixels < surface.width) return 0;
    if ((size_t)surface.pitch_pixels > SIZE_MAX / (size_t)surface.height) return 0;
    const size_t pixels = (size_t)surface.pitch_pixels * (size_t)surface.height;
    return pixels <= surface.buffer_bytes / sizeof(uint32_t);
}

HyrStatus hyr_fill_spans(HyrSurface surface, const HyrSpan *spans,
    size_t count, uint32_t argb) {
    if (!surface_valid(surface) || (spans == NULL && count != 0u) ||
        count > HYR_TECH_MAX_SPANS) return HYR_INVALID;
    for (size_t i = 0u; i < count; ++i) {
        if (spans[i].y < 0 || spans[i].y >= (int32_t)surface.height ||
            spans[i].x_begin < 0 || spans[i].x_end < spans[i].x_begin ||
            spans[i].x_end > (int32_t)surface.width) return HYR_INVALID;
    }
    for (size_t i = 0u; i < count; ++i) {
        uint32_t *pixel = surface.pixels +
            (size_t)spans[i].y * (size_t)surface.pitch_pixels + (size_t)spans[i].x_begin;
        int32_t remaining = spans[i].x_end - spans[i].x_begin;
        while (remaining >= 4) {
            pixel[0] = blend_argb(pixel[0], argb);
            pixel[1] = blend_argb(pixel[1], argb);
            pixel[2] = blend_argb(pixel[2], argb);
            pixel[3] = blend_argb(pixel[3], argb);
            pixel += 4;
            remaining -= 4;
        }
        while (remaining > 0) {
            *pixel = blend_argb(*pixel, argb);
            ++pixel;
            --remaining;
        }
    }
    return HYR_OK;
}

/* C35-08: de Casteljau avoids large cubic Bernstein intermediates. */
static HyrStatus q16_lerp(int32_t a, int32_t b, uint32_t t, int32_t *out) {
    const int64_t delta = (int64_t)b - (int64_t)a;
    const int64_t value = (int64_t)a + (delta * (int64_t)t) / Q16_ONE;
    if (value < INT32_MIN || value > INT32_MAX) return HYR_OVERFLOW;
    *out = (int32_t)value;
    return HYR_OK;
}

static HyrStatus point_lerp(HyrPoint2 a, HyrPoint2 b, uint32_t t, HyrPoint2 *out) {
    HyrStatus status = q16_lerp(a.x, b.x, t, &out->x);
    if (status != HYR_OK) return status;
    return q16_lerp(a.y, b.y, t, &out->y);
}

HyrStatus hyr_bezier_cubic(const HyrPoint2 control[4], uint32_t segments,
    HyrPoint2 *output, size_t capacity, size_t *required) {
    if (control == NULL || required == NULL || segments == 0u ||
        segments > HYR_TECH_MAX_BEZIER_SEGMENTS || (output == NULL && capacity != 0u)) return HYR_INVALID;
    const HyrPoint2 points[4] = {control[0], control[1], control[2], control[3]};
    const size_t count = (size_t)segments + 1u;
    *required = count;
    if (capacity < count || output == NULL) return HYR_BUFFER_SMALL;
    for (uint32_t step = 0u; step <= segments; ++step) {
        const uint32_t t = (uint32_t)(((uint64_t)step * UINT64_C(65536)) / segments);
        HyrPoint2 a, b, c, d, e, point;
        HyrStatus status = point_lerp(points[0], points[1], t, &a);
        if (status != HYR_OK) return status;
        status = point_lerp(points[1], points[2], t, &b);
        if (status != HYR_OK) return status;
        status = point_lerp(points[2], points[3], t, &c);
        if (status != HYR_OK) return status;
        status = point_lerp(a, b, t, &d);
        if (status != HYR_OK) return status;
        status = point_lerp(b, c, t, &e);
        if (status != HYR_OK) return status;
        status = point_lerp(d, e, t, &point);
        if (status != HYR_OK) return status;
        output[step] = point;
    }
    return HYR_OK;
}

/* C35-09: declarative material metadata validation only. */
HyrStatus hyr_material_script_validate(const HyrMaterialScript *script) {
    if (script == NULL || script->passes == NULL || script->count == 0u ||
        script->count > HYR_TECH_MAX_MATERIAL_PASSES) return HYR_INVALID;
    uint8_t previous_stage = 0u;
    for (size_t i = 0u; i < script->count; ++i) {
        const HyrMaterialPass *pass = &script->passes[i];
        if (pass->pipeline_id == 0u || pass->resource_generation == 0u ||
            pass->stage > 3u || pass->blend_mode > (uint8_t)HYR_BLEND_REPLACE ||
            (pass->flags & (uint8_t)~UINT8_C(3)) != 0u || pass->reserved != 0u ||
            (i != 0u && pass->stage < previous_stage)) return HYR_INVALID;
        for (size_t earlier = 0u; earlier < i; ++earlier) {
            if (script->passes[earlier].pipeline_id == pass->pipeline_id) return HYR_INVALID;
        }
        previous_stage = pass->stage;
    }
    return HYR_OK;
}

/* C35-11/C35-12: checked fixed-point arithmetic. */
HyrStatus hyr_q16_add(int32_t left, int32_t right, int32_t *output) {
    if (output == NULL) return HYR_INVALID;
    const int64_t result = (int64_t)left + (int64_t)right;
    if (result < INT32_MIN || result > INT32_MAX) return HYR_OVERFLOW;
    *output = (int32_t)result;
    return HYR_OK;
}

HyrStatus hyr_q16_mul(int32_t left, int32_t right, int32_t *output) {
    if (output == NULL) return HYR_INVALID;
    const int64_t result = ((int64_t)left * (int64_t)right) / Q16_ONE;
    if (result < INT32_MIN || result > INT32_MAX) return HYR_OVERFLOW;
    *output = (int32_t)result;
    return HYR_OK;
}

HyrStatus hyr_q16_div(int32_t numerator, int32_t denominator, int32_t *output) {
    if (output == NULL || denominator == 0) return HYR_INVALID;
    const int64_t result = ((int64_t)numerator * Q16_ONE) / denominator;
    if (result < INT32_MIN || result > INT32_MAX) return HYR_OVERFLOW;
    *output = (int32_t)result;
    return HYR_OK;
}

static uint64_t integer_sqrt_u64(uint64_t value) {
    uint64_t result = 0u;
    uint64_t bit = UINT64_C(1) << 62u;
    while (bit > value) bit >>= 2u;
    while (bit != 0u) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1u) + bit;
        } else {
            result >>= 1u;
        }
        bit >>= 2u;
    }
    return result;
}

HyrStatus hyr_q16_sqrt(int32_t value, int32_t *output) {
    if (output == NULL || value < 0) return HYR_INVALID;
    const uint64_t radicand = (uint64_t)(uint32_t)value << 16u;
    const uint64_t root = integer_sqrt_u64(radicand);
    if (root > (uint64_t)INT32_MAX) return HYR_OVERFLOW;
    *output = (int32_t)root;
    return HYR_OK;
}

HyrStatus hyr_q16_rsqrt(int32_t value, int32_t *output) {
    if (output == NULL || value <= 0) return HYR_INVALID;
    const uint64_t radicand = (uint64_t)(uint32_t)value << 16u;
    const uint64_t root = integer_sqrt_u64(radicand);
    if (root == 0u) return HYR_INVALID;
    const uint64_t reciprocal = (UINT64_C(1) << 32u) / root;
    if (reciprocal > (uint64_t)INT32_MAX) return HYR_OVERFLOW;
    *output = (int32_t)reciprocal;
    return HYR_OK;
}

/* C35-15: compact quarter-wave table, linearly interpolated on 16-bit turns. */
static const int32_t SINE_QUARTER[65] = {
    0,1608,3216,4821,6424,8022,9616,11204,12785,14359,15924,17479,19024,
    20557,22078,23586,25080,26558,28020,29466,30893,32303,33692,35062,36410,
    37736,39040,40320,41576,42806,44011,45190,46341,47464,48559,49624,50660,
    51665,52639,53581,54491,55368,56212,57022,57798,58538,59244,59914,60547,
    61145,61705,62228,62714,63162,63572,63944,64277,64571,64827,65043,65220,
    65358,65457,65516,65536
};

static int32_t sine_sample(uint8_t index, uint8_t fraction) {
    const unsigned quadrant = (unsigned)index / 64u;
    const unsigned offset = (unsigned)index % 64u;
    int32_t current = 0;
    int32_t next = 0;
    if (quadrant == 0u) {
        current = SINE_QUARTER[offset];
        next = SINE_QUARTER[offset + 1u];
    } else if (quadrant == 1u) {
        current = SINE_QUARTER[64u - offset];
        next = SINE_QUARTER[63u - offset];
    } else if (quadrant == 2u) {
        current = -SINE_QUARTER[offset];
        next = -SINE_QUARTER[offset + 1u];
    } else {
        current = -SINE_QUARTER[64u - offset];
        next = -SINE_QUARTER[63u - offset];
    }
    const int64_t interpolated = (int64_t)current +
        (((int64_t)next - (int64_t)current) * (int64_t)fraction) / INT64_C(256);
    return (int32_t)interpolated;
}

HyrStatus hyr_sincos_turn(uint16_t turn, int32_t *sine, int32_t *cosine) {
    if (sine == NULL || cosine == NULL) return HYR_INVALID;
    const uint8_t index = (uint8_t)(turn >> 8u);
    const uint8_t fraction = (uint8_t)(turn & UINT16_C(255));
    *sine = sine_sample(index, fraction);
    *cosine = sine_sample((uint8_t)(index + UINT8_C(64)), fraction);
    return HYR_OK;
}

/* C35-18: deterministic 2D quadratic light falloff, additive and saturating. */
HyrStatus hyr_lightmap_accumulate(uint16_t *lightmap, uint32_t width,
    uint32_t height, uint32_t pitch, const HyrLight2D *light) {
    if (lightmap == NULL || light == NULL || width == 0u || height == 0u ||
        width > 32768u || height > 32768u || pitch < width ||
        pitch > SIZE_MAX / (size_t)height || light->radius <= 0 ||
        light->radius > 16384 || light->intensity == 0u) return HYR_INVALID;
    const int64_t radius = light->radius;
    const int64_t radius_squared = radius * radius;
    int64_t left = (int64_t)light->x - radius;
    int64_t top = (int64_t)light->y - radius;
    int64_t right = (int64_t)light->x + radius;
    int64_t bottom = (int64_t)light->y + radius;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right >= (int64_t)width) right = (int64_t)width - 1;
    if (bottom >= (int64_t)height) bottom = (int64_t)height - 1;
    if (left > right || top > bottom) return HYR_OK;
    for (int64_t y = top; y <= bottom; ++y) {
        for (int64_t x = left; x <= right; ++x) {
            const int64_t dx = x - (int64_t)light->x;
            const int64_t dy = y - (int64_t)light->y;
            const int64_t distance_squared = dx * dx + dy * dy;
            if (distance_squared >= radius_squared) continue;
            const uint64_t remaining = (uint64_t)(radius_squared - distance_squared);
            const uint64_t amount = ((uint64_t)light->intensity * remaining) /
                (uint64_t)radius_squared;
            const size_t index = (size_t)y * (size_t)pitch + (size_t)x;
            const uint32_t sum = (uint32_t)lightmap[index] + (uint32_t)amount;
            lightmap[index] = (uint16_t)(sum > UINT16_MAX ? UINT16_MAX : sum);
        }
    }
    return HYR_OK;
}

/* C35-28/C35-29: local, data-driven asset admission. */
HyrStatus hyr_asset_descriptor_validate(const HyrAssetDescriptor *asset) {
    if (asset == NULL || asset->asset_id == 0u || asset->generation == 0u ||
        asset->byte_size == 0u || asset->byte_size > HYR_TECH_MAX_ASSET_BYTES ||
        asset->kind < (uint32_t)HYR_ASSET_SPRITE ||
        asset->kind > (uint32_t)HYR_ASSET_MATERIAL) return HYR_INVALID;
    if (asset->width > 16384u || asset->height > 16384u) return HYR_INVALID;
    if (asset->kind <= (uint32_t)HYR_ASSET_TEXTURE_PAGE &&
        (asset->width == 0u || asset->height == 0u)) return HYR_INVALID;
    if (asset->format > 32u) return HYR_INVALID;
    return HYR_OK;
}

/* C35-33/C35-35: explicit and overflow-checked frame budget evidence. */
HyrStatus hyr_frame_budget_init(HyrFrameBudget *budget, uint64_t target_ns) {
    if (budget == NULL || target_ns == 0u) return HYR_INVALID;
    *budget = (HyrFrameBudget){target_ns, 0u, 0u, 0u, 0u};
    return HYR_OK;
}

HyrStatus hyr_frame_budget_record(HyrFrameBudget *budget, uint64_t elapsed_ns) {
    if (budget == NULL || budget->target_ns == 0u) return HYR_INVALID;
    if (budget->frames == UINT64_MAX || elapsed_ns > UINT64_MAX - budget->total_ns) {
        return HYR_OVERFLOW;
    }
    ++budget->frames;
    budget->total_ns += elapsed_ns;
    if (elapsed_ns > budget->maximum_ns) budget->maximum_ns = elapsed_ns;
    if (elapsed_ns > budget->target_ns && budget->over_budget != UINT64_MAX) {
        ++budget->over_budget;
    }
    return HYR_OK;
}
