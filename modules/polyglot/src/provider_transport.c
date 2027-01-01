#include "reaper/provider_transport.h"

#include <stdio.h>
#include <string.h>

static void write_diagnostic(char *output, size_t capacity, const char *message) {
    if (output == NULL || capacity == 0U) return;
    (void)snprintf(output, capacity, "%s", message);
}

static ReaperProviderTransportStatus check_state(
    const ReaperProviderChannelV1 *channel,
    uint64_t deadline
) {
    if (channel->is_cancelled(channel->context) != 0) {
        return REAPER_PROVIDER_TRANSPORT_CANCELLED;
    }
    if (channel->monotonic_now_ns(channel->context) >= deadline) {
        return REAPER_PROVIDER_TRANSPORT_TIMEOUT;
    }
    return REAPER_PROVIDER_TRANSPORT_OK;
}

static ReaperProviderTransportStatus wait_for(
    const ReaperProviderChannelV1 *channel,
    uint32_t events,
    uint64_t deadline
) {
    ReaperProviderTransportStatus state = check_state(channel, deadline);
    ReaperProviderWaitStatus waited;

    if (state != REAPER_PROVIDER_TRANSPORT_OK) return state;
    waited = channel->wait_ready(channel->context, events, deadline);
    if (waited == REAPER_PROVIDER_WAIT_CANCELLED) {
        return REAPER_PROVIDER_TRANSPORT_CANCELLED;
    }
    if (waited == REAPER_PROVIDER_WAIT_TIMEOUT) {
        return REAPER_PROVIDER_TRANSPORT_TIMEOUT;
    }
    if (waited != REAPER_PROVIDER_WAIT_READY) {
        return REAPER_PROVIDER_TRANSPORT_IO_FAILURE;
    }
    return check_state(channel, deadline);
}

static ReaperProviderTransportStatus write_all(
    const ReaperProviderChannelV1 *channel,
    const unsigned char *bytes,
    size_t byte_count,
    uint64_t deadline
) {
    size_t offset = 0U;

    while (offset < byte_count) {
        size_t written = 0U;
        ReaperProviderIoStatus status;
        ReaperProviderTransportStatus state = check_state(channel, deadline);

        if (state != REAPER_PROVIDER_TRANSPORT_OK) return state;
        status = channel->write_nonblocking(
            channel->context, bytes + offset, byte_count - offset, &written
        );
        if (status == REAPER_PROVIDER_IO_WOULD_BLOCK) {
            state = wait_for(channel, REAPER_PROVIDER_IO_WRITABLE, deadline);
            if (state != REAPER_PROVIDER_TRANSPORT_OK) return state;
            continue;
        }
        if (status != REAPER_PROVIDER_IO_READY || written == 0U ||
            written > byte_count - offset) {
            return REAPER_PROVIDER_TRANSPORT_IO_FAILURE;
        }
        offset += written;
    }
    return check_state(channel, deadline);
}

static ReaperProviderTransportStatus read_all(
    const ReaperProviderChannelV1 *channel,
    unsigned char *bytes,
    size_t byte_count,
    uint64_t deadline
) {
    size_t offset = 0U;

    while (offset < byte_count) {
        size_t received = 0U;
        ReaperProviderIoStatus status;
        ReaperProviderTransportStatus state = check_state(channel, deadline);

        if (state != REAPER_PROVIDER_TRANSPORT_OK) return state;
        status = channel->read_nonblocking(
            channel->context, bytes + offset, byte_count - offset, &received
        );
        if (status == REAPER_PROVIDER_IO_WOULD_BLOCK) {
            state = wait_for(channel, REAPER_PROVIDER_IO_READABLE, deadline);
            if (state != REAPER_PROVIDER_TRANSPORT_OK) return state;
            continue;
        }
        if (status != REAPER_PROVIDER_IO_READY || received == 0U ||
            received > byte_count - offset) {
            return REAPER_PROVIDER_TRANSPORT_IO_FAILURE;
        }
        offset += received;
    }
    return check_state(channel, deadline);
}

static void encode_u32_be(uint32_t value, unsigned char header[4]) {
    header[0] = (unsigned char)((value >> 24U) & UINT32_C(0xFF));
    header[1] = (unsigned char)((value >> 16U) & UINT32_C(0xFF));
    header[2] = (unsigned char)((value >> 8U) & UINT32_C(0xFF));
    header[3] = (unsigned char)(value & UINT32_C(0xFF));
}

static uint32_t decode_u32_be(const unsigned char header[4]) {
    return ((uint32_t)header[0] << 24U) |
           ((uint32_t)header[1] << 16U) |
           ((uint32_t)header[2] << 8U) |
           (uint32_t)header[3];
}

static void json_skip_whitespace(
    const unsigned char *bytes,
    size_t length,
    size_t *position
) {
    while (*position < length &&
           (bytes[*position] == (unsigned char)' ' ||
            bytes[*position] == (unsigned char)'\t' ||
            bytes[*position] == (unsigned char)'\n' ||
            bytes[*position] == (unsigned char)'\r')) {
        ++(*position);
    }
}

static int json_skip_string(
    const unsigned char *bytes,
    size_t length,
    size_t *position
) {
    if (*position >= length || bytes[*position] != (unsigned char)'"') return 0;
    ++(*position);
    while (*position < length) {
        unsigned char byte = bytes[*position];
        if (byte == (unsigned char)'"') {
            ++(*position);
            return 1;
        }
        if (byte < UINT8_C(0x20)) return 0;
        if (byte == (unsigned char)'\\') {
            ++(*position);
            if (*position >= length) return 0;
            if (bytes[*position] == (unsigned char)'u') {
                size_t index;
                if (length - *position < 5U) return 0;
                for (index = 1U; index <= 4U; ++index) {
                    unsigned char escape = bytes[*position + index];
                    if (!((escape >= (unsigned char)'0' && escape <= (unsigned char)'9') ||
                          (escape >= (unsigned char)'a' && escape <= (unsigned char)'f') ||
                          (escape >= (unsigned char)'A' && escape <= (unsigned char)'F'))) {
                        return 0;
                    }
                }
                *position += 5U;
                continue;
            }
            if (bytes[*position] != (unsigned char)'"' &&
                bytes[*position] != (unsigned char)'\\' &&
                bytes[*position] != (unsigned char)'/' &&
                bytes[*position] != (unsigned char)'b' &&
                bytes[*position] != (unsigned char)'f' &&
                bytes[*position] != (unsigned char)'n' &&
                bytes[*position] != (unsigned char)'r' &&
                bytes[*position] != (unsigned char)'t') {
                return 0;
            }
            ++(*position);
            continue;
        }
        ++(*position);
    }
    return 0;
}

static int json_skip_value(
    const unsigned char *bytes,
    size_t length,
    size_t *position
) {
    unsigned char closing[REAPER_POLYGLOT_MAX_JSON_DEPTH + 2U];
    size_t depth = 0U;
    json_skip_whitespace(bytes, length, position);
    if (*position >= length) return 0;

    if (bytes[*position] == (unsigned char)'"') {
        return json_skip_string(bytes, length, position);
    }
    if (bytes[*position] == (unsigned char)'{' ||
        bytes[*position] == (unsigned char)'[') {
        closing[depth++] = bytes[*position] == (unsigned char)'{'
            ? (unsigned char)'}' : (unsigned char)']';
        ++(*position);
        while (*position < length && depth > 0U) {
            unsigned char byte = bytes[*position];
            if (byte == (unsigned char)'"') {
                if (!json_skip_string(bytes, length, position)) return 0;
                continue;
            }
            if (byte == (unsigned char)'{' || byte == (unsigned char)'[') {
                if (depth >= (size_t)(REAPER_POLYGLOT_MAX_JSON_DEPTH + 1U)) return 0;
                closing[depth++] = byte == (unsigned char)'{'
                    ? (unsigned char)'}' : (unsigned char)']';
                ++(*position);
                continue;
            }
            if (byte == (unsigned char)'}' || byte == (unsigned char)']') {
                if (depth == 0U || closing[depth - 1U] != byte) return 0;
                --depth;
                ++(*position);
                continue;
            }
            ++(*position);
        }
        return depth == 0U;
    }

    {
        size_t start = *position;
        while (*position < length &&
               bytes[*position] != (unsigned char)',' &&
               bytes[*position] != (unsigned char)'}' &&
               bytes[*position] != (unsigned char)']' &&
               bytes[*position] != (unsigned char)' ' &&
               bytes[*position] != (unsigned char)'\t' &&
               bytes[*position] != (unsigned char)'\n' &&
               bytes[*position] != (unsigned char)'\r') {
            ++(*position);
        }
        return *position > start;
    }
}

/* Find one direct object member. Duplicate copies of the requested key are rejected. */
static int json_find_top_level_member(
    const unsigned char *bytes,
    size_t length,
    const char *wanted_key,
    size_t *value_start,
    size_t *value_end,
    int *found
) {
    size_t position = 0U;
    size_t wanted_length;

    if (bytes == NULL || wanted_key == NULL || value_start == NULL ||
        value_end == NULL || found == NULL) return 0;
    *found = 0;
    wanted_length = strlen(wanted_key);
    json_skip_whitespace(bytes, length, &position);
    if (position >= length || bytes[position] != (unsigned char)'{') return 0;
    ++position;

    for (;;) {
        size_t key_start;
        size_t key_end;
        size_t current_value_start;
        size_t current_value_end;
        int matches;

        json_skip_whitespace(bytes, length, &position);
        if (position >= length) return 0;
        if (bytes[position] == (unsigned char)'}') {
            ++position;
            break;
        }

        key_start = position;
        if (!json_skip_string(bytes, length, &position)) return 0;
        key_end = position - 1U;
        matches = key_end - (key_start + 1U) == wanted_length &&
                  memcmp(bytes + key_start + 1U, wanted_key, wanted_length) == 0;

        json_skip_whitespace(bytes, length, &position);
        if (position >= length || bytes[position] != (unsigned char)':') return 0;
        ++position;
        json_skip_whitespace(bytes, length, &position);
        current_value_start = position;
        if (!json_skip_value(bytes, length, &position)) return 0;
        current_value_end = position;

        if (matches) {
            if (*found != 0) return 0;
            *found = 1;
            *value_start = current_value_start;
            *value_end = current_value_end;
        }

        json_skip_whitespace(bytes, length, &position);
        if (position >= length) return 0;
        if (bytes[position] == (unsigned char)'}') {
            ++position;
            break;
        }
        if (bytes[position] != (unsigned char)',') return 0;
        ++position;
    }

    json_skip_whitespace(bytes, length, &position);
    return position == length;
}

static int json_member_string_token(
    const unsigned char *bytes,
    size_t length,
    const char *key,
    const unsigned char **token,
    size_t *token_length
) {
    size_t start = 0U;
    size_t end = 0U;
    size_t position;
    int found = 0;
    if (!json_find_top_level_member(bytes, length, key, &start, &end, &found) ||
        found == 0 || start >= end || bytes[start] != (unsigned char)'"') return 0;
    position = start;
    if (!json_skip_string(bytes, length, &position) || position != end) return 0;
    *token = bytes + start + 1U;
    *token_length = end - start - 2U;
    return 1;
}

static int json_member_boolean(
    const unsigned char *bytes,
    size_t length,
    const char *key,
    int *value
) {
    size_t start = 0U;
    size_t end = 0U;
    int found = 0;
    if (!json_find_top_level_member(bytes, length, key, &start, &end, &found) ||
        found == 0) return 0;
    if (end - start == 4U && memcmp(bytes + start, "true", 4U) == 0) {
        *value = 1;
        return 1;
    }
    if (end - start == 5U && memcmp(bytes + start, "false", 5U) == 0) {
        *value = 0;
        return 1;
    }
    return 0;
}

static int json_member_exists(
    const unsigned char *bytes,
    size_t length,
    const char *key
) {
    size_t start = 0U;
    size_t end = 0U;
    int found = 0;
    return json_find_top_level_member(
               bytes, length, key, &start, &end, &found
           ) && found != 0;
}

static int valid_provider_result_envelope(
    const char *request_json,
    size_t request_bytes,
    const char *response_json,
    size_t response_bytes
) {
    static const char request_schema[] = "vhs.module-call.v1";
    static const char result_schema[] = "vhs.module-result.v1";
    const unsigned char *request_schema_token = NULL;
    const unsigned char *response_schema_token = NULL;
    const unsigned char *request_id_token = NULL;
    const unsigned char *response_id_token = NULL;
    size_t request_schema_length = 0U;
    size_t response_schema_length = 0U;
    size_t request_id_length = 0U;
    size_t response_id_length = 0U;
    int ok = 0;

    if (!json_member_string_token(
            (const unsigned char *)request_json, request_bytes, "schema",
            &request_schema_token, &request_schema_length) ||
        request_schema_length != sizeof(request_schema) - 1U ||
        memcmp(request_schema_token, request_schema, request_schema_length) != 0 ||
        !json_member_string_token(
            (const unsigned char *)request_json, request_bytes, "request_id",
            &request_id_token, &request_id_length) ||
        request_id_length == 0U ||
        !json_member_string_token(
            (const unsigned char *)response_json, response_bytes, "schema",
            &response_schema_token, &response_schema_length) ||
        response_schema_length != sizeof(result_schema) - 1U ||
        memcmp(response_schema_token, result_schema, response_schema_length) != 0 ||
        !json_member_string_token(
            (const unsigned char *)response_json, response_bytes, "request_id",
            &response_id_token, &response_id_length) ||
        request_id_length != response_id_length ||
        memcmp(request_id_token, response_id_token, request_id_length) != 0 ||
        !json_member_boolean(
            (const unsigned char *)response_json, response_bytes, "ok", &ok)) {
        return 0;
    }

    if (ok != 0) {
        return json_member_exists(
                   (const unsigned char *)response_json, response_bytes, "result"
               ) &&
               !json_member_exists(
                   (const unsigned char *)response_json, response_bytes, "error"
               );
    }
    return json_member_exists(
               (const unsigned char *)response_json, response_bytes, "error"
           ) &&
           !json_member_exists(
               (const unsigned char *)response_json, response_bytes, "result"
           );
}

static int valid_channel(const ReaperProviderChannelV1 *channel) {
    return channel != NULL &&
           channel->abi_version == REAPER_PROVIDER_TRANSPORT_ABI_VERSION &&
           channel->struct_size >= (uint32_t)sizeof(*channel) &&
           channel->write_nonblocking != NULL &&
           channel->read_nonblocking != NULL &&
           channel->wait_ready != NULL &&
           channel->monotonic_now_ns != NULL &&
           channel->is_cancelled != NULL &&
           channel->cancel != NULL;
}

ReaperProviderTransportStatus reaper_provider_transport_exchange_v1(
    const ReaperProviderChannelV1 *channel,
    uint64_t deadline_monotonic_ns,
    const void *request_json,
    size_t request_bytes,
    void *response_json,
    size_t response_capacity,
    size_t max_frame_bytes,
    size_t *response_bytes
) {
    unsigned char header[4];
    ReaperProviderTransportStatus status;
    uint32_t response_length;

    if (response_bytes == NULL) return REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT;
    *response_bytes = 0U;

    if (channel == NULL) return REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT;
    if (channel->abi_version != REAPER_PROVIDER_TRANSPORT_ABI_VERSION ||
        channel->struct_size < (uint32_t)sizeof(*channel)) {
        return REAPER_PROVIDER_TRANSPORT_ABI_MISMATCH;
    }
    if (!valid_channel(channel) || request_json == NULL || request_bytes == 0U ||
        response_json == NULL || response_capacity == 0U ||
        deadline_monotonic_ns == 0U || max_frame_bytes == 0U) {
        return REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT;
    }
    if (max_frame_bytes > REAPER_PROVIDER_TRANSPORT_MAX_FRAME_BYTES ||
        request_bytes > max_frame_bytes ||
        request_bytes > (size_t)UINT32_MAX) {
        return REAPER_PROVIDER_TRANSPORT_FRAME_LIMIT;
    }

    encode_u32_be((uint32_t)request_bytes, header);
    status = write_all(channel, header, sizeof(header), deadline_monotonic_ns);
    if (status == REAPER_PROVIDER_TRANSPORT_OK) {
        status = write_all(
            channel, (const unsigned char *)request_json,
            request_bytes, deadline_monotonic_ns
        );
    }
    if (status == REAPER_PROVIDER_TRANSPORT_OK) {
        status = read_all(channel, header, sizeof(header), deadline_monotonic_ns);
    }
    if (status != REAPER_PROVIDER_TRANSPORT_OK) {
        channel->cancel(channel->context);
        return status;
    }

    response_length = decode_u32_be(header);
    if (response_length == 0U ||
        (size_t)response_length > max_frame_bytes ||
        (size_t)response_length > response_capacity) {
        channel->cancel(channel->context);
        return REAPER_PROVIDER_TRANSPORT_FRAME_LIMIT;
    }

    status = read_all(
        channel, (unsigned char *)response_json,
        (size_t)response_length, deadline_monotonic_ns
    );
    if (status != REAPER_PROVIDER_TRANSPORT_OK) {
        channel->cancel(channel->context);
        return status;
    }

    *response_bytes = (size_t)response_length;
    return REAPER_PROVIDER_TRANSPORT_OK;
}

int reaper_polyglot_provider_dispatch_v1(
    void *context,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    ReaperPolyglotProviderContextV1 *provider =
        (ReaperPolyglotProviderContextV1 *)context;
    uint64_t now;
    uint64_t duration;
    uint64_t deadline;
    ReaperProviderTransportStatus status;

    if (response_size == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity, "response_size is required");
        return -1;
    }
    *response_size = 0U;

    if (provider == NULL || request == NULL || response_json == NULL ||
        response_capacity == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider context, request and response buffer are required");
        return -1;
    }
    if (provider->abi_version != REAPER_PROVIDER_TRANSPORT_ABI_VERSION ||
        provider->struct_size < (uint32_t)sizeof(*provider)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider transport context ABI is unsupported");
        return -1;
    }
    if (request->abi_version != REAPER_POLYGLOT_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof(*request)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider request ABI is unsupported");
        return -1;
    }
    if (provider->channel == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider channel is required");
        return -1;
    }
    if (provider->channel->abi_version != REAPER_PROVIDER_TRANSPORT_ABI_VERSION ||
        provider->channel->struct_size < (uint32_t)sizeof(*provider->channel)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider channel ABI is unsupported");
        return -1;
    }
    if (!valid_channel(provider->channel)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider channel callbacks are incomplete");
        return -1;
    }
    if (provider->max_frame_bytes == 0U ||
        request->request_json == NULL || request->request_json_size == 0U ||
        request->request_json_size > (uint64_t)SIZE_MAX ||
        request->wall_time_ms == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "bounded request, frame limit and wall-time budget are required");
        return -1;
    }

    now = provider->channel->monotonic_now_ns(provider->channel->context);
    duration = (uint64_t)request->wall_time_ms * UINT64_C(1000000);
    if (request->wall_time_ms > UINT64_MAX / UINT64_C(1000000) ||
        now > UINT64_MAX - duration) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider monotonic clock or deadline is invalid");
        return -1;
    }
    deadline = now + duration;

    status = reaper_provider_transport_exchange_v1(
        provider->channel, deadline, request->request_json,
        (size_t)request->request_json_size, response_json,
        response_capacity, (size_t)provider->max_frame_bytes, response_size
    );
    if (status != REAPER_PROVIDER_TRANSPORT_OK) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         reaper_provider_transport_status_name(status));
        return -1;
    }
    if (!valid_provider_result_envelope(
            request->request_json, (size_t)request->request_json_size,
            response_json, *response_size)) {
        *response_size = 0U;
        provider->channel->cancel(provider->channel->context);
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "provider result envelope is invalid or request_id does not match");
        return -1;
    }
    return 0;
}

const char *reaper_provider_transport_status_name(
    ReaperProviderTransportStatus status
) {
    switch (status) {
        case REAPER_PROVIDER_TRANSPORT_OK: return "ok";
        case REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_PROVIDER_TRANSPORT_ABI_MISMATCH: return "abi_mismatch";
        case REAPER_PROVIDER_TRANSPORT_FRAME_LIMIT: return "frame_limit";
        case REAPER_PROVIDER_TRANSPORT_TIMEOUT: return "timeout";
        case REAPER_PROVIDER_TRANSPORT_CANCELLED: return "cancelled";
        case REAPER_PROVIDER_TRANSPORT_IO_FAILURE: return "io_failure";
        default: return "unknown_status";
    }
}
