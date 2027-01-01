#ifndef REAPER_AETHER_POWER_H
#define REAPER_AETHER_POWER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_AETHER_ABI_VERSION UINT32_C(0x00040200)
#define REAPER_AETHER_MAX_WINDOW_MS UINT32_C(250)
#define REAPER_AETHER_INTERACTIVE_LATENCY_US UINT32_C(16600)

typedef enum {
    REAPER_AETHER_OK = 0,
    REAPER_AETHER_INVALID_ARGUMENT,
    REAPER_AETHER_INVALID_ABI,
    REAPER_AETHER_INVALID_TELEMETRY,
    REAPER_AETHER_INVALID_CONTEXT,
    REAPER_AETHER_ACCESS_DENIED,
    REAPER_AETHER_ADAPTER_UNAVAILABLE,
    REAPER_AETHER_ADAPTER_FAILURE
} ReaperAetherStatus;

typedef enum {
    REAPER_AETHER_PROFILE_BALANCED = 0,
    REAPER_AETHER_PROFILE_ECO_2X,
    REAPER_AETHER_PROFILE_ULTRA_SURVIVAL,
    REAPER_AETHER_PROFILE_PERFORMANCE,
    REAPER_AETHER_PROFILE_QUIET
} ReaperAetherProfile;

typedef enum {
    REAPER_AETHER_TIER_INTERACTIVE = 0,
    REAPER_AETHER_TIER_BACKGROUND_ACTIVE = 1,
    REAPER_AETHER_TIER_BACKGROUND_QUANTIZED = 2
} ReaperAetherTier;

typedef enum {
    REAPER_AETHER_THERMAL_UNKNOWN = 0,
    REAPER_AETHER_THERMAL_NORMAL,
    REAPER_AETHER_THERMAL_WARM,
    REAPER_AETHER_THERMAL_CRITICAL
} ReaperAetherThermalState;

enum {
    REAPER_AETHER_TELEMETRY_ON_AC = UINT32_C(1) << 0,
    REAPER_AETHER_TELEMETRY_ON_BATTERY = UINT32_C(1) << 1,
    REAPER_AETHER_TELEMETRY_DISPLAY_ON = UINT32_C(1) << 2,
    REAPER_AETHER_TELEMETRY_LID_CLOSED = UINT32_C(1) << 3,
    REAPER_AETHER_TELEMETRY_BATTERY_PRESENT = UINT32_C(1) << 4,
    REAPER_AETHER_TELEMETRY_BATTERY_PERCENT_VALID = UINT32_C(1) << 5,
    REAPER_AETHER_TELEMETRY_DISCHARGE_POWER_VALID = UINT32_C(1) << 6,
    REAPER_AETHER_TELEMETRY_CPU_COUNT_VALID = UINT32_C(1) << 7
};

enum {
    REAPER_AETHER_METRIC_PACKAGE_POWER = UINT32_C(1) << 0,
    REAPER_AETHER_METRIC_BATTERY_DISCHARGE = UINT32_C(1) << 1,
    REAPER_AETHER_METRIC_PACKAGE_C10 = UINT32_C(1) << 2,
    REAPER_AETHER_METRIC_CORE_C6 = UINT32_C(1) << 3,
    REAPER_AETHER_METRIC_GPU_RC6 = UINT32_C(1) << 4,
    REAPER_AETHER_METRIC_NVME_PS4 = UINT32_C(1) << 5
};

enum {
    REAPER_AETHER_CONTEXT_INTERACTIVE = UINT32_C(1) << 0,
    REAPER_AETHER_CONTEXT_AUDIO_ACTIVE = UINT32_C(1) << 1,
    REAPER_AETHER_CONTEXT_REALTIME_NETWORK = UINT32_C(1) << 2,
    REAPER_AETHER_CONTEXT_PERFORMANCE_REQUESTED = UINT32_C(1) << 3
};

enum {
    REAPER_AETHER_DECISION_PROCESS_HINT = UINT32_C(1) << 0,
    REAPER_AETHER_DECISION_BATCH_BACKGROUND = UINT32_C(1) << 1
};

enum {
    /* This capability permits a hint for the current application only. */
    REAPER_AETHER_CAP_CURRENT_PROCESS_HINT = UINT32_C(1) << 0
};

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t sample_monotonic_ns;
    uint32_t flags;
    uint32_t valid_metrics;
    uint64_t power_package_uw;
    uint64_t power_battery_discharge_uw;
    uint32_t package_c10_basis_points;
    uint32_t core_c6_basis_points;
    uint32_t gpu_rc6_basis_points;
    uint32_t nvme_ps4_basis_points;
    uint32_t battery_percent;
    uint32_t online_cpu_count;
} ReaperAetherTelemetry;

typedef struct {
    uint32_t flags;
    uint32_t input_idle_ms;
    uint32_t p95_input_latency_us;
    uint32_t predicted_idle_ms;
    ReaperAetherThermalState thermal_state;
} ReaperAetherContext;

typedef struct {
    ReaperAetherProfile profile;
    ReaperAetherTier tier;
    uint32_t wake_window_ms;
    uint32_t background_quantum_ms;
    uint32_t flags;
} ReaperAetherDecision;

typedef struct {
    void *context;
    uint32_t capabilities;
    ReaperAetherStatus (*set_current_process_hint)(
        void *context, ReaperAetherProfile profile, ReaperAetherTier tier
    );
} ReaperAetherPlatformOps;

ReaperAetherStatus reaper_aether_telemetry_validate(
    const ReaperAetherTelemetry *telemetry
);

ReaperAetherStatus reaper_aether_policy_evaluate(
    const ReaperAetherTelemetry *telemetry,
    const ReaperAetherContext *context,
    ReaperAetherDecision *decision
);

ReaperAetherStatus reaper_aether_decision_validate(
    const ReaperAetherDecision *decision
);

/*
 * target_pid must be zero, meaning the current process. The callback is a
 * user-mode power hint, not a frequency, voltage, MSR, MMIO or firmware write.
 */
ReaperAetherStatus reaper_aether_apply_current_process_hint(
    const ReaperAetherPlatformOps *ops,
    uint32_t target_pid,
    const ReaperAetherDecision *decision
);

const char *reaper_aether_status_name(ReaperAetherStatus status);

#ifdef __cplusplus
}
#endif

#endif
