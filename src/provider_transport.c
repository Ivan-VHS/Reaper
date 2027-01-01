#include "reaper/provider_transport.h"

#include <stddef.h>
#include <string.h>

#define REQUEST_MAGIC "RPRQ"
#define RESPONSE_MAGIC "RPRS"
#define WIRE_VERSION UINT16_C(1)
#define REQUEST_OFFSET_PROVIDER 52U
#define REQUEST_OFFSET_OPERATION 116U
#define REQUEST_OFFSET_CONTRACT 212U
#define REQUEST_OFFSET_CONTRACT_VERSION 308U
#define REQUEST_OFFSET_PRINCIPAL 324U
#define REQUEST_OFFSET_CAPABILITY 388U
#define RESPONSE_OFFSET_REVISION 40U
#define RESPONSE_OFFSET_ERROR 104U

static void put_u16_be(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)(value >> 8);
    out[1] = (uint8_t)value;
}
static void put_u32_be(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}
static void put_u64_be(uint8_t *out, uint64_t value) {
    for (uint32_t i = 0U; i < 8U; ++i)
        out[i] = (uint8_t)(value >> (56U - i * 8U));
}
static uint16_t get_u16_be(const uint8_t *in) {
    return (uint16_t)(((uint16_t)in[0] << 8) | (uint16_t)in[1]);
}
static uint64_t get_u64_be(const uint8_t *in) {
    uint64_t value = 0U;
    for (uint32_t i = 0U; i < 8U; ++i)
        value = (value << 8) | (uint64_t)in[i];
    return value;
}
static int fixed_text_valid(const char *value, size_t capacity) {
    const char *terminator;
    if (value == NULL || capacity < 2U) return 0;
    terminator = (const char *)memchr(value, '\0', capacity);
    if (terminator == NULL || terminator == value) return 0;
    for (const char *cursor = value; cursor < terminator; ++cursor) {
        const unsigned char byte = (unsigned char)*cursor;
        if (byte < UINT8_C(0x21) || byte > UINT8_C(0x7e)) return 0;
    }
    for (const char *cursor = terminator + 1; cursor < value + capacity; ++cursor)
        if (*cursor != '\0') return 0;
    return 1;
}
static int fixed_text_copy(char *destination, size_t capacity,
                           const uint8_t *source, size_t source_capacity) {
    const uint8_t *terminator;
    if (destination == NULL || source == NULL || capacity < 2U) return 0;
    terminator = (const uint8_t *)memchr(source, 0, source_capacity);
    if (terminator == NULL || terminator == source ||
        (size_t)(terminator - source) >= capacity) return 0;
    for (const uint8_t *cursor = source; cursor < terminator; ++cursor)
        if (*cursor < UINT8_C(0x21) || *cursor > UINT8_C(0x7e)) return 0;
    for (const uint8_t *cursor = terminator + 1; cursor < source + source_capacity; ++cursor)
        if (*cursor != 0U) return 0;
    memcpy(destination, source, (size_t)(terminator - source));
    destination[terminator - source] = '\0';
    return 1;
}
static void put_fixed_text(uint8_t *destination, size_t capacity,
                           const char *source) {
    const size_t length = strlen(source);
    memset(destination, 0, capacity);
    memcpy(destination, source, length);
}
static int is_hex_revision(const char *value) {
    const size_t length = strlen(value);
    if (length != 40U && length != 64U) return 0;
    for (size_t i = 0U; i < length; ++i)
        if (!((value[i] >= '0' && value[i] <= '9') ||
              (value[i] >= 'a' && value[i] <= 'f'))) return 0;
    return 1;
}

ReaperProviderStatus reaper_provider_request_validate_v1(
    const ReaperProviderRequestV1 *request) {
    const uint32_t known_permissions =
        REAPER_PROVIDER_PERMISSION_READ | REAPER_PROVIDER_PERMISSION_WRITE |
        REAPER_PROVIDER_PERMISSION_EXECUTE | REAPER_PROVIDER_PERMISSION_DEVICE |
        REAPER_PROVIDER_PERMISSION_NETWORK;
    if (request == NULL) return REAPER_PROVIDER_INVALID_ARGUMENT;
    if (request->struct_size != (uint32_t)sizeof *request)
        return REAPER_PROVIDER_INVALID_ARGUMENT;
    if (request->protocol_version != REAPER_PROVIDER_TRANSPORT_ABI_V1)
        return REAPER_PROVIDER_INVALID_VERSION;
    if (request->request_id == 0U) return REAPER_PROVIDER_INVALID_IDENTITY;
    if (!fixed_text_valid(request->provider_id, sizeof request->provider_id) ||
        !fixed_text_valid(request->operation_id, sizeof request->operation_id) ||
        !fixed_text_valid(request->contract_id, sizeof request->contract_id) ||
        !fixed_text_valid(request->contract_version, sizeof request->contract_version) ||
        !fixed_text_valid(request->principal_id, sizeof request->principal_id) ||
        !fixed_text_valid(request->capability_id, sizeof request->capability_id))
        return REAPER_PROVIDER_INVALID_IDENTITY;
    if (request->required_permissions == 0U ||
        (request->required_permissions & ~known_permissions) != 0U)
        return REAPER_PROVIDER_INVALID_REQUEST;
    if (request->payload_size > 0U && request->payload == NULL)
        return REAPER_PROVIDER_INVALID_ARGUMENT;
    if (request->payload_size > REAPER_PROVIDER_MAX_PAYLOAD_BYTES ||
        request->budget.max_request_bytes == 0U ||
        request->budget.max_request_bytes > REAPER_PROVIDER_MAX_PAYLOAD_BYTES ||
        request->budget.max_response_bytes == 0U ||
        request->budget.max_response_bytes > REAPER_PROVIDER_MAX_PAYLOAD_BYTES ||
        request->payload_size > request->budget.max_request_bytes)
        return REAPER_PROVIDER_RESOURCE_LIMIT;
    if (request->budget.max_work_units == 0U ||
        request->budget.max_memory_bytes == 0U ||
        request->budget.max_open_handles == 0U ||
        request->budget.timeout_ms == 0U ||
        request->budget.timeout_ms > REAPER_PROVIDER_MAX_TIMEOUT_MS)
        return REAPER_PROVIDER_INVALID_REQUEST;
    return REAPER_PROVIDER_OK;
}

static void encode_request(const ReaperProviderRequestV1 *request,
                           uint8_t *frame) {
    memcpy(frame, REQUEST_MAGIC, 4U);
    put_u16_be(frame + 4U, WIRE_VERSION);
    put_u16_be(frame + 6U, 0U);
    put_u64_be(frame + 8U, request->request_id);
    put_u32_be(frame + 16U, request->budget.timeout_ms);
    put_u32_be(frame + 20U, request->payload_size);
    put_u32_be(frame + 24U, request->budget.max_response_bytes);
    put_u64_be(frame + 28U, request->budget.max_work_units);
    put_u64_be(frame + 36U, request->budget.max_memory_bytes);
    put_u32_be(frame + 44U, request->budget.max_open_handles);
    put_u32_be(frame + 48U, request->required_permissions);
    put_fixed_text(frame + REQUEST_OFFSET_PROVIDER, REAPER_PROVIDER_ID_CAPACITY, request->provider_id);
    put_fixed_text(frame + REQUEST_OFFSET_OPERATION, REAPER_PROVIDER_OPERATION_CAPACITY, request->operation_id);
    put_fixed_text(frame + REQUEST_OFFSET_CONTRACT, REAPER_PROVIDER_CONTRACT_CAPACITY, request->contract_id);
    put_fixed_text(frame + REQUEST_OFFSET_CONTRACT_VERSION, REAPER_PROVIDER_CONTRACT_VERSION_CAPACITY, request->contract_version);
    put_fixed_text(frame + REQUEST_OFFSET_PRINCIPAL, REAPER_PROVIDER_PRINCIPAL_CAPACITY, request->principal_id);
    put_fixed_text(frame + REQUEST_OFFSET_CAPABILITY, REAPER_PROVIDER_CAPABILITY_CAPACITY, request->capability_id);
    if (request->payload_size > 0U)
        memcpy(frame + REAPER_PROVIDER_REQUEST_HEADER_BYTES, request->payload, request->payload_size);
}

static ReaperProviderStatus decode_response(
    const ReaperProviderRequestV1 *request, ReaperProviderResultV1 *result,
    const uint8_t *frame, uint32_t frame_size) {
    uint16_t remote_status;
    uint32_t payload_size;
    if (frame_size < REAPER_PROVIDER_RESPONSE_HEADER_BYTES ||
        memcmp(frame, RESPONSE_MAGIC, 4U) != 0 ||
        get_u16_be(frame + 4U) != WIRE_VERSION)
        return REAPER_PROVIDER_PROTOCOL_FAILURE;
    remote_status = get_u16_be(frame + 6U);
    if (get_u64_be(frame + 8U) != request->request_id)
        return REAPER_PROVIDER_PROTOCOL_FAILURE;
    payload_size = (uint32_t)(frame_size - REAPER_PROVIDER_RESPONSE_HEADER_BYTES);
    if (get_u32_be(frame + 16U) != payload_size ||
        payload_size > request->budget.max_response_bytes ||
        payload_size > result->payload_capacity)
        return REAPER_PROVIDER_RESOURCE_LIMIT;
    result->work_units = get_u64_be(frame + 20U);
    result->peak_memory_bytes = get_u64_be(frame + 28U);
    result->peak_open_handles = ((uint32_t)frame[36U] << 24) |
        ((uint32_t)frame[37U] << 16) | ((uint32_t)frame[38U] << 8) | (uint32_t)frame[39U];
    if (result->work_units > request->budget.max_work_units ||
        result->peak_memory_bytes > request->budget.max_memory_bytes ||
        result->peak_open_handles > request->budget.max_open_handles)
        return REAPER_PROVIDER_RESOURCE_LIMIT;
    if (!fixed_text_copy(result->provider_revision, sizeof result->provider_revision,
                         frame + RESPONSE_OFFSET_REVISION, 64U) ||
        !is_hex_revision(result->provider_revision))
        return REAPER_PROVIDER_PROTOCOL_FAILURE;
    if (remote_status == 0U) {
        for (uint32_t i = 0U; i < 64U; ++i)
            if (frame[RESPONSE_OFFSET_ERROR + i] != 0U)
                return REAPER_PROVIDER_PROTOCOL_FAILURE;
        result->error_code[0] = '\0';
        if (payload_size > 0U)
            memcpy(result->payload, frame + REAPER_PROVIDER_RESPONSE_HEADER_BYTES, payload_size);
        result->payload_size = payload_size;
        return REAPER_PROVIDER_OK;
    }
    if (payload_size != 0U ||
        !fixed_text_copy(result->error_code, sizeof result->error_code,
                         frame + RESPONSE_OFFSET_ERROR, 64U))
        return REAPER_PROVIDER_PROTOCOL_FAILURE;
    result->payload_size = 0U;
    return REAPER_PROVIDER_REMOTE_FAILURE;
}

ReaperProviderStatus reaper_provider_transport_call_v1(
    const ReaperProviderRequestV1 *request, ReaperProviderResultV1 *result,
    const ReaperProviderHostV1 *host,
    uint8_t *request_frame, uint32_t request_frame_capacity,
    uint8_t *response_frame, uint32_t response_frame_capacity) {
    ReaperProviderStatus status;
    uint64_t started_ns, deadline_ns, finished_ns, timeout_ns;
    uint32_t request_frame_size, response_frame_size = 0U;
    if (result == NULL) return REAPER_PROVIDER_INVALID_ARGUMENT;
    if (result->struct_size != (uint32_t)sizeof *result ||
        result->protocol_version != REAPER_PROVIDER_TRANSPORT_ABI_V1 ||
        (result->payload_capacity > 0U && result->payload == NULL))
        return REAPER_PROVIDER_INVALID_ARGUMENT;
    result->request_id = request != NULL ? request->request_id : 0U;
    result->status = REAPER_PROVIDER_INVALID_ARGUMENT;
    result->payload_size = 0U;
    result->work_units = 0U;
    result->peak_memory_bytes = 0U;
    result->peak_open_handles = 0U;
    result->provider_revision[0] = '\0';
    result->error_code[0] = '\0';
    status = reaper_provider_request_validate_v1(request);
    if (status != REAPER_PROVIDER_OK) return (result->status = status);
    if (host == NULL || host->struct_size != (uint32_t)sizeof *host ||
        host->authorize == NULL || host->monotonic_now_ns == NULL || host->exchange == NULL ||
        request_frame == NULL || response_frame == NULL)
        return (result->status = REAPER_PROVIDER_INVALID_ARGUMENT);
    if (request_frame_capacity < REAPER_PROVIDER_REQUEST_HEADER_BYTES + request->payload_size ||
        response_frame_capacity < REAPER_PROVIDER_RESPONSE_HEADER_BYTES + request->budget.max_response_bytes)
        return (result->status = REAPER_PROVIDER_RESOURCE_LIMIT);
    status = host->authorize(request, host->host_context);
    if (status != REAPER_PROVIDER_OK)
        return (result->status = REAPER_PROVIDER_PERMISSION_DENIED);
    started_ns = host->monotonic_now_ns(host->host_context);
    timeout_ns = (uint64_t)request->budget.timeout_ms * UINT64_C(1000000);
    if (started_ns > UINT64_MAX - timeout_ns)
        return (result->status = REAPER_PROVIDER_INVALID_REQUEST);
    deadline_ns = started_ns + timeout_ns;
    encode_request(request, request_frame);
    request_frame_size = REAPER_PROVIDER_REQUEST_HEADER_BYTES + request->payload_size;
    status = host->exchange(request_frame, request_frame_size, response_frame,
        response_frame_capacity, &response_frame_size, deadline_ns, host->host_context);
    finished_ns = host->monotonic_now_ns(host->host_context);
    if (finished_ns >= deadline_ns) return (result->status = REAPER_PROVIDER_TIMEOUT);
    if (status != REAPER_PROVIDER_OK)
        return (result->status = status == REAPER_PROVIDER_TIMEOUT ?
            REAPER_PROVIDER_TIMEOUT : REAPER_PROVIDER_TRANSPORT_FAILURE);
    if (response_frame_size > response_frame_capacity)
        return (result->status = REAPER_PROVIDER_PROTOCOL_FAILURE);
    status = decode_response(request, result, response_frame, response_frame_size);
    result->status = status;
    return status;
}

const char *reaper_provider_status_name(ReaperProviderStatus status) {
    switch (status) {
    case REAPER_PROVIDER_OK: return "ok";
    case REAPER_PROVIDER_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_PROVIDER_INVALID_VERSION: return "invalid-version";
    case REAPER_PROVIDER_INVALID_IDENTITY: return "invalid-identity";
    case REAPER_PROVIDER_INVALID_REQUEST: return "invalid-request";
    case REAPER_PROVIDER_PERMISSION_DENIED: return "permission-denied";
    case REAPER_PROVIDER_RESOURCE_LIMIT: return "resource-limit";
    case REAPER_PROVIDER_TIMEOUT: return "timeout";
    case REAPER_PROVIDER_TRANSPORT_FAILURE: return "transport-failure";
    case REAPER_PROVIDER_REMOTE_FAILURE: return "remote-failure";
    case REAPER_PROVIDER_PROTOCOL_FAILURE: return "protocol-failure";
    default: return "unknown-status";
    }
}
