#ifndef IVHS_FRAMEWORK_SCALE3_H
#define IVHS_FRAMEWORK_SCALE3_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IVHS_FW3_MAX_FRAMEWORKS 128u
#define IVHS_FW3_MAX_DEPENDENCIES 16u
#define IVHS_FW3_MAX_CAPABILITIES 32u

typedef enum IvhsFw3Result {
    IVHS_FW3_OK = 0,
    IVHS_FW3_INVALID_ARGUMENT,
    IVHS_FW3_INVALID_MANIFEST,
    IVHS_FW3_DUPLICATE_ID,
    IVHS_FW3_MISSING_DEPENDENCY,
    IVHS_FW3_DEPENDENCY_CYCLE,
    IVHS_FW3_BUFFER_TOO_SMALL
} IvhsFw3Result;

typedef struct IvhsFw3Descriptor {
    const char *id;
    const char *version; /* canonical numeric major.minor.patch */
    const char *domain;
    const char *const *dependencies;
    size_t dependency_count;
    const char *const *capabilities;
    size_t capability_count;
} IvhsFw3Descriptor;

typedef struct IvhsFw3Health {
    uint64_t invocations;
    uint64_t successes;
    uint64_t failures;
    uint64_t last_duration_ms;
    uint64_t max_duration_ms;
    uint32_t last_diagnostic;
} IvhsFw3Health;

/* Layer 1: validate identity, version, dependencies and capability contracts. */
IvhsFw3Result ivhs_fw3_validate(
    const IvhsFw3Descriptor *items,
    size_t count
);

/* Layer 2: return a deterministic dependency-first execution order. */
IvhsFw3Result ivhs_fw3_resolve(
    const IvhsFw3Descriptor *items,
    size_t count,
    size_t *order,
    size_t capacity,
    size_t *written
);

int ivhs_fw3_supports(
    const IvhsFw3Descriptor *item,
    const char *capability
);

/* Layer 3: record bounded, caller-owned runtime evidence. */
void ivhs_fw3_health_record(
    IvhsFw3Health *health,
    int success,
    uint64_t duration_ms,
    uint32_t diagnostic_code
);

int ivhs_fw3_health_ready(const IvhsFw3Health *health);
const char *ivhs_fw3_result_name(IvhsFw3Result result);

#ifdef __cplusplus
}
#endif

#endif
