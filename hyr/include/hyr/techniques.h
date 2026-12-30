#ifndef HYR_TECHNIQUES_H
#define HYR_TECHNIQUES_H

#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_TECH_MAX_TILES 4096u
#define HYR_TECH_TILE_WORDS (HYR_TECH_MAX_TILES / 64u)
#define HYR_TECH_MAX_BSP_NODES 512u
#define HYR_TECH_MAX_CLUSTERS 256u
#define HYR_TECH_MAX_CACHE_ENTRIES 64u
#define HYR_TECH_MAX_SPANS 8192u
#define HYR_TECH_MAX_BEZIER_SEGMENTS 256u
#define HYR_TECH_MAX_MATERIAL_PASSES 8u
#define HYR_TECH_MAX_ASSET_BYTES UINT64_C(67108864)

/* Stable identifiers retain the order of the 35-entry Carmack-era catalogue. */
typedef enum HyrTechniqueId {
    HYR_TECH_ADAPTIVE_TILES = 1,
    HYR_TECH_RAYCAST_25D,
    HYR_TECH_BSP_ORDER,
    HYR_TECH_VISPLANE_MERGE,
    HYR_TECH_PVS_BITSETS,
    HYR_TECH_SURFACE_CACHE,
    HYR_TECH_SCANLINE_SPANS,
    HYR_TECH_BEZIER_CURVES,
    HYR_TECH_MATERIAL_PASSES,
    HYR_TECH_STENCIL_SHADOWS,
    HYR_TECH_FAST_RSQRT,
    HYR_TECH_FIXED_POINT,
    HYR_TECH_SPAN_UNROLL,
    HYR_TECH_SELF_MODIFYING_CODE,
    HYR_TECH_TRIG_LUT,
    HYR_TECH_DETERMINISTIC_STATE,
    HYR_TECH_VIRTUAL_PAGES,
    HYR_TECH_2D_LIGHTING,
    HYR_TECH_CLIENT_PREDICTION,
    HYR_TECH_DELTA_COMPRESSION,
    HYR_TECH_UDP_CHANNEL,
    HYR_TECH_SNAPSHOT_INTERPOLATION,
    HYR_TECH_SERVER_AUTHORITY,
    HYR_TECH_SERVER_BROWSER,
    HYR_TECH_PURE_SLICES,
    HYR_TECH_LINEAR_HOT_PATHS,
    HYR_TECH_STATIC_ANALYSIS,
    HYR_TECH_INVARIANT_CHECKS,
    HYR_TECH_DATA_ASSETS,
    HYR_TECH_OPEN_SOURCE,
    HYR_TECH_TIMEWARP,
    HYR_TECH_STEREO,
    HYR_TECH_LATENCY_BUDGET,
    HYR_TECH_FAST_ITERATION,
    HYR_TECH_MEASURED_FIX
} HyrTechniqueId;

typedef enum HyrTechniqueDisposition {
    HYR_TECH_IMPLEMENTED = 1,
    HYR_TECH_ADAPTED,
    HYR_TECH_DESCRIPTOR_ONLY,
    HYR_TECH_HOST_BACKEND_ONLY,
    HYR_TECH_DISABLED_UNSAFE,
    HYR_TECH_DISABLED_OFFLINE,
    HYR_TECH_NOT_APPLICABLE,
    HYR_TECH_EXISTING_CORE,
    HYR_TECH_ENGINEERING_PRACTICE
} HyrTechniqueDisposition;

typedef struct HyrTechniqueInfo {
    HyrTechniqueId id;
    HyrTechniqueDisposition disposition;
    const char *slug;
    const char *implementation;
} HyrTechniqueInfo;

const HyrTechniqueInfo *hyr_technique_catalog(size_t *count);
int hyr_technique_allowed_offline(HyrTechniqueId id);

/* C35-01: deterministic dirty-tile invalidation. */
typedef struct HyrRectI {
    int32_t x, y, width, height;
} HyrRectI;

typedef struct HyrDirtyTiles {
    uint32_t width, height, tile_size, tiles_x, tiles_y;
    size_t dirty_count;
    uint64_t bits[HYR_TECH_TILE_WORDS];
} HyrDirtyTiles;

HyrStatus hyr_dirty_tiles_init(HyrDirtyTiles *set, uint32_t width,
    uint32_t height, uint32_t tile_size);
HyrStatus hyr_dirty_tiles_mark(HyrDirtyTiles *set, HyrRectI rectangle);
HyrStatus hyr_dirty_tiles_pop(HyrDirtyTiles *set, HyrRectI *tile);
void hyr_dirty_tiles_clear(HyrDirtyTiles *set);

/* C35-02: bounded grid DDA ray caster. Coordinates/directions are Q16.16. */
typedef struct HyrGridView {
    const uint8_t *cells;
    size_t cell_count;
    uint32_t width, height;
    int32_t cell_size;
} HyrGridView;

typedef struct HyrRayHit {
    uint32_t cell_x, cell_y;
    uint32_t steps;
    int32_t distance;
    uint8_t side;
    uint8_t material;
} HyrRayHit;

HyrStatus hyr_raycast_grid(const HyrGridView *grid, int32_t origin_x,
    int32_t origin_y, int32_t direction_x, int32_t direction_y,
    int32_t max_distance, uint32_t max_steps, HyrRayHit *hit);

/* C35-03: caller-authored BSP; traversal emits visible leaf IDs front-to-back. */
typedef struct HyrBspNode {
    uint8_t is_leaf;
    uint8_t split_axis; /* 0 = X, 1 = Y; plane's front side is >= plane. */
    uint16_t front_child, back_child;
    int32_t split_q16;
    uint16_t leaf_id;
} HyrBspNode;

HyrStatus hyr_bsp_front_to_back(const HyrBspNode *nodes, size_t node_count,
    uint16_t root, int32_t camera_x, int32_t camera_y,
    uint16_t *leaf_ids, size_t capacity, size_t *required);

/* C35-04: merge compatible floor/ceiling spans by plane key and row. */
typedef struct HyrPlaneSpan {
    int32_t y, x_begin, x_end;
    uint32_t plane_id;
} HyrPlaneSpan;

HyrStatus hyr_visplane_merge(const HyrPlaneSpan *input, size_t count,
    HyrPlaneSpan *output, size_t capacity, size_t *required);

/* C35-05: transitive closure of a conservative cluster-visibility graph. */
HyrStatus hyr_pvs_build(const uint64_t *adjacency, size_t clusters,
    uint64_t *output, size_t output_words);
int hyr_pvs_visible(const uint64_t *pvs, size_t clusters,
    size_t words_per_row, size_t from, size_t to);

/* C35-06/C35-17: bounded generation-aware LRU for surfaces and virtual pages. */
typedef struct HyrCacheEntry {
    uint64_t key;
    uint64_t last_used;
    uint32_t generation;
    uint32_t resource_index;
    uint8_t valid;
} HyrCacheEntry;

typedef struct HyrResourceCache {
    HyrCacheEntry entries[HYR_TECH_MAX_CACHE_ENTRIES];
    uint64_t clock, hits, misses, evictions;
} HyrResourceCache;

void hyr_resource_cache_init(HyrResourceCache *cache);
HyrStatus hyr_resource_cache_find(HyrResourceCache *cache, uint64_t key,
    uint32_t generation, uint32_t *resource_index);
HyrStatus hyr_resource_cache_insert(HyrResourceCache *cache, uint64_t key,
    uint32_t generation, uint32_t resource_index, uint64_t *evicted_key);
void hyr_resource_cache_invalidate(HyrResourceCache *cache, uint64_t key,
    uint32_t generation);

/* C35-07/C35-13: allocation-free triangle scan conversion and span fill. */
typedef struct HyrPoint2 {
    int32_t x, y;
} HyrPoint2;

typedef struct HyrSpan {
    int32_t y, x_begin, x_end; /* x_end is exclusive. */
} HyrSpan;

typedef struct HyrSpanReport {
    size_t rows_tested, spans_written;
} HyrSpanReport;

HyrStatus hyr_triangle_spans(const HyrPoint2 vertices[3],
    uint32_t width, uint32_t height, HyrSpan *spans, size_t capacity,
    size_t *required, HyrSpanReport *report);
HyrStatus hyr_fill_spans(HyrSurface surface, const HyrSpan *spans,
    size_t count, uint32_t argb);

/* C35-08: deterministic fixed-point cubic Bezier tessellation. */
HyrStatus hyr_bezier_cubic(const HyrPoint2 control[4], uint32_t segments,
    HyrPoint2 *output, size_t capacity, size_t *required);

/* C35-09: validated declarative passes; no implicit shader or GPU execution. */
typedef enum HyrBlendMode {
    HYR_BLEND_SOURCE_OVER = 0,
    HYR_BLEND_ADD = 1,
    HYR_BLEND_MULTIPLY = 2,
    HYR_BLEND_REPLACE = 3
} HyrBlendMode;

typedef struct HyrMaterialPass {
    uint32_t pipeline_id, resource_generation;
    uint8_t stage, blend_mode, flags, reserved;
} HyrMaterialPass;

typedef struct HyrMaterialScript {
    const HyrMaterialPass *passes;
    size_t count;
} HyrMaterialScript;

HyrStatus hyr_material_script_validate(const HyrMaterialScript *script);

/* C35-11/C35-12/C35-15: checked Q16.16 math and a deterministic turn LUT. */
HyrStatus hyr_q16_add(int32_t left, int32_t right, int32_t *output);
HyrStatus hyr_q16_mul(int32_t left, int32_t right, int32_t *output);
HyrStatus hyr_q16_div(int32_t numerator, int32_t denominator, int32_t *output);
HyrStatus hyr_q16_sqrt(int32_t value, int32_t *output);
HyrStatus hyr_q16_rsqrt(int32_t value, int32_t *output);
HyrStatus hyr_sincos_turn(uint16_t turn, int32_t *sine, int32_t *cosine);

/* C35-18: software 2D light accumulation into a caller-owned 16-bit lightmap. */
typedef struct HyrLight2D {
    int32_t x, y, radius;
    uint16_t intensity;
} HyrLight2D;

HyrStatus hyr_lightmap_accumulate(uint16_t *lightmap, uint32_t width,
    uint32_t height, uint32_t pitch, const HyrLight2D *light);

/* C35-28/C35-29: bounded, data-driven asset descriptors. */
typedef enum HyrAssetKind {
    HYR_ASSET_SPRITE = 1,
    HYR_ASSET_TILESET,
    HYR_ASSET_TEXTURE_PAGE,
    HYR_ASSET_LEVEL_DATA,
    HYR_ASSET_MATERIAL
} HyrAssetKind;

typedef struct HyrAssetDescriptor {
    uint64_t asset_id;
    uint64_t byte_size;
    uint32_t generation, kind, width, height, format;
} HyrAssetDescriptor;

HyrStatus hyr_asset_descriptor_validate(const HyrAssetDescriptor *asset);

/* C35-33/C35-35: explicit frame-time evidence; engine does not read a clock. */
typedef struct HyrFrameBudget {
    uint64_t target_ns, total_ns, maximum_ns, frames, over_budget;
} HyrFrameBudget;

HyrStatus hyr_frame_budget_init(HyrFrameBudget *budget, uint64_t target_ns);
HyrStatus hyr_frame_budget_record(HyrFrameBudget *budget, uint64_t elapsed_ns);

#ifdef __cplusplus
}
#endif

#endif
