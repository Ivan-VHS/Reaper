#ifndef REAPER_WEB_ACTIONS_H
#define REAPER_WEB_ACTIONS_H

#include "reaper/web_frontend.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WEB_ACTION_ABI_VERSION 1u
#define REAPER_WEB_ACTION_MAX_HANDLERS 16384u
#define REAPER_WEB_ACTION_MAX_EXTERNAL_PAYLOAD_BYTES (1024u * 1024u)
#define REAPER_WEB_ACTION_EVENT_BIT(kind) (UINT32_C(1) << (unsigned)(kind))

/* These bits are host-issued grants; a Reaper declaration cannot grant them. */
typedef enum {
    REAPER_WEB_CAP_NAVIGATE = UINT64_C(1) << 0,
    REAPER_WEB_CAP_NETWORK = UINT64_C(1) << 1,
    REAPER_WEB_CAP_STORAGE_READ = UINT64_C(1) << 2,
    REAPER_WEB_CAP_STORAGE_WRITE = UINT64_C(1) << 3,
    REAPER_WEB_CAP_CLIPBOARD_READ = UINT64_C(1) << 4,
    REAPER_WEB_CAP_CLIPBOARD_WRITE = UINT64_C(1) << 5,
    REAPER_WEB_CAP_MEDIA_CAPTURE = UINT64_C(1) << 6,
    REAPER_WEB_CAP_DEVICE_ACCESS = UINT64_C(1) << 7,
    REAPER_WEB_CAP_AUDIO_OUTPUT = UINT64_C(1) << 8,
    REAPER_WEB_CAP_GPU_ACCESS = UINT64_C(1) << 9
} ReaperWebCapability;

#define REAPER_WEB_CAPABILITY_ALL UINT64_C(0x3ff)

/*
 * The compiler emits entries in strictly increasing handler_id order.
 * The callback is a native Reaper entry point or a verified host thunk.
 * It receives only the validated event record. External payload handles
 * remain owned and resolved by the host.
 */
typedef int (*ReaperWebActionInvoke)(void *context, const ReaperWebEvent *event);

typedef struct {
    uint32_t handler_id;
    uint32_t event_mask;
    uint16_t payload_kind;
    uint16_t reserved;
    uint64_t required_capabilities;
    ReaperWebActionInvoke invoke;
    void *context;
} ReaperWebActionEntry;

typedef struct {
    uint32_t abi_version;
    const ReaperWebActionEntry *entries;
    size_t entry_count;
} ReaperWebActionTable;

typedef enum {
    REAPER_WEB_ACTION_OK = 0,
    REAPER_WEB_ACTION_INVALID_ARGUMENT,
    REAPER_WEB_ACTION_UNSUPPORTED_ABI,
    REAPER_WEB_ACTION_TABLE_LIMIT,
    REAPER_WEB_ACTION_INVALID_ENTRY,
    REAPER_WEB_ACTION_DUPLICATE_HANDLER,
    REAPER_WEB_ACTION_INVALID_EVENT,
    REAPER_WEB_ACTION_HANDLER_NOT_FOUND,
    REAPER_WEB_ACTION_EVENT_NOT_ALLOWED,
    REAPER_WEB_ACTION_PAYLOAD_MISMATCH,
    REAPER_WEB_ACTION_CAPABILITY_DENIED,
    REAPER_WEB_ACTION_HANDLER_FAILED
} ReaperWebActionStatus;

typedef struct {
    ReaperWebActionStatus status;
    size_t entry_index;
    uint32_t handler_id;
} ReaperWebActionError;

/*
 * The table and its entries must remain immutable and alive until the runtime
 * is no longer used. Dispatch and capability updates are caller-serialized.
 */
typedef struct {
    const ReaperWebActionTable *table;
    uint64_t granted_capabilities;
    uint32_t abi_version;
} ReaperWebActionRuntime;

ReaperWebActionStatus reaper_web_action_table_validate(
    const ReaperWebActionTable *table,
    ReaperWebActionError *error_out
);

ReaperWebActionStatus reaper_web_action_runtime_init(
    ReaperWebActionRuntime *runtime,
    const ReaperWebActionTable *table,
    uint64_t granted_capabilities,
    ReaperWebActionError *error_out
);

/* Replace host-issued grants atomically from the caller's point of view. */
ReaperWebActionStatus reaper_web_action_runtime_set_capabilities(
    ReaperWebActionRuntime *runtime,
    uint64_t granted_capabilities
);

/* Dispatch only after table, payload, event and capability checks succeed. */
ReaperWebActionStatus reaper_web_action_dispatch(
    ReaperWebActionRuntime *runtime,
    const ReaperWebEvent *event,
    ReaperWebActionError *error_out
);

#ifdef __cplusplus
}
#endif

#endif
