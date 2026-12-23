#ifndef REAPER_ENGINE_ONLINE_H
#define REAPER_ENGINE_ONLINE_H

#include <stddef.h>
#include <stdint.h>

#include "reaper/system.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_ENGINE_ONLINE_ABI_VERSION 1U
#define REAPER_ENGINE_ONLINE_MAX_HOST_BYTES 255U
#define REAPER_ENGINE_ONLINE_MAX_PACKET_BYTES (REAPER_SYSTEM_MAX_IO_BYTES - 64U)

typedef enum {
    REAPER_ENGINE_ONLINE_PROTOCOL_TCP = 1U,
    REAPER_ENGINE_ONLINE_PROTOCOL_UDP = 2U,
    REAPER_ENGINE_ONLINE_PROTOCOL_WEBSOCKET = 3U,
    REAPER_ENGINE_ONLINE_PROTOCOL_QUIC = 4U
} ReaperEngineOnlineProtocol;

typedef enum {
    REAPER_ENGINE_ONLINE_HANDLE_SOCKET = 1U,
    REAPER_ENGINE_ONLINE_HANDLE_SESSION = 2U
} ReaperEngineOnlineHandleKind;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    char host[REAPER_ENGINE_ONLINE_MAX_HOST_BYTES + 1U];
    uint16_t port;
    uint16_t reserved0;
    uint32_t protocol;
    uint32_t secure_transport;
    uint32_t timeout_ms;
    uint32_t max_packet_bytes;
} ReaperEngineOnlineEndpoint;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t value;
} ReaperEngineOnlineHostHandle;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t protocol;
    uint32_t secure_transport;
    uint32_t max_packet_bytes;
    uint32_t reserved;
} ReaperEngineOnlineSocketOpenRequest;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t address_handle;
    uint64_t socket_handle;
    uint32_t protocol;
    uint32_t secure_transport;
    uint32_t timeout_ms;
    uint32_t reserved;
} ReaperEngineOnlineConnectRequest;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t handle;
    uint32_t handle_kind;
    uint32_t reserved;
} ReaperEngineOnlineHandleRequest;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t handle;
    uint64_t sequence;
    uint32_t payload_size;
    uint32_t reserved;
} ReaperEngineOnlineSendRequest;

/* net.send receives this header immediately followed by payload_size bytes. */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t handle;
    uint64_t after_sequence;
    uint32_t max_frame_bytes;
    uint32_t timeout_ms;
} ReaperEngineOnlineReceiveRequest;

/* net.receive writes this header immediately followed by payload_size bytes. */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t sequence;
    uint32_t payload_size;
    uint32_t flags;
} ReaperEngineOnlineFrameHeader;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    const ReaperSystemHost *system_host;
    uint32_t max_packet_bytes;
    uint32_t initialized;
} ReaperEngineOnlineRuntime;

typedef struct {
    uint64_t handle;
    uint64_t next_send_sequence;
    uint64_t last_receive_sequence;
    uint32_t max_packet_bytes;
    uint32_t timeout_ms;
    uint32_t protocol;
    uint32_t secure_transport;
    uint32_t active;
    uint32_t reserved;
} ReaperEngineOnlineSession;

/*
 * The host adapter must enforce DNS/endpoint policy and complete an
 * authenticated TLS 1.3, DTLS 1.3 or QUIC handshake during net.connect. This C17
 * bridge never implements cryptography or stores credentials itself.
 */
ReaperSystemStatus reaper_engine_online_runtime_init(
    ReaperEngineOnlineRuntime *runtime,
    const ReaperSystemHost *system_host,
    uint32_t max_packet_bytes,
    ReaperSystemError *error
);

ReaperSystemStatus reaper_engine_online_endpoint_validate(
    const ReaperEngineOnlineEndpoint *endpoint,
    ReaperSystemError *error
);

ReaperSystemStatus reaper_engine_online_session_open(
    const ReaperEngineOnlineRuntime *runtime,
    const ReaperEngineOnlineEndpoint *endpoint,
    ReaperEngineOnlineSession *session,
    ReaperSystemError *error
);

ReaperSystemStatus reaper_engine_online_send(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    const void *payload,
    size_t payload_size,
    ReaperSystemError *error
);

/*
 * output_capacity is payload capacity. The bridge allocates the bounded
 * frame header separately and returns payload bytes without the header.
 * A successful call with *payload_size == 0 means no frame was available.
 */
ReaperSystemStatus reaper_engine_online_receive(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    void *payload_output,
    size_t output_capacity,
    size_t *payload_size,
    uint64_t *sequence,
    ReaperSystemError *error
);

ReaperSystemStatus reaper_engine_online_session_close(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    ReaperSystemError *error
);

#ifdef __cplusplus
}
#endif

#endif
