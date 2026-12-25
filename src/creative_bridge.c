#include "reaper/creative_bridge.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    char id[REAPER_CREATIVE_BRIDGE_ID_BYTES];
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t provides;
    uint64_t accepts;
    uint64_t last_sequence;
    int enabled;
} BridgeModule;

typedef struct {
    ReaperCreativeMessageInfo info;
    unsigned char payload[REAPER_CREATIVE_BRIDGE_MAX_PAYLOAD];
} BridgeMessage;

struct ReaperCreativeBridge {
    size_t module_count;
    size_t module_capacity;
    size_t message_count;
    size_t message_capacity;
    BridgeModule *modules;
    BridgeMessage *messages;
};

static int valid_boolean(int value)
{
    return value == 0 || value == 1;
}

static int copy_module_id(char *destination, const char *source)
{
    size_t index;
    size_t length;

    if (destination == NULL || source == NULL) return 0;
    length = strlen(source);
    if (length == 0U || length >= REAPER_CREATIVE_BRIDGE_ID_BYTES) return 0;
    if (!((source[0] >= 'A' && source[0] <= 'Z') ||
          (source[0] >= 'a' && source[0] <= 'z') || source[0] == '_')) {
        return 0;
    }
    for (index = 0U; index < length; ++index) {
        unsigned char value = (unsigned char)source[index];
        if (!((value >= 'A' && value <= 'Z') ||
              (value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') ||
              value == '_' || value == '-' || value == '.')) {
            return 0;
        }
    }
    memcpy(destination, source, length + 1U);
    return 1;
}

static int valid_schema(const char *schema)
{
    size_t index;
    size_t length;

    if (schema == NULL) return 0;
    length = strlen(schema);
    if (length == 0U || length >= REAPER_CREATIVE_BRIDGE_SCHEMA_BYTES) return 0;
    for (index = 0U; index < length; ++index) {
        unsigned char value = (unsigned char)schema[index];
        if (!((value >= 'A' && value <= 'Z') ||
              (value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') ||
              value == '.' || value == '_' || value == '-' || value == '/')) {
            return 0;
        }
    }
    return 1;
}

static size_t module_index(const ReaperCreativeBridge *bridge, const char *id)
{
    size_t index;
    if (bridge == NULL || id == NULL) return SIZE_MAX;
    for (index = 0U; index < bridge->module_count; ++index) {
        if (strcmp(bridge->modules[index].id, id) == 0) return index;
    }
    return SIZE_MAX;
}

ReaperCreativeBridgeStatus reaper_creative_bridge_create(
    size_t module_capacity,
    size_t message_capacity,
    ReaperCreativeBridge **out_bridge)
{
    ReaperCreativeBridge *bridge;

    if (out_bridge == NULL || module_capacity == 0U ||
        module_capacity > REAPER_CREATIVE_BRIDGE_MAX_MODULES ||
        message_capacity == 0U ||
        message_capacity > REAPER_CREATIVE_BRIDGE_MAX_MESSAGES) {
        return REAPER_BRIDGE_INVALID_ARGUMENT;
    }
    *out_bridge = NULL;
    bridge = (ReaperCreativeBridge *)calloc(1U, sizeof *bridge);
    if (bridge == NULL) return REAPER_BRIDGE_CAPACITY_EXCEEDED;

    bridge->modules = (BridgeModule *)calloc(module_capacity, sizeof *bridge->modules);
    bridge->messages = (BridgeMessage *)calloc(message_capacity, sizeof *bridge->messages);
    if (bridge->modules == NULL || bridge->messages == NULL) {
        reaper_creative_bridge_destroy(bridge);
        return REAPER_BRIDGE_CAPACITY_EXCEEDED;
    }
    bridge->module_capacity = module_capacity;
    bridge->message_capacity = message_capacity;
    *out_bridge = bridge;
    return REAPER_BRIDGE_OK;
}

void reaper_creative_bridge_destroy(ReaperCreativeBridge *bridge)
{
    if (bridge == NULL) return;
    free(bridge->modules);
    free(bridge->messages);
    free(bridge);
}

ReaperCreativeBridgeStatus reaper_creative_bridge_register(
    ReaperCreativeBridge *bridge,
    const ReaperCreativeModuleDesc *description)
{
    BridgeModule module;

    if (bridge == NULL || description == NULL ||
        !copy_module_id(module.id, description->module_id) ||
        description->abi_major == 0U || !valid_boolean(description->enabled)) {
        return REAPER_BRIDGE_INVALID_ARGUMENT;
    }
    if (bridge->module_count >= bridge->module_capacity) {
        return REAPER_BRIDGE_CAPACITY_EXCEEDED;
    }
    if (module_index(bridge, module.id) != SIZE_MAX) {
        return REAPER_BRIDGE_DUPLICATE_MODULE;
    }

    memset(&module, 0, sizeof module);
    (void)copy_module_id(module.id, description->module_id);
    module.abi_major = description->abi_major;
    module.abi_minor = description->abi_minor;
    module.provides = description->provides;
    module.accepts = description->accepts;
    module.enabled = description->enabled;
    bridge->modules[bridge->module_count] = module;
    ++bridge->module_count;
    return REAPER_BRIDGE_OK;
}

ReaperCreativeBridgeStatus reaper_creative_bridge_send(
    ReaperCreativeBridge *bridge,
    const char *source_id,
    const char *target_id,
    uint64_t capability,
    uint64_t sequence,
    const char *schema,
    const void *payload,
    size_t payload_size)
{
    size_t source_index;
    size_t target_index;
    BridgeModule *source;
    const BridgeModule *target;
    BridgeMessage *message;

    if (bridge == NULL || !valid_schema(schema) ||
        payload == NULL || payload_size == 0U ||
        payload_size > REAPER_CREATIVE_BRIDGE_MAX_PAYLOAD ||
        capability == 0U || (capability & (capability - 1U)) != 0U ||
        sequence == 0U) {
        return REAPER_BRIDGE_INVALID_ARGUMENT;
    }
    source_index = module_index(bridge, source_id);
    target_index = module_index(bridge, target_id);
    if (source_index == SIZE_MAX || target_index == SIZE_MAX) {
        return REAPER_BRIDGE_MODULE_NOT_FOUND;
    }
    source = &bridge->modules[source_index];
    target = &bridge->modules[target_index];
    if (!source->enabled || !target->enabled ||
        (source->provides & capability) == 0U ||
        (target->accepts & capability) == 0U ||
        source_index == target_index) {
        return REAPER_BRIDGE_CAPABILITY_DENIED;
    }
    if (sequence <= source->last_sequence) {
        return REAPER_BRIDGE_SEQUENCE_REJECTED;
    }
    if (bridge->message_count >= bridge->message_capacity) {
        return REAPER_BRIDGE_CAPACITY_EXCEEDED;
    }

    message = &bridge->messages[bridge->message_count];
    memset(message, 0, sizeof *message);
    (void)copy_module_id(message->info.source_id, source_id);
    (void)copy_module_id(message->info.target_id, target_id);
    (void)memcpy(message->info.schema, schema, strlen(schema) + 1U);
    message->info.capability = capability;
    message->info.sequence = sequence;
    message->info.payload_size = payload_size;
    memcpy(message->payload, payload, payload_size);
    source->last_sequence = sequence;
    ++bridge->message_count;
    return REAPER_BRIDGE_OK;
}

ReaperCreativeBridgeStatus reaper_creative_bridge_receive(
    ReaperCreativeBridge *bridge,
    const char *target_id,
    void *payload,
    size_t payload_capacity,
    ReaperCreativeMessageInfo *out_message)
{
    size_t index;

    if (bridge == NULL || target_id == NULL || target_id[0] == '\0' ||
        out_message == NULL || (payload == NULL && payload_capacity != 0U)) {
        return REAPER_BRIDGE_INVALID_ARGUMENT;
    }
    if (module_index(bridge, target_id) == SIZE_MAX) {
        return REAPER_BRIDGE_MODULE_NOT_FOUND;
    }
    for (index = 0U; index < bridge->message_count; ++index) {
        BridgeMessage *message = &bridge->messages[index];
        if (strcmp(message->info.target_id, target_id) != 0) continue;
        *out_message = message->info;
        if (payload == NULL || payload_capacity < message->info.payload_size) {
            return REAPER_BRIDGE_BUFFER_TOO_SMALL;
        }
        memcpy(payload, message->payload, message->info.payload_size);
        if (index + 1U < bridge->message_count) {
            memmove(bridge->messages + index, bridge->messages + index + 1U,
                    (bridge->message_count - index - 1U) * sizeof *bridge->messages);
        }
        --bridge->message_count;
        memset(&bridge->messages[bridge->message_count], 0, sizeof *bridge->messages);
        return REAPER_BRIDGE_OK;
    }
    return REAPER_BRIDGE_EMPTY;
}

size_t reaper_creative_bridge_module_count(const ReaperCreativeBridge *bridge)
{
    return bridge == NULL ? 0U : bridge->module_count;
}

size_t reaper_creative_bridge_queued_count(const ReaperCreativeBridge *bridge)
{
    return bridge == NULL ? 0U : bridge->message_count;
}

const char *reaper_creative_bridge_status_name(ReaperCreativeBridgeStatus status)
{
    switch (status) {
    case REAPER_BRIDGE_OK: return "ok";
    case REAPER_BRIDGE_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_BRIDGE_CAPACITY_EXCEEDED: return "capacity_exceeded";
    case REAPER_BRIDGE_DUPLICATE_MODULE: return "duplicate_module";
    case REAPER_BRIDGE_MODULE_NOT_FOUND: return "module_not_found";
    case REAPER_BRIDGE_CAPABILITY_DENIED: return "capability_denied";
    case REAPER_BRIDGE_SEQUENCE_REJECTED: return "sequence_rejected";
    case REAPER_BRIDGE_EMPTY: return "empty";
    case REAPER_BRIDGE_BUFFER_TOO_SMALL: return "buffer_too_small";
    default: return "unknown";
    }
}
