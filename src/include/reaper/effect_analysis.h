#ifndef REAPER_EFFECT_ANALYSIS_H
#define REAPER_EFFECT_ANALYSIS_H
#include <stddef.h>
#include <stdint.h>
#include "reaper/system_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
#define REAPER_EFFECT_ANALYSIS_MAX_FUNCTIONS 1024u
#define REAPER_EFFECT_ANALYSIS_MAX_CALLS 8192u
typedef enum ReaperEffectStatus {
    REAPER_EFFECT_OK = 0, REAPER_EFFECT_INVALID_ARGUMENT,
    REAPER_EFFECT_LIMIT_EXCEEDED, REAPER_EFFECT_DUPLICATE_FUNCTION,
    REAPER_EFFECT_UNKNOWN_CALLEE, REAPER_EFFECT_MISSING_DECLARATION,
    REAPER_EFFECT_DECLARATION_MISMATCH, REAPER_EFFECT_POLICY_DENIED
} ReaperEffectStatus;
typedef struct ReaperEffectFunction {
    uint32_t id;
    const char *name;
    uint64_t local_effects;
    uint64_t declared_effects;
    uint32_t first_call;
    uint32_t call_count;
    uint8_t has_effect_declaration;
    uint8_t reserved[7];
} ReaperEffectFunction;
typedef struct ReaperEffectCall { uint32_t callee_function_id; } ReaperEffectCall;
typedef struct ReaperEffectSummary {
    uint32_t function_id;
    uint32_t reserved;
    uint64_t inferred_effects;
} ReaperEffectSummary;
typedef struct ReaperEffectPolicy {
    uint64_t allowed_effects;
    uint64_t denied_effects;
    uint8_t require_explicit_declarations;
    uint8_t reserved[7];
} ReaperEffectPolicy;
typedef struct ReaperEffectError {
    ReaperEffectStatus status;
    uint32_t function_id;
    size_t item_index;
    uint64_t effect_bits;
    char message[160];
} ReaperEffectError;
/* Computes transitive effects over a bounded call graph. Declared effects are
 * upper bounds; denied effects take precedence. Arrays are caller-owned. */
ReaperEffectStatus reaper_effect_analyze(
    const ReaperEffectFunction *functions, size_t function_count,
    const ReaperEffectCall *calls, size_t call_count,
    const ReaperEffectPolicy *policy,
    ReaperEffectSummary *summaries, size_t summary_capacity,
    ReaperEffectError *error);
const char *reaper_effect_status_name(ReaperEffectStatus status);
#ifdef __cplusplus
}
#endif
#endif
