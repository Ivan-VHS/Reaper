#include "reaper/polyglot.h"

#include <stdio.h>
#include <string.h>

#define REAPER_POLYGLOT_KNOWN_CAPABILITIES REAPER_POLYGLOT_CAP_ALL

struct ReaperPolyglotJsonParser {
    const unsigned char *bytes;
    size_t length;
    size_t position;
};

static void write_diagnostic(char *output, size_t capacity, const char *message) {
    if (output == NULL || capacity == 0U) return;
    (void)snprintf(output, capacity, "%s", message != NULL ? message : "");
}

static void clear_diagnostic(char *output, size_t capacity) {
    if (output != NULL && capacity > 0U) output[0] = '\0';
}

static int bounded_c_string_length(const char *value, size_t maximum, size_t *length_out) {
    size_t length = 0U;
    if (value == NULL || length_out == NULL) return 0;
    while (length <= maximum && value[length] != '\0') ++length;
    if (length == 0U || length > maximum) return 0;
    *length_out = length;
    return 1;
}

static int valid_identifier(const char *value, size_t maximum) {
    size_t length;
    size_t index;
    unsigned char byte;
    if (!bounded_c_string_length(value, maximum, &length)) return 0;
    byte = (unsigned char)value[0];
    if (!((byte >= (unsigned char)'a' && byte <= (unsigned char)'z') ||
          (byte >= (unsigned char)'0' && byte <= (unsigned char)'9'))) {
        return 0;
    }
    for (index = 1U; index < length; ++index) {
        byte = (unsigned char)value[index];
        if (!((byte >= (unsigned char)'a' && byte <= (unsigned char)'z') ||
              (byte >= (unsigned char)'0' && byte <= (unsigned char)'9') ||
              byte == (unsigned char)'-' || byte == (unsigned char)'_' ||
              byte == (unsigned char)'.' || byte == (unsigned char)'+')) {
            return 0;
        }
    }
    return 1;
}

static int valid_version(const char *value) {
    size_t length;
    size_t index;
    unsigned char byte;
    if (!bounded_c_string_length(value, REAPER_POLYGLOT_MAX_VERSION_BYTES, &length))
        return 0;
    for (index = 0U; index < length; ++index) {
        byte = (unsigned char)value[index];
        if (!((byte >= (unsigned char)'a' && byte <= (unsigned char)'z') ||
              (byte >= (unsigned char)'A' && byte <= (unsigned char)'Z') ||
              (byte >= (unsigned char)'0' && byte <= (unsigned char)'9') ||
              byte == (unsigned char)'-' || byte == (unsigned char)'_' ||
              byte == (unsigned char)'.' || byte == (unsigned char)'+')) {
            return 0;
        }
    }
    return 1;
}

static int valid_utf8_sequence(const unsigned char *bytes, size_t remaining,
                               size_t *sequence_size) {
    unsigned char first;
    unsigned char second;
    if (bytes == NULL || sequence_size == NULL || remaining == 0U) return 0;
    first = bytes[0];
    if (first <= 0x7FU) {
        *sequence_size = 1U;
        return 1;
    }
    if (first >= 0xC2U && first <= 0xDFU) {
        if (remaining < 2U || (bytes[1] & 0xC0U) != 0x80U) return 0;
        *sequence_size = 2U;
        return 1;
    }
    if (first >= 0xE0U && first <= 0xEFU) {
        if (remaining < 3U) return 0;
        second = bytes[1];
        if ((second & 0xC0U) != 0x80U || (bytes[2] & 0xC0U) != 0x80U)
            return 0;
        if ((first == 0xE0U && second < 0xA0U) ||
            (first == 0xEDU && second >= 0xA0U)) return 0;
        *sequence_size = 3U;
        return 1;
    }
    if (first >= 0xF0U && first <= 0xF4U) {
        if (remaining < 4U) return 0;
        second = bytes[1];
        if ((second & 0xC0U) != 0x80U ||
            (bytes[2] & 0xC0U) != 0x80U ||
            (bytes[3] & 0xC0U) != 0x80U) return 0;
        if ((first == 0xF0U && second < 0x90U) ||
            (first == 0xF4U && second > 0x8FU)) return 0;
        *sequence_size = 4U;
        return 1;
    }
    return 0;
}

static void json_skip_whitespace(struct ReaperPolyglotJsonParser *parser) {
    while (parser->position < parser->length) {
        unsigned char byte = parser->bytes[parser->position];
        if (byte != (unsigned char)' ' && byte != (unsigned char)'\t' &&
            byte != (unsigned char)'\n' && byte != (unsigned char)'\r') break;
        ++parser->position;
    }
}

static int json_read_hex4(struct ReaperPolyglotJsonParser *parser, uint32_t *value_out) {
    uint32_t value = 0U;
    size_t index;
    if (parser == NULL || value_out == NULL || parser->length - parser->position < 4U)
        return 0;
    for (index = 0U; index < 4U; ++index) {
        unsigned char byte = parser->bytes[parser->position++];
        uint32_t digit;
        if (byte >= (unsigned char)'0' && byte <= (unsigned char)'9')
            digit = (uint32_t)(byte - (unsigned char)'0');
        else if (byte >= (unsigned char)'a' && byte <= (unsigned char)'f')
            digit = (uint32_t)(byte - (unsigned char)'a') + 10U;
        else if (byte >= (unsigned char)'A' && byte <= (unsigned char)'F')
            digit = (uint32_t)(byte - (unsigned char)'A') + 10U;
        else
            return 0;
        value = (value << 4U) | digit;
    }
    *value_out = value;
    return 1;
}

static int json_parse_string(struct ReaperPolyglotJsonParser *parser) {
    if (parser == NULL || parser->position >= parser->length ||
        parser->bytes[parser->position] != (unsigned char)'"') return 0;
    ++parser->position;
    while (parser->position < parser->length) {
        unsigned char byte = parser->bytes[parser->position];
        if (byte == (unsigned char)'"') {
            ++parser->position;
            return 1;
        }
        if (byte < 0x20U) return 0;
        if (byte == (unsigned char)'\\') {
            uint32_t codepoint;
            if (parser->position + 1U >= parser->length) return 0;
            ++parser->position;
            byte = parser->bytes[parser->position++];
            if (byte == (unsigned char)'"' || byte == (unsigned char)'\\' ||
                byte == (unsigned char)'/' || byte == (unsigned char)'b' ||
                byte == (unsigned char)'f' || byte == (unsigned char)'n' ||
                byte == (unsigned char)'r' || byte == (unsigned char)'t') {
                continue;
            }
            if (byte != (unsigned char)'u' || !json_read_hex4(parser, &codepoint))
                return 0;
            if (codepoint >= 0xD800U && codepoint <= 0xDBFFU) {
                uint32_t low_surrogate;
                if (parser->length - parser->position < 6U ||
                    parser->bytes[parser->position] != (unsigned char)'\\' ||
                    parser->bytes[parser->position + 1U] != (unsigned char)'u')
                    return 0;
                parser->position += 2U;
                if (!json_read_hex4(parser, &low_surrogate) ||
                    low_surrogate < 0xDC00U || low_surrogate > 0xDFFFU) return 0;
            } else if (codepoint >= 0xDC00U && codepoint <= 0xDFFFU) {
                return 0;
            }
            continue;
        }
        if (byte < 0x80U) {
            ++parser->position;
        } else {
            size_t sequence_size;
            if (!valid_utf8_sequence(&parser->bytes[parser->position],
                                     parser->length - parser->position,
                                     &sequence_size)) return 0;
            parser->position += sequence_size;
        }
    }
    return 0;
}

static int json_parse_number(struct ReaperPolyglotJsonParser *parser) {
    size_t position;
    if (parser == NULL) return 0;
    position = parser->position;
    if (position < parser->length && parser->bytes[position] == (unsigned char)'-')
        ++position;
    if (position >= parser->length) return 0;
    if (parser->bytes[position] == (unsigned char)'0') {
        ++position;
        if (position < parser->length && parser->bytes[position] >= (unsigned char)'0' &&
            parser->bytes[position] <= (unsigned char)'9') return 0;
    } else if (parser->bytes[position] >= (unsigned char)'1' &&
               parser->bytes[position] <= (unsigned char)'9') {
        do {
            ++position;
        } while (position < parser->length &&
                 parser->bytes[position] >= (unsigned char)'0' &&
                 parser->bytes[position] <= (unsigned char)'9');
    } else {
        return 0;
    }
    if (position < parser->length && parser->bytes[position] == (unsigned char)'.') {
        ++position;
        if (position >= parser->length ||
            parser->bytes[position] < (unsigned char)'0' ||
            parser->bytes[position] > (unsigned char)'9') return 0;
        do {
            ++position;
        } while (position < parser->length &&
                 parser->bytes[position] >= (unsigned char)'0' &&
                 parser->bytes[position] <= (unsigned char)'9');
    }
    if (position < parser->length &&
        (parser->bytes[position] == (unsigned char)'e' ||
         parser->bytes[position] == (unsigned char)'E')) {
        ++position;
        if (position < parser->length &&
            (parser->bytes[position] == (unsigned char)'+' ||
             parser->bytes[position] == (unsigned char)'-')) ++position;
        if (position >= parser->length ||
            parser->bytes[position] < (unsigned char)'0' ||
            parser->bytes[position] > (unsigned char)'9') return 0;
        do {
            ++position;
        } while (position < parser->length &&
                 parser->bytes[position] >= (unsigned char)'0' &&
                 parser->bytes[position] <= (unsigned char)'9');
    }
    parser->position = position;
    return 1;
}

static int json_match_literal(struct ReaperPolyglotJsonParser *parser,
                              const char *literal, size_t literal_size) {
    if (parser == NULL || literal == NULL ||
        parser->length - parser->position < literal_size ||
        memcmp(parser->bytes + parser->position, literal, literal_size) != 0)
        return 0;
    parser->position += literal_size;
    return 1;
}

static int json_parse_value(struct ReaperPolyglotJsonParser *parser, size_t depth);

static int json_parse_array(struct ReaperPolyglotJsonParser *parser, size_t depth) {
    if (parser->bytes[parser->position] != (unsigned char)'[') return 0;
    ++parser->position;
    json_skip_whitespace(parser);
    if (parser->position < parser->length &&
        parser->bytes[parser->position] == (unsigned char)']') {
        ++parser->position;
        return 1;
    }
    for (;;) {
        if (!json_parse_value(parser, depth + 1U)) return 0;
        json_skip_whitespace(parser);
        if (parser->position >= parser->length) return 0;
        if (parser->bytes[parser->position] == (unsigned char)']') {
            ++parser->position;
            return 1;
        }
        if (parser->bytes[parser->position] != (unsigned char)',') return 0;
        ++parser->position;
        json_skip_whitespace(parser);
    }
}

static int json_parse_object(struct ReaperPolyglotJsonParser *parser, size_t depth) {
    if (parser->bytes[parser->position] != (unsigned char)'{') return 0;
    ++parser->position;
    json_skip_whitespace(parser);
    if (parser->position < parser->length &&
        parser->bytes[parser->position] == (unsigned char)'}') {
        ++parser->position;
        return 1;
    }
    for (;;) {
        if (!json_parse_string(parser)) return 0;
        json_skip_whitespace(parser);
        if (parser->position >= parser->length ||
            parser->bytes[parser->position] != (unsigned char)':') return 0;
        ++parser->position;
        json_skip_whitespace(parser);
        if (!json_parse_value(parser, depth + 1U)) return 0;
        json_skip_whitespace(parser);
        if (parser->position >= parser->length) return 0;
        if (parser->bytes[parser->position] == (unsigned char)'}') {
            ++parser->position;
            return 1;
        }
        if (parser->bytes[parser->position] != (unsigned char)',') return 0;
        ++parser->position;
        json_skip_whitespace(parser);
    }
}

static int json_parse_value(struct ReaperPolyglotJsonParser *parser, size_t depth) {
    unsigned char byte;
    if (parser == NULL || depth > REAPER_POLYGLOT_MAX_JSON_DEPTH ||
        parser->position >= parser->length) return 0;
    json_skip_whitespace(parser);
    if (parser->position >= parser->length) return 0;
    byte = parser->bytes[parser->position];
    if (byte == (unsigned char)'{') return json_parse_object(parser, depth);
    if (byte == (unsigned char)'[') return json_parse_array(parser, depth);
    if (byte == (unsigned char)'"') return json_parse_string(parser);
    if (byte == (unsigned char)'t')
        return json_match_literal(parser, "true", 4U);
    if (byte == (unsigned char)'f')
        return json_match_literal(parser, "false", 5U);
    if (byte == (unsigned char)'n')
        return json_match_literal(parser, "null", 4U);
    return json_parse_number(parser);
}

static int valid_json_object(const char *json, uint64_t json_size) {
    struct ReaperPolyglotJsonParser parser;
    if (json == NULL || json_size == 0U ||
        json_size > (uint64_t)REAPER_POLYGLOT_MAX_PAYLOAD_BYTES) return 0;
    parser.bytes = (const unsigned char *)json;
    parser.length = (size_t)json_size;
    parser.position = 0U;
    json_skip_whitespace(&parser);
    if (parser.position >= parser.length ||
        parser.bytes[parser.position] != (unsigned char)'{') return 0;
    if (!json_parse_object(&parser, 0U)) return 0;
    json_skip_whitespace(&parser);
    return parser.position == parser.length;
}

static uint64_t operation_capability(ReaperPolyglotOperation operation) {
    switch (operation) {
        case REAPER_POLYGLOT_OPERATION_INSPECT: return REAPER_POLYGLOT_CAP_INSPECT;
        case REAPER_POLYGLOT_OPERATION_VALIDATE: return REAPER_POLYGLOT_CAP_VALIDATE;
        case REAPER_POLYGLOT_OPERATION_COMPILE: return REAPER_POLYGLOT_CAP_COMPILE;
        case REAPER_POLYGLOT_OPERATION_EXECUTE: return REAPER_POLYGLOT_CAP_EXECUTE;
        case REAPER_POLYGLOT_OPERATION_CALL: return REAPER_POLYGLOT_CAP_CALL;
        default: return UINT64_C(0);
    }
}

static int operation_needs_authorization(ReaperPolyglotOperation operation) {
    return operation == REAPER_POLYGLOT_OPERATION_COMPILE ||
           operation == REAPER_POLYGLOT_OPERATION_EXECUTE ||
           operation == REAPER_POLYGLOT_OPERATION_CALL;
}

static int valid_registry(const ReaperPolyglotRegistryV1 *registry) {
    return registry != NULL &&
           registry->abi_version == REAPER_POLYGLOT_ABI_VERSION &&
           registry->struct_size >= (uint32_t)sizeof *registry &&
           registry->adapters != NULL &&
           registry->capacity > 0U &&
           registry->capacity <= REAPER_POLYGLOT_MAX_ADAPTERS &&
           registry->count <= registry->capacity &&
           registry->sealed <= 1U &&
           (registry->allowed_capabilities & ~REAPER_POLYGLOT_KNOWN_CAPABILITIES) == 0U &&
           registry->max_request_bytes > 0U &&
           registry->max_request_bytes <= (uint64_t)REAPER_POLYGLOT_MAX_PAYLOAD_BYTES &&
           registry->max_response_bytes > 0U &&
           registry->max_response_bytes <= (uint64_t)REAPER_POLYGLOT_MAX_PAYLOAD_BYTES &&
           registry->max_memory_bytes > 0U &&
           registry->max_steps > 0U &&
           registry->max_wall_time_ms > 0U;
}

static const ReaperPolyglotAdapterV1 *find_adapter(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id
) {
    size_t index;
    for (index = 0U; index < registry->count; ++index) {
        const ReaperPolyglotAdapterV1 *adapter = &registry->adapters[index];
        if (strcmp(adapter->language_id, language_id) == 0 &&
            strcmp(adapter->runtime_id, runtime_id) == 0) return adapter;
    }
    return NULL;
}

ReaperPolyglotStatus reaper_polyglot_registry_init(
    ReaperPolyglotRegistryV1 *registry,
    ReaperPolyglotAdapterV1 *adapter_storage,
    size_t adapter_capacity,
    const ReaperPolyglotPolicyV1 *policy,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (registry == NULL || adapter_storage == NULL || policy == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "registry, adapter storage and policy are required");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (policy->abi_version != REAPER_POLYGLOT_ABI_VERSION ||
        policy->struct_size < (uint32_t)sizeof *policy) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "polyglot policy ABI version or structure size is unsupported");
        return REAPER_POLYGLOT_ABI_MISMATCH;
    }
    if (adapter_capacity == 0U || adapter_capacity > REAPER_POLYGLOT_MAX_ADAPTERS ||
        (policy->allowed_capabilities & ~REAPER_POLYGLOT_KNOWN_CAPABILITIES) != 0U ||
        policy->max_request_bytes == 0U ||
        policy->max_request_bytes > (uint64_t)REAPER_POLYGLOT_MAX_PAYLOAD_BYTES ||
        policy->max_response_bytes == 0U ||
        policy->max_response_bytes > (uint64_t)REAPER_POLYGLOT_MAX_PAYLOAD_BYTES ||
        policy->max_memory_bytes == 0U || policy->max_steps == 0U ||
        policy->max_wall_time_ms == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "adapter capacity, capability mask or resource limits are invalid");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }

    memset(registry, 0, sizeof *registry);
    memset(adapter_storage, 0, adapter_capacity * sizeof *adapter_storage);
    registry->abi_version = REAPER_POLYGLOT_ABI_VERSION;
    registry->struct_size = (uint32_t)sizeof *registry;
    registry->adapters = adapter_storage;
    registry->capacity = adapter_capacity;
    registry->allowed_capabilities = policy->allowed_capabilities;
    registry->max_request_bytes = policy->max_request_bytes;
    registry->max_response_bytes = policy->max_response_bytes;
    registry->max_memory_bytes = policy->max_memory_bytes;
    registry->max_steps = policy->max_steps;
    registry->max_wall_time_ms = policy->max_wall_time_ms;
    registry->authorize = policy->authorize;
    registry->authorization_context = policy->authorization_context;
    return REAPER_POLYGLOT_OK;
}

ReaperPolyglotStatus reaper_polyglot_register_adapter(
    ReaperPolyglotRegistryV1 *registry,
    const ReaperPolyglotAdapterV1 *adapter,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    size_t index;
    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (!valid_registry(registry) || adapter == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity, "registry or adapter is invalid");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (registry->sealed != 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "registry is sealed; create and publish a new registry generation");
        return REAPER_POLYGLOT_REGISTRY_SEALED;
    }
    if (adapter->abi_version != REAPER_POLYGLOT_ABI_VERSION ||
        adapter->struct_size < (uint32_t)sizeof *adapter) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "adapter ABI version or structure size is unsupported");
        return REAPER_POLYGLOT_ABI_MISMATCH;
    }
    if (!valid_identifier(adapter->language_id, REAPER_POLYGLOT_MAX_ID_BYTES) ||
        !valid_identifier(adapter->runtime_id, REAPER_POLYGLOT_MAX_ID_BYTES) ||
        !valid_version(adapter->runtime_version) || adapter->dispatch == NULL ||
        (adapter->capabilities & ~REAPER_POLYGLOT_KNOWN_CAPABILITIES) != 0U ||
        (adapter->capabilities & REAPER_POLYGLOT_CAP_INSPECT) == 0U ||
        (adapter->verification != REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY &&
         adapter->verification != REAPER_POLYGLOT_ADAPTER_VERIFIED)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "adapter identity, version, callback, verification or capabilities are invalid");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (adapter->verification == REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY &&
        (adapter->capabilities & (REAPER_POLYGLOT_CAP_COMPILE |
                                  REAPER_POLYGLOT_CAP_EXECUTE |
                                  REAPER_POLYGLOT_CAP_CALL)) != 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "inspect-only adapters cannot advertise compile, execute or call capabilities");
        return REAPER_POLYGLOT_ACCESS_DENIED;
    }
    for (index = 0U; index < registry->count; ++index) {
        const ReaperPolyglotAdapterV1 *existing = &registry->adapters[index];
        if (strcmp(existing->language_id, adapter->language_id) == 0 &&
            strcmp(existing->runtime_id, adapter->runtime_id) == 0) {
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "language/runtime adapter pair is already registered");
            return REAPER_POLYGLOT_DUPLICATE;
        }
    }
    if (registry->count >= registry->capacity) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "adapter registry capacity is exhausted");
        return REAPER_POLYGLOT_LIMIT;
    }
    registry->adapters[registry->count] = *adapter;
    ++registry->count;
    return REAPER_POLYGLOT_OK;
}

ReaperPolyglotStatus reaper_polyglot_registry_seal(
    ReaperPolyglotRegistryV1 *registry,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (!valid_registry(registry)) {
        write_diagnostic(diagnostic, diagnostic_capacity, "registry is invalid");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (registry->sealed != 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity, "registry is already sealed");
        return REAPER_POLYGLOT_REGISTRY_SEALED;
    }
    registry->sealed = 1U;
    return REAPER_POLYGLOT_OK;
}

size_t reaper_polyglot_adapter_count(const ReaperPolyglotRegistryV1 *registry) {
    if (!valid_registry(registry)) return 0U;
    return registry->count;
}

const ReaperPolyglotAdapterV1 *reaper_polyglot_adapter_at(
    const ReaperPolyglotRegistryV1 *registry,
    size_t index
) {
    if (reaper_polyglot_adapter_count(registry) == 0U || index >= registry->count)
        return NULL;
    return &registry->adapters[index];
}

ReaperPolyglotStatus reaper_polyglot_dispatch(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    const ReaperPolyglotAdapterV1 *adapter;
    uint64_t required_capability;
    size_t bounded_response_capacity;
    size_t produced = 0U;
    int adapter_status;

    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (response_size == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity, "response_size is required");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    *response_size = 0U;

    if (!valid_registry(registry) || language_id == NULL || runtime_id == NULL || request == NULL ||
        response_json == NULL || response_capacity == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "registry, exact language/runtime IDs, request and output buffer are required");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (registry->sealed == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "seal the adapter registry before dispatch");
        return REAPER_POLYGLOT_REGISTRY_NOT_SEALED;
    }
    if (!valid_identifier(language_id, REAPER_POLYGLOT_MAX_ID_BYTES) ||
        !valid_identifier(runtime_id, REAPER_POLYGLOT_MAX_ID_BYTES)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "language_id and runtime_id must be canonical lowercase identifiers");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (request->abi_version != REAPER_POLYGLOT_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof *request) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "request ABI version or structure size is unsupported");
        return REAPER_POLYGLOT_ABI_MISMATCH;
    }
    required_capability = operation_capability(request->operation);
    if (required_capability == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity, "operation is not recognized by polyglot ABI v1");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }
    if ((registry->allowed_capabilities & required_capability) == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "host policy has not granted the requested operation capability");
        return REAPER_POLYGLOT_ACCESS_DENIED;
    }
    if ((uint64_t)request->request_json_size > registry->max_request_bytes ||
        request->request_json_size == 0U ||
        request->memory_budget_bytes == 0U || request->step_budget == 0U ||
        request->wall_time_ms == 0U ||
        request->memory_budget_bytes > registry->max_memory_bytes ||
        request->step_budget > registry->max_steps ||
        request->wall_time_ms > registry->max_wall_time_ms ||
        request->capability_token_size > (uint64_t)REAPER_POLYGLOT_MAX_TOKEN_BYTES ||
        (request->capability_token_size > 0U && request->capability_token == NULL)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "request size, token or execution budget is outside the host policy limits");
        return REAPER_POLYGLOT_LIMIT;
    }
    if (!valid_json_object(request->request_json, request->request_json_size)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "request_json must be one valid UTF-8 JSON object without trailing data");
        return REAPER_POLYGLOT_INVALID_JSON;
    }
    adapter = find_adapter(registry, language_id, runtime_id);
    if (adapter == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "no registered adapter matches this exact language/runtime pair");
        return REAPER_POLYGLOT_NOT_FOUND;
    }
    if ((adapter->capabilities & required_capability) == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "selected adapter does not implement the requested operation");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }
    if (request->operation == REAPER_POLYGLOT_OPERATION_COMPILE ||
        request->operation == REAPER_POLYGLOT_OPERATION_EXECUTE ||
        request->operation == REAPER_POLYGLOT_OPERATION_CALL) {
        if (adapter->verification != REAPER_POLYGLOT_ADAPTER_VERIFIED) {
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "unverified foreign adapters remain inspect-only");
            return REAPER_POLYGLOT_ACCESS_DENIED;
        }
    }
    if (operation_needs_authorization(request->operation)) {
        if (request->capability_token == NULL || request->capability_token_size == 0U ||
            registry->authorize == NULL) {
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "compile, execute and call require a host-validated capability token");
            return REAPER_POLYGLOT_ACCESS_DENIED;
        }
        if (memchr(request->capability_token, '\0',
                   (size_t)request->capability_token_size) != NULL ||
            registry->authorize(registry->authorization_context, adapter, request,
                                request->capability_token,
                                (size_t)request->capability_token_size) != 0) {
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "host capability broker rejected the supplied token or request");
            return REAPER_POLYGLOT_ACCESS_DENIED;
        }
    }

    bounded_response_capacity = response_capacity;
    if ((uint64_t)bounded_response_capacity > registry->max_response_bytes)
        bounded_response_capacity = (size_t)registry->max_response_bytes;
    adapter_status = adapter->dispatch(adapter->context, request, response_json,
                                        bounded_response_capacity, &produced,
                                        diagnostic, diagnostic_capacity);
    if (adapter_status != 0) {
        if (diagnostic == NULL || diagnostic_capacity == 0U || diagnostic[0] == '\0')
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "language adapter reported a dispatch failure");
        return REAPER_POLYGLOT_ADAPTER_FAILURE;
    }
    if (produced == 0U || produced > bounded_response_capacity ||
        (uint64_t)produced > registry->max_response_bytes ||
        !valid_json_object(response_json, (uint64_t)produced)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "adapter response exceeded its buffer or violated the JSON object contract");
        return REAPER_POLYGLOT_CONTRACT_VIOLATION;
    }

    *response_size = produced;
    clear_diagnostic(diagnostic, diagnostic_capacity);
    return REAPER_POLYGLOT_OK;
}

ReaperPolyglotStatus reaper_polyglot_route_validate(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRouteV1 *route,
    ReaperPolyglotOperation operation,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    const ReaperPolyglotAdapterV1 *adapter;
    uint64_t required_capability;

    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (!valid_registry(registry) || language_id == NULL || runtime_id == NULL ||
        route == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "registry, exact language/runtime IDs and route are required");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (registry->sealed == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "seal the adapter registry before validating a route");
        return REAPER_POLYGLOT_REGISTRY_NOT_SEALED;
    }
    if (route->abi_version != REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION ||
        route->struct_size < (uint32_t)sizeof *route) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "subordination route ABI version or structure size is unsupported");
        return REAPER_POLYGLOT_ABI_MISMATCH;
    }

    switch (route->authority) {
        case REAPER_POLYGLOT_AUTHORITY_CORE:
        case REAPER_POLYGLOT_AUTHORITY_SUBORDINATE:
        case REAPER_POLYGLOT_AUTHORITY_ADAPTER:
        case REAPER_POLYGLOT_AUTHORITY_SANDBOX:
            break;
        default:
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "authority level is not defined by subordination ABI v1");
            return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    switch (route->transport) {
        case REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI:
        case REAPER_POLYGLOT_TRANSPORT_ASYNC_IPC:
        case REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM:
        case REAPER_POLYGLOT_TRANSPORT_PARALLEL_STREAM:
            break;
        default:
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "transport mode is not defined by subordination ABI v1");
            return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }

    required_capability = operation_capability(operation);
    if (required_capability == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "operation is not recognized by subordination ABI v1");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }
    if (!valid_identifier(language_id, REAPER_POLYGLOT_MAX_ID_BYTES) ||
        !valid_identifier(runtime_id, REAPER_POLYGLOT_MAX_ID_BYTES)) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "language_id and runtime_id must be canonical lowercase identifiers");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }

    /* L0 owns Reaper semantics and is not a foreign-adapter authority. */
    if (route->authority == REAPER_POLYGLOT_AUTHORITY_CORE) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "L0 core logic is owned by Reaper and does not dispatch through a foreign adapter");
        return REAPER_POLYGLOT_ACCESS_DENIED;
    }

    /* L3 requires a separately supervised process. Never equate an in-process
     * callback with a sandbox; v1 does not ship the required process supervisor. */
    if (route->authority == REAPER_POLYGLOT_AUTHORITY_SANDBOX) {
        if (route->transport == REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI) {
            write_diagnostic(diagnostic, diagnostic_capacity,
                             "L3 sandbox code cannot execute inside the Reaper process");
            return REAPER_POLYGLOT_ACCESS_DENIED;
        }
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "L3 external-process supervision is not implemented by Polyglot Bridge v1");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }

    /* Only synchronous C ABI callbacks are executable in this release. */
    if (route->transport != REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "requested transport has no registered host supervisor in Polyglot Bridge v1");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }

    adapter = find_adapter(registry, language_id, runtime_id);
    if (adapter == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "no registered adapter matches this exact language/runtime pair");
        return REAPER_POLYGLOT_NOT_FOUND;
    }
    if ((registry->allowed_capabilities & required_capability) == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "host policy has not granted the requested operation capability");
        return REAPER_POLYGLOT_ACCESS_DENIED;
    }
    if ((adapter->capabilities & required_capability) == 0U) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "selected adapter does not implement the requested operation");
        return REAPER_POLYGLOT_UNSUPPORTED;
    }
    if ((route->authority == REAPER_POLYGLOT_AUTHORITY_SUBORDINATE ||
         operation_needs_authorization(operation)) &&
        adapter->verification != REAPER_POLYGLOT_ADAPTER_VERIFIED) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "L1 subordinates and privileged adapter operations require host verification");
        return REAPER_POLYGLOT_ACCESS_DENIED;
    }
    return REAPER_POLYGLOT_OK;
}

ReaperPolyglotStatus reaper_polyglot_dispatch_routed(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRouteV1 *route,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
) {
    ReaperPolyglotStatus route_status;

    clear_diagnostic(diagnostic, diagnostic_capacity);
    if (response_size == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity, "response_size is required");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    *response_size = 0U;
    if (request == NULL) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "request is required for routed dispatch");
        return REAPER_POLYGLOT_INVALID_ARGUMENT;
    }
    if (request->abi_version != REAPER_POLYGLOT_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof *request) {
        write_diagnostic(diagnostic, diagnostic_capacity,
                         "request ABI version or structure size is unsupported");
        return REAPER_POLYGLOT_ABI_MISMATCH;
    }

    route_status = reaper_polyglot_route_validate(
        registry, language_id, runtime_id, route, request->operation,
        diagnostic, diagnostic_capacity);
    if (route_status != REAPER_POLYGLOT_OK) return route_status;

    return reaper_polyglot_dispatch(
        registry, language_id, runtime_id, request, response_json,
        response_capacity, response_size, diagnostic, diagnostic_capacity);
}

const char *reaper_polyglot_authority_name(ReaperPolyglotAuthorityLevel authority) {
    switch (authority) {
        case REAPER_POLYGLOT_AUTHORITY_CORE: return "core";
        case REAPER_POLYGLOT_AUTHORITY_SUBORDINATE: return "subordinate";
        case REAPER_POLYGLOT_AUTHORITY_ADAPTER: return "adapter";
        case REAPER_POLYGLOT_AUTHORITY_SANDBOX: return "sandbox";
        default: return "unknown_authority";
    }
}

const char *reaper_polyglot_transport_name(ReaperPolyglotTransportMode transport) {
    switch (transport) {
        case REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI: return "sync_c_abi";
        case REAPER_POLYGLOT_TRANSPORT_ASYNC_IPC: return "async_ipc";
        case REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM: return "zero_copy_shm";
        case REAPER_POLYGLOT_TRANSPORT_PARALLEL_STREAM: return "parallel_stream";
        default: return "unknown_transport";
    }
}

const char *reaper_polyglot_status_name(ReaperPolyglotStatus status) {
    switch (status) {
        case REAPER_POLYGLOT_OK: return "ok";
        case REAPER_POLYGLOT_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_POLYGLOT_ABI_MISMATCH: return "abi_mismatch";
        case REAPER_POLYGLOT_LIMIT: return "limit";
        case REAPER_POLYGLOT_DUPLICATE: return "duplicate";
        case REAPER_POLYGLOT_REGISTRY_SEALED: return "registry_sealed";
        case REAPER_POLYGLOT_REGISTRY_NOT_SEALED: return "registry_not_sealed";
        case REAPER_POLYGLOT_NOT_FOUND: return "not_found";
        case REAPER_POLYGLOT_UNSUPPORTED: return "unsupported";
        case REAPER_POLYGLOT_ACCESS_DENIED: return "access_denied";
        case REAPER_POLYGLOT_ADAPTER_FAILURE: return "adapter_failure";
        case REAPER_POLYGLOT_CONTRACT_VIOLATION: return "contract_violation";
        case REAPER_POLYGLOT_INVALID_JSON: return "invalid_json";
        default: return "unknown_status";
    }
}

const char *reaper_polyglot_operation_name(ReaperPolyglotOperation operation) {
    switch (operation) {
        case REAPER_POLYGLOT_OPERATION_INSPECT: return "inspect";
        case REAPER_POLYGLOT_OPERATION_VALIDATE: return "validate";
        case REAPER_POLYGLOT_OPERATION_COMPILE: return "compile";
        case REAPER_POLYGLOT_OPERATION_EXECUTE: return "execute";
        case REAPER_POLYGLOT_OPERATION_CALL: return "call";
        default: return "unknown_operation";
    }
}
