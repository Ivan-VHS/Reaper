#include "reaper/provider_transport.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint64_t now_ns;
    uint32_t authorize_calls;
    uint32_t exchange_calls;
    int deny;
    int late;
    int bad_request_id;
    int over_budget;
    int remote_error;
} HostFixture;

static void put_u16(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)(value >> 8); out[1] = (uint8_t)value;
}
static void put_u32(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)(value >> 24); out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8); out[3] = (uint8_t)value;
}
static void put_u64(uint8_t *out, uint64_t value) {
    for (uint32_t i = 0U; i < 8U; ++i) out[i] = (uint8_t)(value >> (56U - i * 8U));
}
static uint64_t now_ns(void *context) {
    return ((HostFixture *)context)->now_ns;
}
static ReaperProviderStatus authorize(const ReaperProviderRequestV1 *request, void *context) {
    HostFixture *fixture = (HostFixture *)context;
    fixture->authorize_calls++;
    assert(strcmp(request->provider_id, "dind.local") == 0);
    assert((request->required_permissions & REAPER_PROVIDER_PERMISSION_READ) != 0U);
    return fixture->deny ? REAPER_PROVIDER_PERMISSION_DENIED : REAPER_PROVIDER_OK;
}
static ReaperProviderStatus exchange(const uint8_t *request_frame, uint32_t request_size,
    uint8_t *response_frame, uint32_t response_capacity, uint32_t *response_size,
    uint64_t deadline_ns, void *context) {
    HostFixture *fixture = (HostFixture *)context;
    uint64_t request_id = 0U;
    static const char revision[] = "0123456789abcdef0123456789abcdef01234567";
    fixture->exchange_calls++;
    assert(request_size >= REAPER_PROVIDER_REQUEST_HEADER_BYTES);
    assert(memcmp(request_frame, "RPRQ", 4U) == 0);
    assert(response_capacity >= REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 3U);
    assert(deadline_ns > fixture->now_ns);
    for (uint32_t i = 8U; i < 16U; ++i)
        request_id = (request_id << 8) | (uint64_t)request_frame[i];
    if (fixture->bad_request_id) request_id++;
    if (fixture->late) fixture->now_ns = deadline_ns + 1U;
    memset(response_frame, 0, REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 3U);
    memcpy(response_frame, "RPRS", 4U);
    put_u16(response_frame + 4U, 1U);
    put_u16(response_frame + 6U, fixture->remote_error ? 7U : 0U);
    put_u64(response_frame + 8U, request_id);
    put_u32(response_frame + 16U, fixture->remote_error ? 0U : 3U);
    put_u64(response_frame + 20U, fixture->over_budget ? 1001U : 10U);
    put_u64(response_frame + 28U, 64U);
    put_u32(response_frame + 36U, 1U);
    memcpy(response_frame + 40U, revision, sizeof revision);
    if (fixture->remote_error) memcpy(response_frame + 104U, "provider-failed", sizeof "provider-failed");
    if (!fixture->remote_error)
        memcpy(response_frame + REAPER_PROVIDER_RESPONSE_HEADER_BYTES, "yes", 3U);
    *response_size = REAPER_PROVIDER_RESPONSE_HEADER_BYTES + (fixture->remote_error ? 0U : 3U);
    return REAPER_PROVIDER_OK;
}
static ReaperProviderRequestV1 make_request(const uint8_t *payload) {
    ReaperProviderRequestV1 request;
    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.protocol_version = REAPER_PROVIDER_TRANSPORT_ABI_V1;
    request.request_id = 77U;
    memcpy(request.provider_id, "dind.local", sizeof "dind.local");
    memcpy(request.operation_id, "production.plan.validate", sizeof "production.plan.validate");
    memcpy(request.contract_id, "dind.production-plan", sizeof "dind.production-plan");
    memcpy(request.contract_version, "v1", sizeof "v1");
    memcpy(request.principal_id, "reaper-ci", sizeof "reaper-ci");
    memcpy(request.capability_id, "media.plan.read", sizeof "media.plan.read");
    request.required_permissions = REAPER_PROVIDER_PERMISSION_READ;
    request.payload = payload;
    request.payload_size = 3U;
    request.budget.max_request_bytes = 32U;
    request.budget.max_response_bytes = 32U;
    request.budget.max_work_units = 1000U;
    request.budget.max_memory_bytes = 4096U;
    request.budget.max_open_handles = 4U;
    request.budget.timeout_ms = 100U;
    return request;
}
static ReaperProviderStatus call_fixture(HostFixture *fixture,
    ReaperProviderRequestV1 *request, uint8_t *output, uint32_t output_capacity,
    uint8_t *request_frame, uint8_t *response_frame, ReaperProviderResultV1 *result) {
    ReaperProviderHostV1 host;
    memset(&host, 0, sizeof host);
    host.struct_size = (uint32_t)sizeof host;
    host.authorize = authorize;
    host.monotonic_now_ns = now_ns;
    host.exchange = exchange;
    host.host_context = fixture;
    memset(result, 0, sizeof *result);
    result->struct_size = (uint32_t)sizeof *result;
    result->protocol_version = REAPER_PROVIDER_TRANSPORT_ABI_V1;
    result->payload = output;
    result->payload_capacity = output_capacity;
    return reaper_provider_transport_call_v1(request, result, &host,
        request_frame, REAPER_PROVIDER_REQUEST_HEADER_BYTES + 128U,
        response_frame, REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 128U);
}
static void happy_path_round_trips_a_bounded_result(void) {
    const uint8_t payload[] = {'a', 'r', 't'};
    uint8_t output[16] = {0}, request_frame[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 128U];
    uint8_t response_frame[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 128U];
    ReaperProviderResultV1 result;
    HostFixture fixture = {UINT64_C(1000000000), 0U, 0U, 0, 0, 0, 0, 0};
    ReaperProviderRequestV1 request = make_request(payload);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_OK);
    assert(fixture.authorize_calls == 1U && fixture.exchange_calls == 1U);
    assert(result.request_id == 77U && result.payload_size == 3U && memcmp(output, "yes", 3U) == 0);
    assert(strcmp(result.provider_revision, "0123456789abcdef0123456789abcdef01234567") == 0);
    assert(strcmp(result.error_code, "") == 0 && result.work_units == 10U);
}
static void permissions_and_arguments_fail_closed(void) {
    const uint8_t payload[] = {'a', 'r', 't'};
    uint8_t output[16], request_frame[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 128U];
    uint8_t response_frame[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 128U];
    ReaperProviderResultV1 result;
    HostFixture fixture = {UINT64_C(1000000000), 0U, 0U, 1, 0, 0, 0, 0};
    ReaperProviderRequestV1 request = make_request(payload);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_PERMISSION_DENIED);
    assert(fixture.exchange_calls == 0U);
    fixture.deny = 0; request.request_id = 0U;
    assert(reaper_provider_request_validate_v1(&request) == REAPER_PROVIDER_INVALID_IDENTITY);
    request = make_request(payload); request.required_permissions = 0U;
    assert(reaper_provider_request_validate_v1(&request) == REAPER_PROVIDER_INVALID_REQUEST);
    request = make_request(payload); request.budget.timeout_ms = REAPER_PROVIDER_MAX_TIMEOUT_MS + 1U;
    assert(reaper_provider_request_validate_v1(&request) == REAPER_PROVIDER_INVALID_REQUEST);
    request = make_request(payload); request.payload_size = 33U;
    assert(reaper_provider_request_validate_v1(&request) == REAPER_PROVIDER_RESOURCE_LIMIT);
}
static void timeout_and_remote_failures_are_preserved(void) {
    const uint8_t payload[] = {'a', 'r', 't'};
    uint8_t output[16], request_frame[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 128U];
    uint8_t response_frame[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 128U];
    ReaperProviderResultV1 result;
    HostFixture fixture = {UINT64_C(1000000000), 0U, 0U, 0, 1, 0, 0, 0};
    ReaperProviderRequestV1 request = make_request(payload);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_TIMEOUT);
    fixture.late = 0; fixture.remote_error = 1; fixture.now_ns = UINT64_C(1000000000);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_REMOTE_FAILURE);
    assert(strcmp(result.error_code, "provider-failed") == 0);
}
static void malformed_and_over_budget_results_are_rejected(void) {
    const uint8_t payload[] = {'a', 'r', 't'};
    uint8_t output[16], request_frame[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 128U];
    uint8_t response_frame[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 128U];
    ReaperProviderResultV1 result;
    HostFixture fixture = {UINT64_C(1000000000), 0U, 0U, 0, 0, 1, 0, 0};
    ReaperProviderRequestV1 request = make_request(payload);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_PROTOCOL_FAILURE);
    fixture.bad_request_id = 0; fixture.over_budget = 1; fixture.now_ns = UINT64_C(1000000000);
    assert(call_fixture(&fixture, &request, output, sizeof output, request_frame, response_frame, &result) == REAPER_PROVIDER_RESOURCE_LIMIT);
    assert(strcmp(reaper_provider_status_name(REAPER_PROVIDER_TIMEOUT), "timeout") == 0);
}
int main(void) {
    happy_path_round_trips_a_bounded_result();
    permissions_and_arguments_fail_closed();
    timeout_and_remote_failures_are_preserved();
    malformed_and_over_budget_results_are_rejected();
    puts("reaper provider transport v1: 4 test groups passed");
    return 0;
}
