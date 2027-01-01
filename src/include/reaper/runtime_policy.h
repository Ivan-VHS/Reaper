#ifndef REAPER_RUNTIME_POLICY_H
#define REAPER_RUNTIME_POLICY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_RUNTIME_POLICY_OK = 0,
    REAPER_RUNTIME_POLICY_INVALID_ARGUMENT,
    REAPER_RUNTIME_POLICY_INCOMPATIBLE_TARGET,
    REAPER_RUNTIME_POLICY_DUPLICATE_ID,
    REAPER_RUNTIME_POLICY_CAPACITY_REACHED,
    REAPER_RUNTIME_POLICY_EMPTY_UPDATE_POLICY,
    REAPER_RUNTIME_POLICY_NOT_FOUND
} ReaperRuntimePolicyStatus;

typedef enum {
    REAPER_RUNTIME_ENDIAN_LITTLE = 1,
    REAPER_RUNTIME_ENDIAN_BIG = 2
} ReaperRuntimeEndianness;

typedef struct {
    uint32_t architecture_id;
    uint32_t abi_id;
    uint16_t pointer_bits;
    uint8_t endianness;
    uint64_t feature_mask;
} ReaperTargetCapabilities;

typedef enum {
    REAPER_UPDATE_BEST_EFFORT = 1,
    REAPER_UPDATE_AT_MOST_ONCE = 2,
    REAPER_UPDATE_AT_LEAST_ONCE = 3
} ReaperUpdateDeliveryMode;

typedef struct {
    const char *topic;
    size_t max_pending;
    ReaperUpdateDeliveryMode delivery_mode;
} ReaperUpdateRule;

typedef enum {
    REAPER_UPDATE_ACCEPT = 1,
    REAPER_UPDATE_DROP_NEW = 2,
    REAPER_UPDATE_REJECT = 3,
    REAPER_UPDATE_BACKPRESSURE = 4
} ReaperUpdateDecision;

ReaperRuntimePolicyStatus reaper_target_capabilities_match(
    const ReaperTargetCapabilities *required,
    const ReaperTargetCapabilities *provided);

ReaperRuntimePolicyStatus reaper_runtime_extension_admit(
    const char *const *existing_ids,
    size_t existing_count,
    const char *candidate_id,
    size_t max_extensions);

ReaperRuntimePolicyStatus reaper_best_effort_select(
    const uint8_t *success_flags,
    size_t attempt_count,
    size_t fallback_index,
    size_t *selected_index,
    int *used_fallback);

ReaperRuntimePolicyStatus reaper_update_policy_validate(
    const ReaperUpdateRule *rules,
    size_t rule_count);

ReaperRuntimePolicyStatus reaper_update_stream_decide(
    const ReaperUpdateRule *rules,
    size_t rule_count,
    const char *topic,
    size_t current_pending,
    size_t incoming,
    ReaperUpdateDecision *decision,
    size_t *remaining_capacity);

ReaperRuntimePolicyStatus reaper_growth_shape(
    size_t current,
    size_t requested,
    size_t maximum,
    size_t quantum,
    size_t *accepted,
    size_t *available);

#ifdef __cplusplus
}
#endif

#endif
