#include "reaper/aether_power.h"

#include <stddef.h>

#define AETHER_KNOWN_TELEMETRY_FLAGS \
    (REAPER_AETHER_TELEMETRY_ON_AC | REAPER_AETHER_TELEMETRY_ON_BATTERY | \
     REAPER_AETHER_TELEMETRY_DISPLAY_ON | REAPER_AETHER_TELEMETRY_LID_CLOSED | \
     REAPER_AETHER_TELEMETRY_BATTERY_PRESENT | \
     REAPER_AETHER_TELEMETRY_BATTERY_PERCENT_VALID | \
     REAPER_AETHER_TELEMETRY_DISCHARGE_POWER_VALID | \
     REAPER_AETHER_TELEMETRY_CPU_COUNT_VALID)

#define AETHER_KNOWN_METRICS \
    (REAPER_AETHER_METRIC_PACKAGE_POWER | \
     REAPER_AETHER_METRIC_BATTERY_DISCHARGE | \
     REAPER_AETHER_METRIC_PACKAGE_C10 | REAPER_AETHER_METRIC_CORE_C6 | \
     REAPER_AETHER_METRIC_GPU_RC6 | REAPER_AETHER_METRIC_NVME_PS4)

#define AETHER_KNOWN_CONTEXT_FLAGS \
    (REAPER_AETHER_CONTEXT_INTERACTIVE | REAPER_AETHER_CONTEXT_AUDIO_ACTIVE | \
     REAPER_AETHER_CONTEXT_REALTIME_NETWORK | \
     REAPER_AETHER_CONTEXT_PERFORMANCE_REQUESTED)

ReaperAetherStatus reaper_aether_telemetry_validate(
    const ReaperAetherTelemetry *telemetry
) {
    if (telemetry == NULL) return REAPER_AETHER_INVALID_ARGUMENT;
    if (telemetry->abi_version != REAPER_AETHER_ABI_VERSION ||
        telemetry->struct_size < (uint32_t)sizeof(*telemetry))
        return REAPER_AETHER_INVALID_ABI;
    if (telemetry->sample_monotonic_ns == 0U ||
        (telemetry->flags & ~AETHER_KNOWN_TELEMETRY_FLAGS) != 0U ||
        (telemetry->valid_metrics & ~AETHER_KNOWN_METRICS) != 0U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->flags & REAPER_AETHER_TELEMETRY_ON_AC) != 0U &&
        (telemetry->flags & REAPER_AETHER_TELEMETRY_ON_BATTERY) != 0U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->valid_metrics & REAPER_AETHER_METRIC_PACKAGE_C10) != 0U &&
        telemetry->package_c10_basis_points > 10000U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->valid_metrics & REAPER_AETHER_METRIC_CORE_C6) != 0U &&
        telemetry->core_c6_basis_points > 10000U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->valid_metrics & REAPER_AETHER_METRIC_GPU_RC6) != 0U &&
        telemetry->gpu_rc6_basis_points > 10000U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->valid_metrics & REAPER_AETHER_METRIC_NVME_PS4) != 0U &&
        telemetry->nvme_ps4_basis_points > 10000U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->flags & REAPER_AETHER_TELEMETRY_BATTERY_PERCENT_VALID) != 0U &&
        ((telemetry->flags & REAPER_AETHER_TELEMETRY_BATTERY_PRESENT) == 0U ||
         telemetry->battery_percent > 100U))
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->flags & REAPER_AETHER_TELEMETRY_CPU_COUNT_VALID) != 0U &&
        telemetry->online_cpu_count == 0U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->flags & REAPER_AETHER_TELEMETRY_DISCHARGE_POWER_VALID) != 0U &&
        ((telemetry->flags & REAPER_AETHER_TELEMETRY_ON_BATTERY) == 0U ||
         (telemetry->valid_metrics & REAPER_AETHER_METRIC_BATTERY_DISCHARGE) == 0U))
        return REAPER_AETHER_INVALID_TELEMETRY;
    if ((telemetry->valid_metrics & REAPER_AETHER_METRIC_BATTERY_DISCHARGE) != 0U &&
        (telemetry->flags & REAPER_AETHER_TELEMETRY_DISCHARGE_POWER_VALID) == 0U)
        return REAPER_AETHER_INVALID_TELEMETRY;
    return REAPER_AETHER_OK;
}

ReaperAetherStatus reaper_aether_decision_validate(
    const ReaperAetherDecision *decision
) {
    if (decision == NULL) return REAPER_AETHER_INVALID_ARGUMENT;
    if ((unsigned)decision->profile > (unsigned)REAPER_AETHER_PROFILE_QUIET ||
        (unsigned)decision->tier > (unsigned)REAPER_AETHER_TIER_BACKGROUND_QUANTIZED ||
        decision->wake_window_ms < 16U ||
        decision->wake_window_ms > REAPER_AETHER_MAX_WINDOW_MS ||
        decision->background_quantum_ms > 200U ||
        (decision->flags & ~(REAPER_AETHER_DECISION_PROCESS_HINT |
                             REAPER_AETHER_DECISION_BATCH_BACKGROUND)) != 0U)
        return REAPER_AETHER_INVALID_CONTEXT;
    if (decision->tier == REAPER_AETHER_TIER_INTERACTIVE &&
        decision->background_quantum_ms != 0U)
        return REAPER_AETHER_INVALID_CONTEXT;
    return REAPER_AETHER_OK;
}

ReaperAetherStatus reaper_aether_policy_evaluate(
    const ReaperAetherTelemetry *telemetry,
    const ReaperAetherContext *context,
    ReaperAetherDecision *decision
) {
    ReaperAetherStatus status;
    if (decision == NULL || context == NULL)
        return REAPER_AETHER_INVALID_ARGUMENT;
    status = reaper_aether_telemetry_validate(telemetry);
    if (status != REAPER_AETHER_OK) return status;
    if ((context->flags & ~AETHER_KNOWN_CONTEXT_FLAGS) != 0U ||
        (unsigned)context->thermal_state >
            (unsigned)REAPER_AETHER_THERMAL_CRITICAL)
        return REAPER_AETHER_INVALID_CONTEXT;

    decision->profile = REAPER_AETHER_PROFILE_BALANCED;
    decision->tier = REAPER_AETHER_TIER_INTERACTIVE;
    decision->wake_window_ms = 16U;
    decision->background_quantum_ms = 0U;
    decision->flags = REAPER_AETHER_DECISION_PROCESS_HINT;

    if ((context->flags & (REAPER_AETHER_CONTEXT_INTERACTIVE |
                           REAPER_AETHER_CONTEXT_AUDIO_ACTIVE |
                           REAPER_AETHER_CONTEXT_REALTIME_NETWORK)) != 0U ||
        context->input_idle_ms < 500U ||
        context->p95_input_latency_us > REAPER_AETHER_INTERACTIVE_LATENCY_US) {
        decision->profile = context->thermal_state == REAPER_AETHER_THERMAL_CRITICAL
            ? REAPER_AETHER_PROFILE_QUIET : REAPER_AETHER_PROFILE_BALANCED;
    } else if (context->thermal_state == REAPER_AETHER_THERMAL_CRITICAL) {
        decision->profile = REAPER_AETHER_PROFILE_QUIET;
        decision->tier = REAPER_AETHER_TIER_BACKGROUND_ACTIVE;
        decision->wake_window_ms = 50U;
        decision->background_quantum_ms = 50U;
        decision->flags |= REAPER_AETHER_DECISION_BATCH_BACKGROUND;
    } else if ((context->flags & REAPER_AETHER_CONTEXT_PERFORMANCE_REQUESTED) != 0U ||
               (telemetry->flags & REAPER_AETHER_TELEMETRY_ON_AC) != 0U) {
        decision->profile = (context->flags &
            REAPER_AETHER_CONTEXT_PERFORMANCE_REQUESTED) != 0U
                ? REAPER_AETHER_PROFILE_PERFORMANCE
                : REAPER_AETHER_PROFILE_BALANCED;
    } else if ((telemetry->flags & REAPER_AETHER_TELEMETRY_ON_BATTERY) != 0U) {
        decision->profile = context->predicted_idle_ms >= 2000U
            ? REAPER_AETHER_PROFILE_ULTRA_SURVIVAL
            : REAPER_AETHER_PROFILE_ECO_2X;
        decision->tier = REAPER_AETHER_TIER_BACKGROUND_QUANTIZED;
        decision->wake_window_ms = context->predicted_idle_ms >= 2000U ? 200U : 50U;
        decision->background_quantum_ms = 200U;
        decision->flags |= REAPER_AETHER_DECISION_BATCH_BACKGROUND;
    }

    return reaper_aether_decision_validate(decision);
}

ReaperAetherStatus reaper_aether_apply_current_process_hint(
    const ReaperAetherPlatformOps *ops,
    uint32_t target_pid,
    const ReaperAetherDecision *decision
) {
    ReaperAetherStatus status = reaper_aether_decision_validate(decision);
    if (status != REAPER_AETHER_OK) return status;
    if (target_pid != 0U) return REAPER_AETHER_ACCESS_DENIED;
    if (ops == NULL ||
        (ops->capabilities & REAPER_AETHER_CAP_CURRENT_PROCESS_HINT) == 0U)
        return REAPER_AETHER_ACCESS_DENIED;
    if (ops->set_current_process_hint == NULL)
        return REAPER_AETHER_ADAPTER_UNAVAILABLE;
    status = ops->set_current_process_hint(
        ops->context, decision->profile, decision->tier
    );
    return status == REAPER_AETHER_OK ? REAPER_AETHER_OK
                                      : REAPER_AETHER_ADAPTER_FAILURE;
}

const char *reaper_aether_status_name(ReaperAetherStatus status) {
    switch (status) {
    case REAPER_AETHER_OK: return "ok";
    case REAPER_AETHER_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_AETHER_INVALID_ABI: return "invalid_abi";
    case REAPER_AETHER_INVALID_TELEMETRY: return "invalid_telemetry";
    case REAPER_AETHER_INVALID_CONTEXT: return "invalid_context";
    case REAPER_AETHER_ACCESS_DENIED: return "access_denied";
    case REAPER_AETHER_ADAPTER_UNAVAILABLE: return "adapter_unavailable";
    case REAPER_AETHER_ADAPTER_FAILURE: return "adapter_failure";
    default: return "unknown";
    }
}
