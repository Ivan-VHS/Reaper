#include "reaper/bav_federation.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <string.h>

static reaper_bav_federation_input_v1 make_input(void)
{
    reaper_bav_federation_input_v1 input;
    (void)memset(&input, 0, sizeof(input));
    input.struct_size = (uint32_t)sizeof(input);
    input.version = REAPER_BAV_FEDERATION_ABI_VERSION;
    input.source_verdict = REAPER_BAV_SOURCE_CLEAR;
    return input;
}

static void test_missing_and_incomplete_endpoint_never_clear(void)
{
    reaper_bav_federation_input_v1 input = make_input();
    reaper_bav_federation_result_v1 result;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_UNKNOWN);
    assert(result.endpoint_verdict == REAPER_BAV_ENDPOINT_RESULT_UNKNOWN);

    input.endpoint_present = 1u;
    input.endpoint_skipped = 1u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_UNKNOWN);
    assert(result.endpoint_complete == 0u);
}

static void test_clean_endpoint_and_source_review(void)
{
    reaper_bav_federation_input_v1 input = make_input();
    reaper_bav_federation_result_v1 result;
    input.endpoint_present = 1u;
    input.endpoint_files_scanned = 22u;
    input.endpoint_bytes_scanned = 8192u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_CLEAR);
    assert(result.endpoint_verdict == REAPER_BAV_ENDPOINT_RESULT_CLEAR);

    input.source_verdict = REAPER_BAV_SOURCE_REVIEW;
    input.source_risk_score = 35u;
    input.source_findings_count = 2u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_REVIEW);
    assert(result.risk_score == 35u);
    assert(result.findings_count == 2u);
}

static void test_endpoint_detection_is_review_not_block(void)
{
    reaper_bav_federation_input_v1 input = make_input();
    reaper_bav_federation_result_v1 result;
    input.endpoint_present = 1u;
    input.endpoint_findings_count = 2u;
    input.endpoint_max_severity = REAPER_BAV_ENDPOINT_HIGH;
    input.endpoint_files_scanned = 40u;
    input.endpoint_bytes_scanned = 65536u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_REVIEW);
    assert(result.endpoint_verdict == REAPER_BAV_ENDPOINT_RESULT_REVIEW);
    assert(result.risk_score == 70u);
    assert(result.findings_count == 2u);
}

static void test_blocked_source_keeps_precedence(void)
{
    reaper_bav_federation_input_v1 input = make_input();
    reaper_bav_federation_result_v1 result;
    input.source_verdict = REAPER_BAV_SOURCE_BLOCKED;
    input.source_risk_score = 100u;
    input.source_findings_count = 1u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_OK);
    assert(result.verdict == REAPER_BAV_FEDERATED_BLOCKED);
}

static void test_invalid_state_combinations_are_rejected(void)
{
    reaper_bav_federation_input_v1 input = make_input();
    reaper_bav_federation_result_v1 result;
    input.endpoint_findings_count = 1u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_INVALID_INPUT);

    input = make_input();
    input.endpoint_present = 1u;
    input.endpoint_findings_count = 1u;
    input.endpoint_max_severity = REAPER_BAV_ENDPOINT_MEDIUM;
    input.endpoint_cancelled = 2u;
    assert(reaper_bav_federate_v1(&input, &result) == REAPER_BAV_FEDERATION_INVALID_INPUT);

    input = make_input();
    input.version = 2u;
    assert(reaper_bav_federate_v1(&input, &result) ==
           REAPER_BAV_FEDERATION_UNSUPPORTED_VERSION);
    assert(reaper_bav_federate_v1(NULL, &result) ==
           REAPER_BAV_FEDERATION_INVALID_ARGUMENT);
}

int main(void)
{
    test_missing_and_incomplete_endpoint_never_clear();
    test_clean_endpoint_and_source_review();
    test_endpoint_detection_is_review_not_block();
    test_blocked_source_keeps_precedence();
    test_invalid_state_combinations_are_rejected();
    return 0;
}
