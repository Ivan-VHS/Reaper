#ifndef REAPER_PROVIDER_TRANSPORT_H
#define REAPER_PROVIDER_TRANSPORT_H

#include "reaper/polyglot.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PROVIDER_TRANSPORT_ABI_VERSION UINT32_C(1)
#define REAPER_PROVIDER_TRANSPORT_MAX_FRAME_BYTES REAPER_POLYGLOT_MAX_PAYLOAD_BYTES

typedef enum {
    REAPER_PROVIDER_TRANSPORT_OK = 0,
    REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT = 1,
    REAPER_PROVIDER_TRANSPORT_ABI_MISMATCH = 2,
    REAPER_PROVIDER_TRANSPORT_FRAME_LIMIT = 3,
    REAPER_PROVIDER_TRANSPORT_TIMEOUT = 4,
    REAPER_PROVIDER_TRANSPORT_CANCELLED = 5,
    REAPER_PROVIDER_TRANSPORT_IO_FAILURE = 6
} ReaperProviderTransportStatus;

typedef enum {
    REAPER_PROVIDER_IO_READY = 0,
    REAPER_PROVIDER_IO_WOULD_BLOCK = 1,
    REAPER_PROVIDER_IO_CLOSED = 2,
    REAPER_PROVIDER_IO_FAILED = 3
} ReaperProviderIoStatus;

typedef enum {
    REAPER_PROVIDER_WAIT_READY = 0,
    REAPER_PROVIDER_WAIT_CANCELLED = 1,
    REAPER_PROVIDER_WAIT_TIMEOUT = 2,
    REAPER_PROVIDER_WAIT_FAILED = 3
} ReaperProviderWaitStatus;

#define REAPER_PROVIDER_IO_READABLE (UINT32_C(1) << 0)
#define REAPER_PROVIDER_IO_WRITABLE (UINT32_C(1) << 1)

typedef ReaperProviderIoStatus (*ReaperProviderWriteFn)(
    void *context, const void *bytes, size_t byte_count, size_t *written
);
typedef ReaperProviderIoStatus (*ReaperProviderReadFn)(
    void *context, void *bytes, size_t byte_capacity, size_t *read_bytes
);
typedef ReaperProviderWaitStatus (*ReaperProviderWaitFn)(
    void *context, uint32_t events, uint64_t deadline_monotonic_ns
);
typedef uint64_t (*ReaperProviderMonotonicNowFn)(void *context);
typedef int (*ReaperProviderCancelledFn)(void *context);
typedef void (*ReaperProviderCancelFn)(void *context);

/*
 * The OS host owns process creation, pipe/socket handles and resource limits.
 * read/write must be non-blocking. wait_ready must return on readiness,
 * cancellation or at/before the supplied monotonic deadline.
 */
typedef struct ReaperProviderChannelV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    ReaperProviderWriteFn write_nonblocking;
    ReaperProviderReadFn read_nonblocking;
    ReaperProviderWaitFn wait_ready;
    ReaperProviderMonotonicNowFn monotonic_now_ns;
    ReaperProviderCancelledFn is_cancelled;
    ReaperProviderCancelFn cancel;
} ReaperProviderChannelV1;

/*
 * Each frame is a four-byte unsigned big-endian length followed by exactly
 * that many UTF-8 JSON bytes. Request and response payloads are JSON objects.
 * The caller supplies all buffers; the transport performs no heap allocation.
 */
ReaperProviderTransportStatus reaper_provider_transport_exchange_v1(
    const ReaperProviderChannelV1 *channel,
    uint64_t deadline_monotonic_ns,
    const void *request_json,
    size_t request_bytes,
    void *response_json,
    size_t response_capacity,
    size_t max_frame_bytes,
    size_t *response_bytes
);

/* Drop-in ReaperPolyglotDispatchV1 callback for a supervised local provider. */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    const ReaperProviderChannelV1 *channel;
    uint32_t max_frame_bytes;
} ReaperPolyglotProviderContextV1;

int reaper_polyglot_provider_dispatch_v1(
    void *context,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
);

const char *reaper_provider_transport_status_name(
    ReaperProviderTransportStatus status
);

#ifdef __cplusplus
}
#endif

#endif
