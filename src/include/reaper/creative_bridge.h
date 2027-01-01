#ifndef REAPER_CREATIVE_BRIDGE_H
#define REAPER_CREATIVE_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_CREATIVE_BRIDGE_ABI_V1 1U
#define REAPER_CREATIVE_BRIDGE_MAX_MODULES 32U
#define REAPER_CREATIVE_BRIDGE_MAX_MESSAGES 256U
#define REAPER_CREATIVE_BRIDGE_MAX_PAYLOAD 512U
#define REAPER_CREATIVE_BRIDGE_ID_BYTES 64U
#define REAPER_CREATIVE_BRIDGE_SCHEMA_BYTES 64U

typedef enum ReaperCreativeBridgeStatus {
    REAPER_BRIDGE_OK = 0,
    REAPER_BRIDGE_INVALID_ARGUMENT,
    REAPER_BRIDGE_CAPACITY_EXCEEDED,
    REAPER_BRIDGE_DUPLICATE_MODULE,
    REAPER_BRIDGE_MODULE_NOT_FOUND,
    REAPER_BRIDGE_CAPABILITY_DENIED,
    REAPER_BRIDGE_SEQUENCE_REJECTED,
    REAPER_BRIDGE_EMPTY,
    REAPER_BRIDGE_BUFFER_TOO_SMALL
} ReaperCreativeBridgeStatus;

typedef struct ReaperCreativeModuleDesc {
    const char *module_id;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t provides;
    uint64_t accepts;
    int enabled;
} ReaperCreativeModuleDesc;

typedef struct ReaperCreativeMessageInfo {
    char source_id[REAPER_CREATIVE_BRIDGE_ID_BYTES];
    char target_id[REAPER_CREATIVE_BRIDGE_ID_BYTES];
    char schema[REAPER_CREATIVE_BRIDGE_SCHEMA_BYTES];
    uint64_t capability;
    uint64_t sequence;
    size_t payload_size;
} ReaperCreativeMessageInfo;

typedef struct ReaperCreativeBridge ReaperCreativeBridge;

/*
 * Bounded, synchronous in-process message bridge. The host serializes calls;
 * this ABI does not create threads, load modules, access devices or perform I/O.
 */
ReaperCreativeBridgeStatus reaper_creative_bridge_create(
    size_t module_capacity,
    size_t message_capacity,
    ReaperCreativeBridge **out_bridge
);
void reaper_creative_bridge_destroy(ReaperCreativeBridge *bridge);

ReaperCreativeBridgeStatus reaper_creative_bridge_register(
    ReaperCreativeBridge *bridge,
    const ReaperCreativeModuleDesc *description
);

ReaperCreativeBridgeStatus reaper_creative_bridge_send(
    ReaperCreativeBridge *bridge,
    const char *source_id,
    const char *target_id,
    uint64_t capability,
    uint64_t sequence,
    const char *schema,
    const void *payload,
    size_t payload_size
);

/* Too-small receive buffers do not consume the queued message. */
ReaperCreativeBridgeStatus reaper_creative_bridge_receive(
    ReaperCreativeBridge *bridge,
    const char *target_id,
    void *payload,
    size_t payload_capacity,
    ReaperCreativeMessageInfo *out_message
);

size_t reaper_creative_bridge_module_count(const ReaperCreativeBridge *bridge);
size_t reaper_creative_bridge_queued_count(const ReaperCreativeBridge *bridge);
const char *reaper_creative_bridge_status_name(ReaperCreativeBridgeStatus status);

#ifdef __cplusplus
}
#endif

#endif
