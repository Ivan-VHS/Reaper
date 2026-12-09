#ifndef REAPER_VOLT15_H
#define REAPER_VOLT15_H

/*
 * Reaper native VOLT//15 backend.
 *
 * This is a bounded, allocation-free C17 execution API. It deliberately
 * contains no CLI, FILE*, process arguments, implicit filesystem access or
 * global mutable state. Callers own every context, result array and output
 * buffer.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_VOLT15_ABI_VERSION 1U
#define REAPER_VOLT15_MODULE_COUNT 15U
#define REAPER_VOLT15_PARAM_MAX 127U
#define REAPER_VOLT15_FILTER_MAX 127U
#define REAPER_VOLT15_TITLE_CAPACITY 128U
#define REAPER_VOLT15_ARCHETYPE_CAPACITY 128U
#define REAPER_VOLT15_SUMMARY_CAPACITY 2048U

#define REAPER_VOLT15_PALETTE_BLACK "#0A0A0A"
#define REAPER_VOLT15_PALETTE_YELLOW "#FFD400"
#define REAPER_VOLT15_PALETTE_WHITE "#FFFFFF"

typedef enum {
    REAPER_VOLT15_OK = 0,
    REAPER_VOLT15_INVALID_ARGUMENT = -1,
    REAPER_VOLT15_ABI_MISMATCH = -2,
    REAPER_VOLT15_NOT_FOUND = -3,
    REAPER_VOLT15_INVALID_PARAMETER = -4,
    REAPER_VOLT15_CAPACITY = -5,
    REAPER_VOLT15_INVALID_RESULT = -6,
    REAPER_VOLT15_FORMAT_ERROR = -7,
    REAPER_VOLT15_EFFECT_DENIED = -8,
    REAPER_VOLT15_CAPABILITY_DENIED = -9,
    REAPER_VOLT15_TARGET_DENIED = -10
} ReaperVolt15Status;

/* A NULL or empty parameter selects the handler's documented default. */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t seed;
    const char *param;
} ReaperVolt15Context;

/* Versioned, caller-owned result value. All text fields are NUL-terminated. */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t module_id;
    uint32_t reserved;
    double score;
    uint8_t ok;
    uint8_t reserved_flags[7];
    char title[REAPER_VOLT15_TITLE_CAPACITY];
    char archetype[REAPER_VOLT15_ARCHETYPE_CAPACITY];
    char summary[REAPER_VOLT15_SUMMARY_CAPACITY];
} ReaperVolt15Result;

/* Immutable registry metadata. Returned descriptors have static lifetime. */
typedef struct {
    uint32_t id;
    const char *slug;
    const char *category;
    const char *title;
    const char *archetype;
    const char *accent_role;
} ReaperVolt15Module;

typedef struct {
    ReaperVolt15Status code;
    uint32_t module_id;
    char message[160];
} ReaperVolt15Error;

/* Initialize a context with the source sketch's default seed (2026). */
void reaper_volt15_context_init(ReaperVolt15Context *context);

/* Append-only registry access. Indexes are zero-based; IDs are 1..15. */
size_t reaper_volt15_module_count(void);
const ReaperVolt15Module *reaper_volt15_module_at(size_t index);
const ReaperVolt15Module *reaper_volt15_find_id(uint32_t id);
const ReaperVolt15Module *reaper_volt15_find_slug(const char *slug);
const ReaperVolt15Module *reaper_volt15_find_selector(const char *id_or_slug);

/* Case-insensitive ASCII search across slug, category, title, archetype and role. */
int reaper_volt15_module_matches(
    const ReaperVolt15Module *module,
    const char *filter
);

/*
 * Trusted native-host API only: this direct call does not resolve effect or
 * capability grants. Reaper source/runtime dispatch must use
 * reaper_volt15_execute_authorized() below. Output commits only on success.
 */
ReaperVolt15Status reaper_volt15_execute(
    uint32_t module_id,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
);

/*
 * Compiler/backend dispatch entry. It resolves the "volt15.execute" intrinsic
 * against the caller's target, effect context and granted capability mask
 * before invoking the handler. No implicit authority is added.
 */
ReaperVolt15Status reaper_volt15_execute_authorized(
    uint32_t module_id,
    const ReaperVolt15Context *context,
    uint32_t target,
    uint64_t available_effects,
    uint64_t granted_capabilities,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
);

/* Trusted native-host lookup helper; source/runtime calls use authorized dispatch. */
ReaperVolt15Status reaper_volt15_execute_by_slug(
    const char *slug,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
);

/*
 * Trusted native-host batch helper; no source-level authority is inferred.
 * Execute every module matching filter (NULL/empty means all).
 * The result array is committed only if all selected handlers succeed and
 * capacity is sufficient. On failure, *result_count is zero and output
 * storage is unchanged.
 */
ReaperVolt15Status reaper_volt15_execute_all(
    const char *filter,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *results,
    size_t result_capacity,
    size_t *result_count,
    ReaperVolt15Error *error
);

/*
 * Serialize reports into caller-owned memory. A sizing pass is supported:
 * pass output=NULL and capacity=0 to obtain required_capacity (including NUL).
 * When capacity is too small, the destination is left untouched.
 */
ReaperVolt15Status reaper_volt15_render_json(
    const ReaperVolt15Result *results,
    size_t result_count,
    char *output,
    size_t output_capacity,
    size_t *required_capacity,
    ReaperVolt15Error *error
);

ReaperVolt15Status reaper_volt15_render_html(
    const ReaperVolt15Result *results,
    size_t result_count,
    char *output,
    size_t output_capacity,
    size_t *required_capacity,
    ReaperVolt15Error *error
);

const char *reaper_volt15_status_name(ReaperVolt15Status status);

#ifdef __cplusplus
}
#endif

#endif
