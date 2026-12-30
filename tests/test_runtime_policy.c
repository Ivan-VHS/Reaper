#include "reaper/runtime_policy.h"

#include <assert.h>
#include <stdio.h>

static void portability_capabilities_are_checked(void) {
    const ReaperTargetCapabilities required = { 1U, 7U, 64U, REAPER_RUNTIME_ENDIAN_LITTLE, 0x05U };
    const ReaperTargetCapabilities provided = { 1U, 7U, 64U, REAPER_RUNTIME_ENDIAN_LITTLE, 0x0FU };
    const ReaperTargetCapabilities wrong_abi = { 1U, 8U, 64U, REAPER_RUNTIME_ENDIAN_LITTLE, 0x0FU };
    assert(reaper_target_capabilities_match(&required, &provided) == REAPER_RUNTIME_POLICY_OK);
    assert(reaper_target_capabilities_match(&required, &wrong_abi) == REAPER_RUNTIME_POLICY_INCOMPATIBLE_TARGET);
    assert(reaper_target_capabilities_match(NULL, &provided) == REAPER_RUNTIME_POLICY_INVALID_ARGUMENT);
}

static void runtime_extensions_are_additive_and_bounded(void) {
    const char *const active[] = { "core", "storage" };
    assert(reaper_runtime_extension_admit(active, 2U, "render", 4U) == REAPER_RUNTIME_POLICY_OK);
    assert(reaper_runtime_extension_admit(active, 2U, "core", 4U) == REAPER_RUNTIME_POLICY_DUPLICATE_ID);
    assert(reaper_runtime_extension_admit(active, 2U, "render", 2U) == REAPER_RUNTIME_POLICY_CAPACITY_REACHED);
    assert(reaper_runtime_extension_admit(NULL, 1U, "render", 4U) == REAPER_RUNTIME_POLICY_INVALID_ARGUMENT);
}

static void best_effort_uses_first_success_then_fallback(void) {
    const uint8_t outcomes[] = { 0U, 1U, 1U };
    const uint8_t failures[] = { 0U, 0U };
    size_t selected = 0U;
    int used_fallback = 0;
    assert(reaper_best_effort_select(outcomes, 3U, 9U, &selected, &used_fallback) == REAPER_RUNTIME_POLICY_OK);
    assert(selected == 1U && used_fallback == 0);
    assert(reaper_best_effort_select(failures, 2U, 9U, &selected, &used_fallback) == REAPER_RUNTIME_POLICY_OK);
    assert(selected == 9U && used_fallback == 1);
    assert(reaper_best_effort_select(NULL, 1U, 9U, &selected, &used_fallback) == REAPER_RUNTIME_POLICY_INVALID_ARGUMENT);
}

static void update_policy_rejects_empty_rules_and_shapes_overflow(void) {
    const ReaperUpdateRule rules[] = {
        { "progress", 5U, REAPER_UPDATE_BEST_EFFORT },
        { "critical", 4U, REAPER_UPDATE_AT_LEAST_ONCE }
    };
    const ReaperUpdateRule duplicates[] = {
        { "progress", 5U, REAPER_UPDATE_BEST_EFFORT },
        { "progress", 4U, REAPER_UPDATE_AT_LEAST_ONCE }
    };
    ReaperUpdateDecision decision = REAPER_UPDATE_ACCEPT;
    size_t remaining = 0U;
    assert(reaper_update_policy_validate(NULL, 0U) == REAPER_RUNTIME_POLICY_EMPTY_UPDATE_POLICY);
    assert(reaper_update_policy_validate(rules, 2U) == REAPER_RUNTIME_POLICY_OK);
    assert(reaper_update_policy_validate(duplicates, 2U) == REAPER_RUNTIME_POLICY_DUPLICATE_ID);
    assert(reaper_update_stream_decide(rules, 2U, "progress", 4U, 2U, &decision, &remaining) == REAPER_RUNTIME_POLICY_OK);
    assert(decision == REAPER_UPDATE_DROP_NEW && remaining == 1U);
    assert(reaper_update_stream_decide(rules, 2U, "critical", 4U, 1U, &decision, &remaining) == REAPER_RUNTIME_POLICY_OK);
    assert(decision == REAPER_UPDATE_BACKPRESSURE);
    assert(reaper_update_stream_decide(rules, 2U, "missing", 0U, 1U, &decision, &remaining) == REAPER_RUNTIME_POLICY_NOT_FOUND);
}

static void growth_is_shaped_to_capacity_and_quantum(void) {
    size_t accepted = 0U;
    size_t available = 0U;
    assert(reaper_growth_shape(9U, 10U, 20U, 4U, &accepted, &available) == REAPER_RUNTIME_POLICY_OK);
    assert(accepted == 8U && available == 11U);
    assert(reaper_growth_shape(20U, 10U, 20U, 4U, &accepted, &available) == REAPER_RUNTIME_POLICY_OK);
    assert(accepted == 0U && available == 0U);
    assert(reaper_growth_shape(21U, 1U, 20U, 1U, &accepted, &available) == REAPER_RUNTIME_POLICY_INVALID_ARGUMENT);
}

int main(void) {
    portability_capabilities_are_checked();
    runtime_extensions_are_additive_and_bounded();
    best_effort_uses_first_success_then_fallback();
    update_policy_rejects_empty_rules_and_shapes_overflow();
    growth_is_shaped_to_capacity_and_quantum();
    puts("runtime evolution policy: 5 groups passed");
    return 0;
}
