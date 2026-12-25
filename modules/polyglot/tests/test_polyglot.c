#include "reaper/polyglot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    MOCK_OK = 0,
    MOCK_FAIL = 1,
    MOCK_OVERSIZE = 2,
    MOCK_INVALID_JSON = 3
} MockBehavior;

typedef struct {
    MockBehavior behavior;
    size_t calls;
} MockAdapterState;

static int mock_dispatch(
    void *context,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    static const char success_response[] = "{\"ok\":true,\"value\":42}";
    MockAdapterState *state = (MockAdapterState *)context;
    size_t response_length = sizeof success_response - 1U;
    assert(state != NULL);
    assert(request != NULL);
    assert(response_json != NULL);
    assert(response_size != NULL);
    ++state->calls;

    if (state->behavior == MOCK_FAIL) {
        if (diagnostic != NULL && diagnostic_capacity > 0U)
            (void)snprintf(diagnostic, diagnostic_capacity, "mock runtime rejected the call");
        return -1;
    }
    if (state->behavior == MOCK_OVERSIZE) {
        *response_size = response_capacity + 1U;
        return 0;
    }
    if (state->behavior == MOCK_INVALID_JSON) {
        if (response_capacity >= 2U) {
            response_json[0] = '[';
            response_json[1] = ']';
            *response_size = 2U;
            return 0;
        }
        return -1;
    }
    if (response_length > response_capacity) return -1;
    memcpy(response_json, success_response, response_length);
    *response_size = response_length;
    return 0;
}

static int authorize_call(
    void *context,
    const ReaperPolyglotAdapterV1 *adapter,
    const ReaperPolyglotRequestV1 *request,
    const char *capability_token,
    size_t capability_token_size
) {
    size_t *authorization_count = (size_t *)context;
    static const char accepted_token[] = "host-grant-2026";
    assert(adapter != NULL);
    assert(request != NULL);
    assert(strcmp(adapter->language_id, "javascript") == 0);
    assert(strcmp(adapter->runtime_id, "node") == 0);
    assert(request->operation == REAPER_POLYGLOT_OPERATION_CALL);
    ++*authorization_count;
    return capability_token_size == sizeof accepted_token - 1U &&
           memcmp(capability_token, accepted_token, capability_token_size) == 0
        ? 0 : -1;
}

static ReaperPolyglotAdapterV1 make_adapter(
    const char *language_id,
    const char *runtime_id,
    ReaperPolyglotVerification verification,
    uint64_t capabilities,
    MockAdapterState *state
) {
    ReaperPolyglotAdapterV1 adapter = {0};
    adapter.abi_version = REAPER_POLYGLOT_ABI_VERSION;
    adapter.struct_size = (uint32_t)sizeof adapter;
    (void)snprintf(adapter.language_id, sizeof adapter.language_id, "%s", language_id);
    (void)snprintf(adapter.runtime_id, sizeof adapter.runtime_id, "%s", runtime_id);
    (void)snprintf(adapter.runtime_version, sizeof adapter.runtime_version, "22.1.0");
    adapter.capabilities = capabilities;
    adapter.verification = verification;
    adapter.dispatch = mock_dispatch;
    adapter.context = state;
    return adapter;
}

static ReaperPolyglotRequestV1 make_request(ReaperPolyglotOperation operation) {
    static const char call_json[] =
        "{\"schema\":\"vhs.module-call.v1\",\"contract_id\":\"demo.add\","
        "\"abi_version\":1,\"request_id\":\"req-1\",\"function_id\":\"add\","
        "\"argument_types\":[\"i64\",\"i64\"],\"arguments\":[20,22],"
        "\"result_type\":\"i64\",\"ownership\":\"borrowed\",\"effects\":[],"
        "\"budget\":{\"memory_bytes\":4096,\"steps\":100,\"wall_time_ms\":50}}";
    ReaperPolyglotRequestV1 request = {0};
    request.abi_version = REAPER_POLYGLOT_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof request;
    request.operation = operation;
    request.request_json = call_json;
    request.request_json_size = (uint64_t)(sizeof call_json - 1U);
    request.memory_budget_bytes = 4096U;
    request.step_budget = 100U;
    request.wall_time_ms = 50U;
    return request;
}

int main(void) {
    ReaperPolyglotRegistryV1 registry;
    ReaperPolyglotAdapterV1 storage[3];
    ReaperPolyglotPolicyV1 policy = {0};
    ReaperPolyglotAdapterV1 javascript;
    ReaperPolyglotAdapterV1 sql;
    ReaperPolyglotAdapterV1 csharp;
    ReaperPolyglotAdapterV1 invalid_adapter;
    MockAdapterState javascript_state = {MOCK_OK, 0U};
    MockAdapterState sql_state = {MOCK_OK, 0U};
    MockAdapterState csharp_state = {MOCK_OK, 0U};
    ReaperPolyglotRequestV1 request;
    ReaperPolyglotRouteV1 route = {0};
    char response[128];
    char diagnostic[REAPER_POLYGLOT_DIAGNOSTIC_BYTES];
    size_t response_size = 999U;
    size_t authorization_count = 0U;
    static const char invalid_json[] = "{\"source\": [1, 2, }";
    static const char invalid_utf8[] = {'{', '"', 'x', '"', ':', '"', (char)0xC0,
                                        (char)0xAF, '"', '}', '\0'};
    char deep_json[160];
    size_t deep_length;
    size_t depth_index;

    policy.abi_version = REAPER_POLYGLOT_ABI_VERSION;
    policy.struct_size = (uint32_t)sizeof policy;
    policy.allowed_capabilities = REAPER_POLYGLOT_CAP_INSPECT |
                                  REAPER_POLYGLOT_CAP_VALIDATE |
                                  REAPER_POLYGLOT_CAP_CALL;
    policy.max_request_bytes = 16384U;
    policy.max_response_bytes = 128U;
    policy.max_memory_bytes = 8192U;
    policy.max_steps = 1000U;
    policy.max_wall_time_ms = 1000U;
    policy.authorize = authorize_call;
    policy.authorization_context = &authorization_count;

    assert(reaper_polyglot_registry_init(&registry, storage, 3U, &policy,
                                          diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    invalid_adapter = make_adapter("broken", "runtime", REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY,
                                   REAPER_POLYGLOT_CAP_INSPECT | REAPER_POLYGLOT_CAP_EXECUTE,
                                   &sql_state);
    assert(reaper_polyglot_register_adapter(&registry, &invalid_adapter,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);
    invalid_adapter = make_adapter("BadLanguage", "runtime", REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY,
                                   REAPER_POLYGLOT_CAP_INSPECT, &sql_state);
    assert(reaper_polyglot_register_adapter(&registry, &invalid_adapter,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_INVALID_ARGUMENT);
    javascript = make_adapter("javascript", "node", REAPER_POLYGLOT_ADAPTER_VERIFIED,
                              REAPER_POLYGLOT_CAP_INSPECT | REAPER_POLYGLOT_CAP_VALIDATE |
                              REAPER_POLYGLOT_CAP_COMPILE | REAPER_POLYGLOT_CAP_CALL,
                              &javascript_state);
    sql = make_adapter("sql", "sqlite", REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY,
                       REAPER_POLYGLOT_CAP_INSPECT | REAPER_POLYGLOT_CAP_VALIDATE,
                       &sql_state);
    csharp = make_adapter("csharp", "dotnet", REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY,
                          REAPER_POLYGLOT_CAP_INSPECT | REAPER_POLYGLOT_CAP_VALIDATE,
                          &csharp_state);

    assert(reaper_polyglot_register_adapter(&registry, &javascript,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_register_adapter(&registry, &javascript,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_DUPLICATE);
    assert(reaper_polyglot_register_adapter(&registry, &sql,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_register_adapter(&registry, &csharp,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    invalid_adapter = make_adapter("rust", "rustc", REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY,
                                   REAPER_POLYGLOT_CAP_INSPECT, &sql_state);
    assert(reaper_polyglot_register_adapter(&registry, &invalid_adapter,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_LIMIT);
    assert(reaper_polyglot_adapter_count(&registry) == 3U);
    assert(reaper_polyglot_adapter_at(&registry, 0U) != NULL);
    assert(reaper_polyglot_adapter_at(&registry, 2U) != NULL);
    assert(reaper_polyglot_adapter_at(&registry, 3U) == NULL);

    response_size = 999U;
    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_REGISTRY_NOT_SEALED);
    assert(response_size == 0U);
    assert(reaper_polyglot_registry_seal(&registry, diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_register_adapter(&registry, &sql,
                                             diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_REGISTRY_SEALED);

    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(response_size == strlen("{\"ok\":true,\"value\":42}"));
    assert(memcmp(response, "{\"ok\":true,\"value\":42}", response_size) == 0);
    assert(javascript_state.calls == 1U);

    request = make_request(REAPER_POLYGLOT_OPERATION_CALL);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);
    assert(javascript_state.calls == 1U);
    request.capability_token = "not-a-host-grant";
    request.capability_token_size = (uint64_t)strlen(request.capability_token);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);
    request.capability_token = "host-grant-2026";
    request.capability_token_size = (uint64_t)strlen(request.capability_token);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(authorization_count == 2U);
    assert(javascript_state.calls == 2U);

    assert(reaper_polyglot_dispatch(&registry, "missing", "runtime", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_NOT_FOUND);
    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    assert(reaper_polyglot_dispatch(&registry, "missing", "runtime", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_NOT_FOUND);
    assert(reaper_polyglot_dispatch(&registry, "sql", "sqlite", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_dispatch(&registry, "csharp", "dotnet", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    request = make_request(REAPER_POLYGLOT_OPERATION_CALL);
    request.capability_token = "host-grant-2026";
    request.capability_token_size = (uint64_t)strlen(request.capability_token);
    assert(reaper_polyglot_dispatch(&registry, "sql", "sqlite", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_UNSUPPORTED);

    route.abi_version = REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION;
    route.struct_size = (uint32_t)sizeof route;
    route.authority = REAPER_POLYGLOT_AUTHORITY_SUBORDINATE;
    route.transport = REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI;
    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          request.operation, diagnostic,
                                          sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_dispatch_routed(&registry, "javascript", "node", &route,
                                           &request, response, sizeof response,
                                           &response_size, diagnostic,
                                           sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(javascript_state.calls == 3U);

    /* Reject a truncated request descriptor before reading its operation. */
    request.struct_size = (uint32_t)sizeof request - 1U;
    response_size = 999U;
    assert(reaper_polyglot_dispatch_routed(&registry, "javascript", "node", &route,
                                           &request, response, sizeof response,
                                           &response_size, diagnostic,
                                           sizeof diagnostic) == REAPER_POLYGLOT_ABI_MISMATCH);
    assert(response_size == 0U);
    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);

    /* L1 requires a host-verified adapter. */
    assert(reaper_polyglot_route_validate(&registry, "sql", "sqlite", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_ACCESS_DENIED);

    route.authority = REAPER_POLYGLOT_AUTHORITY_ADAPTER;
    assert(reaper_polyglot_route_validate(&registry, "sql", "sqlite", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(reaper_polyglot_dispatch_routed(&registry, "sql", "sqlite", &route,
                                           &request, response, sizeof response,
                                           &response_size, diagnostic,
                                           sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(sql_state.calls == 2U);

    route.authority = REAPER_POLYGLOT_AUTHORITY_CORE;
    response_size = 999U;
    assert(reaper_polyglot_dispatch_routed(&registry, "javascript", "node", &route,
                                           &request, response, sizeof response,
                                           &response_size, diagnostic,
                                           sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);
    assert(response_size == 0U);
    assert(javascript_state.calls == 3U);

    route.authority = REAPER_POLYGLOT_AUTHORITY_SANDBOX;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_ACCESS_DENIED);
    route.transport = REAPER_POLYGLOT_TRANSPORT_ASYNC_IPC;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_UNSUPPORTED);

    route.authority = REAPER_POLYGLOT_AUTHORITY_ADAPTER;
    route.transport = REAPER_POLYGLOT_TRANSPORT_ASYNC_IPC;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_UNSUPPORTED);
    route.transport = REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_UNSUPPORTED);
    route.transport = REAPER_POLYGLOT_TRANSPORT_PARALLEL_STREAM;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_UNSUPPORTED);
    route.transport = REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI;

    /* L2 may inspect an unverified adapter, but cannot execute it. */
    request = make_request(REAPER_POLYGLOT_OPERATION_CALL);
    request.capability_token = "host-grant-2026";
    request.capability_token_size = (uint64_t)strlen(request.capability_token);
    assert(reaper_polyglot_route_validate(&registry, "sql", "sqlite", &route,
                                          request.operation, diagnostic,
                                          sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);

    request = make_request(REAPER_POLYGLOT_OPERATION_CALL);
    request.capability_token = "host-grant-2026";
    request.capability_token_size = (uint64_t)strlen(request.capability_token);
    assert(reaper_polyglot_dispatch_routed(&registry, "javascript", "node", &route,
                                           &request, response, sizeof response,
                                           &response_size, diagnostic,
                                           sizeof diagnostic) == REAPER_POLYGLOT_OK);
    assert(authorization_count == 3U);
    assert(javascript_state.calls == 4U);

    route.abi_version = REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION + 1U;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_ABI_MISMATCH);
    route.abi_version = REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION;
    route.authority = (ReaperPolyglotAuthorityLevel)99;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_INVALID_ARGUMENT);
    route.authority = REAPER_POLYGLOT_AUTHORITY_ADAPTER;
    route.transport = (ReaperPolyglotTransportMode)99;
    assert(reaper_polyglot_route_validate(&registry, "javascript", "node", &route,
                                          REAPER_POLYGLOT_OPERATION_INSPECT,
                                          diagnostic, sizeof diagnostic) ==
           REAPER_POLYGLOT_INVALID_ARGUMENT);

    assert(strcmp(reaper_polyglot_authority_name(REAPER_POLYGLOT_AUTHORITY_SANDBOX),
                  "sandbox") == 0);
    assert(strcmp(reaper_polyglot_authority_name((ReaperPolyglotAuthorityLevel)99),
                  "unknown_authority") == 0);
    assert(strcmp(reaper_polyglot_transport_name(REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM),
                  "zero_copy_shm") == 0);
    assert(strcmp(reaper_polyglot_transport_name((ReaperPolyglotTransportMode)99),
                  "unknown_transport") == 0);

    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    request.request_json = invalid_json;
    request.request_json_size = (uint64_t)(sizeof invalid_json - 1U);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_INVALID_JSON);
    request.request_json = invalid_utf8;
    request.request_json_size = (uint64_t)(sizeof invalid_utf8 - 1U);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_INVALID_JSON);
    deep_length = 0U;
    memcpy(deep_json, "{\"nested\":", 10U);
    deep_length = 10U;
    for (depth_index = 0U; depth_index < REAPER_POLYGLOT_MAX_JSON_DEPTH + 1U; ++depth_index)
        deep_json[deep_length++] = '[';
    deep_json[deep_length++] = '0';
    for (depth_index = 0U; depth_index < REAPER_POLYGLOT_MAX_JSON_DEPTH + 1U; ++depth_index)
        deep_json[deep_length++] = ']';
    deep_json[deep_length++] = '}';
    request.request_json = deep_json;
    request.request_json_size = (uint64_t)deep_length;
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_INVALID_JSON);

    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    request.memory_budget_bytes = 8193U;
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_LIMIT);
    request = make_request(REAPER_POLYGLOT_OPERATION_EXECUTE);
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_ACCESS_DENIED);

    request = make_request(REAPER_POLYGLOT_OPERATION_INSPECT);
    javascript_state.behavior = MOCK_FAIL;
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_ADAPTER_FAILURE);
    assert(strstr(diagnostic, "rejected") != NULL);
    javascript_state.behavior = MOCK_OVERSIZE;
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_CONTRACT_VIOLATION);
    javascript_state.behavior = MOCK_INVALID_JSON;
    assert(reaper_polyglot_dispatch(&registry, "javascript", "node", &request,
                                    response, sizeof response, &response_size,
                                    diagnostic, sizeof diagnostic) == REAPER_POLYGLOT_CONTRACT_VIOLATION);

    assert(strcmp(reaper_polyglot_status_name(REAPER_POLYGLOT_ACCESS_DENIED),
                  "access_denied") == 0);
    assert(strcmp(reaper_polyglot_operation_name(REAPER_POLYGLOT_OPERATION_CALL),
                  "call") == 0);
    assert(strcmp(reaper_polyglot_operation_name((ReaperPolyglotOperation)99),
                  "unknown_operation") == 0);

    puts("Reaper polyglot runtime bridge v1 tests passed.");
    return 0;
}
