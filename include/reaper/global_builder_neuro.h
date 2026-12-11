#ifndef REAPER_GLOBAL_BUILDER_NEURO_H
#define REAPER_GLOBAL_BUILDER_NEURO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_NEURO_FUNCTION_COUNT 456u
#define REAPER_NEURO_FAMILY_COUNT 24u
#define REAPER_NEURO_FUNCTIONS_PER_FAMILY 19u
#define REAPER_NEURO_QUERY_MAX 1024u
#define REAPER_NEURO_PAYLOAD_MAX 4096u
#define REAPER_NEURO_MATCH_MAX 64u

typedef enum {
    REAPER_NEURO_EFFECT_READ_ONLY = 0,
    REAPER_NEURO_EFFECT_PLAN_ONLY = 1,
    REAPER_NEURO_EFFECT_WORKSPACE_PREVIEW = 2
} ReaperNeuroEffect;

typedef enum {
    REAPER_NEURO_STATUS_OK = 0,
    REAPER_NEURO_STATUS_INVALID_ARGUMENT = 1,
    REAPER_NEURO_STATUS_NOT_FOUND = 2,
    REAPER_NEURO_STATUS_LIMIT_EXCEEDED = 3
} ReaperNeuroStatus;

typedef struct {
    const char *id;
    const char *name;
    const char *family;
    ReaperNeuroEffect effect;
    uint8_t estimated_effort;
} ReaperNeuroFunction;

typedef struct {
    const char *id;
    const char *title;
    const char *description;
} ReaperNeuroFamily;

typedef struct {
    const ReaperNeuroFunction *function;
    uint16_t confidence;
    uint16_t matched_terms;
} ReaperNeuroMatch;

/* Borrowed immutable preview: the engine never executes or commits it. */
typedef struct {
    const ReaperNeuroFunction *function;
    const char *request_payload;
    size_t request_payload_size;
    uint8_t preview_only;
    uint8_t confirmation_required;
} ReaperNeuroAction;

size_t reaper_neuro_function_count(void);
size_t reaper_neuro_family_count(void);
const ReaperNeuroFunction *reaper_neuro_function_at(size_t index);
const ReaperNeuroFamily *reaper_neuro_family_at(size_t index);
const ReaperNeuroFunction *reaper_neuro_find(const char *identifier);

/* Deterministic bounded token ranking; results are stably ordered by score then ID. */
size_t reaper_neuro_recommend(const char *query, size_t query_size,
                              ReaperNeuroMatch *matches, size_t capacity);

/* Resolve an ID/name into a preview envelope. No file or host effects occur. */
ReaperNeuroStatus reaper_neuro_prepare(const char *identifier,
                                       const char *request_payload,
                                       size_t request_payload_size,
                                       ReaperNeuroAction *action);

int reaper_neuro_catalog_validate(void);

#ifdef __cplusplus
}
#endif

#endif
