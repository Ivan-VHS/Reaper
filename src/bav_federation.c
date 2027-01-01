#include "reaper/bav_federation.h"

static int valid_boolean(uint32_t value)
{
    return value <= 1u;
}

static uint32_t endpoint_risk(uint32_t severity)
{
    switch (severity) {
        case REAPER_BAV_ENDPOINT_INFO:
            return 0u;
        case REAPER_BAV_ENDPOINT_LOW:
            return 20u;
        case REAPER_BAV_ENDPOINT_MEDIUM:
            return 40u;
        case REAPER_BAV_ENDPOINT_HIGH:
            return 70u;
        case REAPER_BAV_ENDPOINT_CRITICAL:
            return 100u;
        default:
            return 0u;
    }
}

reaper_bav_federation_status reaper_bav_federate_v1(
    const reaper_bav_federation_input_v1 *input,
    reaper_bav_federation_result_v1 *result
)
{
    if (input == 0 || result == 0) {
        return REAPER_BAV_FEDERATION_INVALID_ARGUMENT;
    }
    if (input->struct_size != (uint32_t)sizeof(*input) ||
        input->version != REAPER_BAV_FEDERATION_ABI_VERSION) {
        return REAPER_BAV_FEDERATION_UNSUPPORTED_VERSION;
    }
    if (input->source_verdict > (uint32_t)REAPER_BAV_SOURCE_BLOCKED ||
        input->source_risk_score > 100u ||
        input->endpoint_findings_count > REAPER_BAV_ENDPOINT_MAX_FINDINGS ||
        input->endpoint_max_severity > (uint32_t)REAPER_BAV_ENDPOINT_CRITICAL ||
        !valid_boolean(input->endpoint_present) ||
        !valid_boolean(input->endpoint_cancelled) ||
        input->reserved != 0u ||
        input->endpoint_files_scanned > REAPER_BAV_ENDPOINT_MAX_FILES ||
        input->endpoint_bytes_scanned > REAPER_BAV_ENDPOINT_MAX_BYTES) {
        return REAPER_BAV_FEDERATION_INVALID_INPUT;
    }

    if (input->endpoint_present == 0u) {
        if (input->endpoint_cancelled != 0u || input->endpoint_skipped != 0u ||
            input->endpoint_failures != 0u || input->endpoint_findings_count != 0u ||
            input->endpoint_max_severity != (uint32_t)REAPER_BAV_ENDPOINT_INFO ||
            input->endpoint_files_scanned != 0u || input->endpoint_bytes_scanned != 0u) {
            return REAPER_BAV_FEDERATION_INVALID_INPUT;
        }
    } else if ((input->endpoint_findings_count == 0u &&
                input->endpoint_max_severity != (uint32_t)REAPER_BAV_ENDPOINT_INFO) ||
               (input->endpoint_findings_count > 0u &&
                input->endpoint_max_severity == (uint32_t)REAPER_BAV_ENDPOINT_INFO)) {
        return REAPER_BAV_FEDERATION_INVALID_INPUT;
    }

    reaper_bav_federation_result_v1 output;
    output.struct_size = (uint32_t)sizeof(output);
    output.version = REAPER_BAV_FEDERATION_ABI_VERSION;
    output.endpoint_complete = input->endpoint_present != 0u &&
        input->endpoint_cancelled == 0u &&
        input->endpoint_skipped == 0u &&
        input->endpoint_failures == 0u;
    output.endpoint_risk_score = input->endpoint_findings_count == 0u
        ? 0u : endpoint_risk(input->endpoint_max_severity);
    output.endpoint_verdict = REAPER_BAV_ENDPOINT_RESULT_UNKNOWN;
    if (input->endpoint_present != 0u) {
        if (input->endpoint_findings_count > 0u) {
            output.endpoint_verdict = REAPER_BAV_ENDPOINT_RESULT_REVIEW;
        } else if (output.endpoint_complete != 0u) {
            output.endpoint_verdict = REAPER_BAV_ENDPOINT_RESULT_CLEAR;
        }
    }

    output.findings_count = input->source_findings_count +
        input->endpoint_findings_count;
    if (output.findings_count < input->source_findings_count) {
        return REAPER_BAV_FEDERATION_INVALID_INPUT;
    }

    output.risk_score = input->source_risk_score > output.endpoint_risk_score
        ? input->source_risk_score : output.endpoint_risk_score;

    if (input->source_verdict == (uint32_t)REAPER_BAV_SOURCE_BLOCKED) {
        output.verdict = REAPER_BAV_FEDERATED_BLOCKED;
    } else if (input->source_verdict == (uint32_t)REAPER_BAV_SOURCE_REVIEW ||
               input->endpoint_findings_count > 0u) {
        output.verdict = REAPER_BAV_FEDERATED_REVIEW;
    } else if (output.endpoint_complete == 0u) {
        output.verdict = REAPER_BAV_FEDERATED_UNKNOWN;
    } else {
        output.verdict = REAPER_BAV_FEDERATED_CLEAR;
    }

    *result = output;
    return REAPER_BAV_FEDERATION_OK;
}

const char *reaper_bav_federation_status_name(
    reaper_bav_federation_status status
)
{
    switch (status) {
        case REAPER_BAV_FEDERATION_OK:
            return "ok";
        case REAPER_BAV_FEDERATION_INVALID_ARGUMENT:
            return "invalid argument";
        case REAPER_BAV_FEDERATION_UNSUPPORTED_VERSION:
            return "unsupported federation ABI version or size";
        case REAPER_BAV_FEDERATION_INVALID_INPUT:
            return "invalid BAV federation input";
        default:
            return "unknown BAV federation status";
    }
}
