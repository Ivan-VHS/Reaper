#include "reaper/aether_power.h"

_Static_assert(sizeof(ReaperAetherTelemetry) == 64U, "AETHER telemetry ABI must be 64 bytes");
_Static_assert(offsetof(ReaperAetherTelemetry, power_package_uw) == 24U, "AETHER package power offset mismatch");
_Static_assert(offsetof(ReaperAetherTelemetry, battery_percent) == 56U, "AETHER battery offset mismatch");
_Static_assert(offsetof(ReaperAetherTelemetry, online_cpu_count) == 60U, "AETHER CPU count offset mismatch");

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned calls;
    ReaperAetherProfile profile;
    ReaperAetherTier tier;
} FakeHint;

static ReaperAetherStatus fake_hint(
    void *context, ReaperAetherProfile profile, ReaperAetherTier tier
) {
    FakeHint *hint = (FakeHint *)context;
    if (hint == NULL) return REAPER_AETHER_ADAPTER_FAILURE;
    hint->calls++;
    hint->profile = profile;
    hint->tier = tier;
    return REAPER_AETHER_OK;
}

static ReaperAetherTelemetry telemetry_make(uint32_t flags) {
    ReaperAetherTelemetry telemetry;
    memset(&telemetry, 0, sizeof telemetry);
    telemetry.abi_version = REAPER_AETHER_ABI_VERSION;
    telemetry.struct_size = (uint32_t)sizeof telemetry;
    telemetry.sample_monotonic_ns = UINT64_C(123456789);
    telemetry.flags = flags;
    return telemetry;
}

static void test_telemetry_validation(void) {
    ReaperAetherTelemetry telemetry = telemetry_make(REAPER_AETHER_TELEMETRY_ON_BATTERY);
    assert(reaper_aether_telemetry_validate(&telemetry) == REAPER_AETHER_OK);
    telemetry.package_c10_basis_points = 10001U;
    telemetry.valid_metrics = REAPER_AETHER_METRIC_PACKAGE_C10;
    assert(reaper_aether_telemetry_validate(&telemetry) ==
           REAPER_AETHER_INVALID_TELEMETRY);
    telemetry = telemetry_make(REAPER_AETHER_TELEMETRY_ON_AC |
                               REAPER_AETHER_TELEMETRY_ON_BATTERY);
    assert(reaper_aether_telemetry_validate(&telemetry) ==
           REAPER_AETHER_INVALID_TELEMETRY);
    telemetry = telemetry_make(0U);
    telemetry.abi_version++;
    assert(reaper_aether_telemetry_validate(&telemetry) == REAPER_AETHER_INVALID_ABI);
    telemetry = telemetry_make(REAPER_AETHER_TELEMETRY_ON_BATTERY |
                               REAPER_AETHER_TELEMETRY_BATTERY_PRESENT |
                               REAPER_AETHER_TELEMETRY_BATTERY_PERCENT_VALID);
    telemetry.battery_percent = 101U;
    assert(reaper_aether_telemetry_validate(&telemetry) ==
           REAPER_AETHER_INVALID_TELEMETRY);
}

static void test_policy_decisions(void) {
    ReaperAetherTelemetry telemetry = telemetry_make(REAPER_AETHER_TELEMETRY_ON_BATTERY);
    ReaperAetherContext context = {0U, 1200U, 1000U, 3000U,
                                   REAPER_AETHER_THERMAL_NORMAL};
    ReaperAetherDecision decision;
    assert(reaper_aether_policy_evaluate(&telemetry, &context, &decision) ==
           REAPER_AETHER_OK);
    assert(decision.profile == REAPER_AETHER_PROFILE_ULTRA_SURVIVAL);
    assert(decision.wake_window_ms == 200U);
    assert(decision.tier == REAPER_AETHER_TIER_BACKGROUND_QUANTIZED);

    context.flags = REAPER_AETHER_CONTEXT_AUDIO_ACTIVE;
    assert(reaper_aether_policy_evaluate(&telemetry, &context, &decision) ==
           REAPER_AETHER_OK);
    assert(decision.profile == REAPER_AETHER_PROFILE_BALANCED);
    assert(decision.wake_window_ms == 16U);
    assert(decision.tier == REAPER_AETHER_TIER_INTERACTIVE);

    context.flags = 0U;
    context.thermal_state = REAPER_AETHER_THERMAL_CRITICAL;
    assert(reaper_aether_policy_evaluate(&telemetry, &context, &decision) ==
           REAPER_AETHER_OK);
    assert(decision.profile == REAPER_AETHER_PROFILE_QUIET);
    assert(decision.tier == REAPER_AETHER_TIER_BACKGROUND_ACTIVE);

    context.flags = REAPER_AETHER_CONTEXT_AUDIO_ACTIVE;
    assert(reaper_aether_policy_evaluate(&telemetry, &context, &decision) ==
           REAPER_AETHER_OK);
    assert(decision.profile == REAPER_AETHER_PROFILE_QUIET);
    assert(decision.tier == REAPER_AETHER_TIER_INTERACTIVE);
    assert(decision.wake_window_ms == 16U);
    assert((decision.flags & REAPER_AETHER_DECISION_BATCH_BACKGROUND) == 0U);
}

static void test_adapter_is_current_process_only(void) {
    ReaperAetherTelemetry telemetry = telemetry_make(REAPER_AETHER_TELEMETRY_ON_BATTERY);
    ReaperAetherContext context = {0U, 900U, 0U, 700U,
                                   REAPER_AETHER_THERMAL_NORMAL};
    ReaperAetherDecision decision;
    FakeHint hint = {0U, REAPER_AETHER_PROFILE_BALANCED,
                     REAPER_AETHER_TIER_INTERACTIVE};
    ReaperAetherPlatformOps ops = {
        &hint, REAPER_AETHER_CAP_CURRENT_PROCESS_HINT, fake_hint
    };

    assert(reaper_aether_policy_evaluate(&telemetry, &context, &decision) ==
           REAPER_AETHER_OK);
    assert(reaper_aether_apply_current_process_hint(&ops, 1234U, &decision) ==
           REAPER_AETHER_ACCESS_DENIED);
    assert(hint.calls == 0U);
    assert(reaper_aether_apply_current_process_hint(&ops, 0U, &decision) ==
           REAPER_AETHER_OK);
    assert(hint.calls == 1U && hint.profile == decision.profile);
    ops.capabilities = 0U;
    assert(reaper_aether_apply_current_process_hint(&ops, 0U, &decision) ==
           REAPER_AETHER_ACCESS_DENIED);
}

int main(void) {
    test_telemetry_validation();
    test_policy_decisions();
    test_adapter_is_current_process_only();
    puts("Reaper AETHER power policy tests passed");
    return 0;
}
