#ifndef REAPER_BAV_FEDERATION_H
#define REAPER_BAV_FEDERATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_BAV_FEDERATION_ABI_VERSION 1u
#define REAPER_BAV_ENDPOINT_MAX_FINDINGS 100000u
#define REAPER_BAV_ENDPOINT_MAX_FILES 100000u
#define REAPER_BAV_ENDPOINT_MAX_BYTES (1ull << 50)

typedef enum reaper_bav_source_verdict {
    REAPER_BAV_SOURCE_CLEAR = 0,
    REAPER_BAV_SOURCE_REVIEW = 1,
    REAPER_BAV_SOURCE_BLOCKED = 2
} reaper_bav_source_verdict;

typedef enum reaper_bav_endpoint_severity {
    REAPER_BAV_ENDPOINT_INFO = 0,
    REAPER_BAV_ENDPOINT_LOW = 1,
    REAPER_BAV_ENDPOINT_MEDIUM = 2,
    REAPER_BAV_ENDPOINT_HIGH = 3,
    REAPER_BAV_ENDPOINT_CRITICAL = 4
} reaper_bav_endpoint_severity;

typedef enum reaper_bav_federated_verdict {
    REAPER_BAV_FEDERATED_CLEAR = 0,
    REAPER_BAV_FEDERATED_REVIEW = 1,
    REAPER_BAV_FEDERATED_BLOCKED = 2,
    REAPER_BAV_FEDERATED_UNKNOWN = 3
} reaper_bav_federated_verdict;

typedef enum reaper_bav_endpoint_verdict {
    REAPER_BAV_ENDPOINT_RESULT_UNKNOWN = 0,
    REAPER_BAV_ENDPOINT_RESULT_CLEAR = 1,
    REAPER_BAV_ENDPOINT_RESULT_REVIEW = 2
} reaper_bav_endpoint_verdict;

typedef enum reaper_bav_federation_status {
    REAPER_BAV_FEDERATION_OK = 0,
    REAPER_BAV_FEDERATION_INVALID_ARGUMENT = -1,
    REAPER_BAV_FEDERATION_UNSUPPORTED_VERSION = -2,
    REAPER_BAV_FEDERATION_INVALID_INPUT = -3
} reaper_bav_federation_status;

typedef struct reaper_bav_federation_input_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t source_verdict;
    uint32_t source_risk_score;
    uint32_t source_findings_count;
    uint32_t endpoint_present;
    uint32_t endpoint_cancelled;
    uint32_t endpoint_skipped;
    uint32_t endpoint_failures;
    uint32_t endpoint_findings_count;
    uint32_t endpoint_max_severity;
    uint32_t reserved;
    uint64_t endpoint_files_scanned;
    uint64_t endpoint_bytes_scanned;
} reaper_bav_federation_input_v1;

typedef struct reaper_bav_federation_result_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t verdict;
    uint32_t endpoint_verdict;
    uint32_t risk_score;
    uint32_t endpoint_risk_score;
    uint32_t findings_count;
    uint32_t endpoint_complete;
} reaper_bav_federation_result_v1;

/*
 * Deterministic cross-repository merge policy.
 *
 * Missing or incomplete endpoint evidence can never yield CLEAR. Repository
 * BLOCKED remains dominant. Endpoint detections are REVIEW evidence only:
 * this function does not authorize quarantine, termination or host isolation.
 */
reaper_bav_federation_status reaper_bav_federate_v1(
    const reaper_bav_federation_input_v1 *input,
    reaper_bav_federation_result_v1 *result
);

const char *reaper_bav_federation_status_name(
    reaper_bav_federation_status status
);

#ifdef __cplusplus
}
#endif

#endif
