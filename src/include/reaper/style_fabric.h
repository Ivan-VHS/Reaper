#ifndef REAPER_STYLE_FABRIC_H
#define REAPER_STYLE_FABRIC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_STYLE_FABRIC_ABI_VERSION 1u
#define REAPER_STYLE_FABRIC_MAX_STYLES 11u

typedef enum {
    REAPER_STYLE_CAP_GRAMMAR_TRANSFORM = 1u << 0,
    REAPER_STYLE_CAP_DATAFLOW = 1u << 1,
    REAPER_STYLE_CAP_STATE_MACHINE = 1u << 2,
    REAPER_STYLE_CAP_REACTIVE = 1u << 3,
    REAPER_STYLE_CAP_MACHINE = 1u << 4,
    REAPER_STYLE_CAP_CONTRACT = 1u << 5,
    REAPER_STYLE_CAP_QUERY = 1u << 6,
    REAPER_STYLE_CAP_PARALLEL = 1u << 7,
    REAPER_STYLE_CAP_PROOF = 1u << 8,
    REAPER_STYLE_CAP_STRUCTURAL = 1u << 9,
    REAPER_STYLE_CAP_COMPONENT = 1u << 10
} ReaperStyleCapability;

typedef struct {
    const char *id;
    const char *label;
    const char *ir_target;
    unsigned int capabilities;
} ReaperStyleDescriptor;

typedef enum {
    REAPER_STYLE_OK = 0,
    REAPER_STYLE_INVALID_ARGUMENT,
    REAPER_STYLE_EMPTY_SELECTION,
    REAPER_STYLE_TOO_MANY_ENABLED,
    REAPER_STYLE_UNKNOWN_ID,
    REAPER_STYLE_DUPLICATE_ID,
    REAPER_STYLE_DEFAULT_NOT_ENABLED
} ReaperStyleErrorCode;

typedef struct {
    ReaperStyleErrorCode code;
    size_t item_index;
    const char *message;
} ReaperStyleError;

size_t reaper_style_fabric_count(void);
const ReaperStyleDescriptor *reaper_style_fabric_at(size_t index);
const ReaperStyleDescriptor *reaper_style_fabric_find(const char *style_id);

/* Allocation-free catalogue/selection API; this does not assert adapter availability. */
int reaper_style_fabric_validate_selection(
    const char *const *enabled_ids,
    size_t enabled_count,
    const char *default_style_id,
    ReaperStyleError *error
);

#ifdef __cplusplus
}
#endif

#endif
