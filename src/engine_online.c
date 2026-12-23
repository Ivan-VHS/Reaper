#include "reaper/engine_online.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ReaperSystemStatus online_error(
    ReaperSystemError *error,
    ReaperSystemStatus status,
    ReaperSystemOperation operation,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->operation = operation;
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
    }
    return status;
}

static ReaperSystemStatus online_runtime_validate(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperSystemError *error
) {
    ReaperSystemStatus status;

    if (runtime == NULL || runtime->abi_version != REAPER_ENGINE_ONLINE_ABI_VERSION ||
        runtime->struct_size != (uint32_t)sizeof(*runtime) ||
        runtime->initialized != 1U || runtime->system_host == NULL) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_OP_INVALID, "online runtime is not initialized");
    }
    status = reaper_system_host_validate(runtime->system_host, error);
    return status;
}

static int online_host_handle_valid(const ReaperEngineOnlineHostHandle *handle) {
    return handle != NULL &&
        handle->abi_version == REAPER_ENGINE_ONLINE_ABI_VERSION &&
        handle->struct_size == (uint32_t)sizeof(*handle) &&
        handle->value != 0U;
}

static ReaperSystemStatus online_shutdown_handle(
    const ReaperEngineOnlineRuntime *runtime,
    uint64_t handle,
    ReaperEngineOnlineHandleKind kind,
    ReaperSystemError *error
) {
    ReaperEngineOnlineHandleRequest request;
    size_t output_size = 0U;

    memset(&request, 0, sizeof(request));
    request.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.handle = handle;
    request.handle_kind = (uint32_t)kind;
    return reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_SHUTDOWN,
                                &request, sizeof(request), NULL, 0U,
                                &output_size, error);
}

ReaperSystemStatus reaper_engine_online_endpoint_validate(
    const ReaperEngineOnlineEndpoint *endpoint,
    ReaperSystemError *error
) {
    const char *terminator;
    size_t host_length;
    size_t index;

    if (endpoint == NULL ||
        endpoint->abi_version != REAPER_ENGINE_ONLINE_ABI_VERSION ||
        endpoint->struct_size != (uint32_t)sizeof(*endpoint)) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RESOLVE, "endpoint ABI or size is invalid");
    }
    terminator = (const char *)memchr(endpoint->host, '\0', sizeof(endpoint->host));
    if (terminator == NULL) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RESOLVE, "endpoint host is not terminated");
    }
    host_length = (size_t)(terminator - endpoint->host);
    if (host_length == 0U || host_length > REAPER_ENGINE_ONLINE_MAX_HOST_BYTES) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RESOLVE, "endpoint host length is invalid");
    }
    for (index = 0U; index < host_length; ++index) {
        unsigned char character = (unsigned char)endpoint->host[index];
        if (character < 33U || character > 126U ||
            character == (unsigned char)'/' ||
            character == (unsigned char)'\\' ||
            character == (unsigned char)'@' ||
            character == (unsigned char)'?' ||
            character == (unsigned char)'#') {
            return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                                REAPER_SYSTEM_NET_RESOLVE, "endpoint host contains invalid characters");
        }
    }
    if (endpoint->port == 0U ||
        endpoint->protocol < (uint32_t)REAPER_ENGINE_ONLINE_PROTOCOL_TCP ||
        endpoint->protocol > (uint32_t)REAPER_ENGINE_ONLINE_PROTOCOL_QUIC ||
        endpoint->secure_transport != 1U ||
        endpoint->timeout_ms == 0U || endpoint->timeout_ms > 30000U ||
        endpoint->max_packet_bytes == 0U ||
        endpoint->max_packet_bytes > REAPER_ENGINE_ONLINE_MAX_PACKET_BYTES) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RESOLVE, "endpoint transport policy is outside bounds");
    }
    return online_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_NET_RESOLVE, "ok");
}

ReaperSystemStatus reaper_engine_online_runtime_init(
    ReaperEngineOnlineRuntime *runtime,
    const ReaperSystemHost *system_host,
    uint32_t max_packet_bytes,
    ReaperSystemError *error
) {
    ReaperSystemStatus status;
    uint64_t required = REAPER_SYSTEM_CAP_NETWORK | REAPER_SYSTEM_CAP_CRYPTO;

    if (runtime == NULL || system_host == NULL ||
        max_packet_bytes == 0U ||
        max_packet_bytes > REAPER_ENGINE_ONLINE_MAX_PACKET_BYTES) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_OP_INVALID, "online runtime arguments are invalid");
    }
    status = reaper_system_host_validate(system_host, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if ((system_host->granted_capabilities & required) != required) {
        return online_error(error, REAPER_SYSTEM_ACCESS_DENIED,
                            REAPER_SYSTEM_OP_INVALID, "NETWORK and CRYPTO capabilities are required");
    }

    memset(runtime, 0, sizeof(*runtime));
    runtime->abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    runtime->struct_size = (uint32_t)sizeof(*runtime);
    runtime->system_host = system_host;
    runtime->max_packet_bytes = max_packet_bytes;
    runtime->initialized = 1U;
    return online_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_OP_INVALID, "ok");
}

ReaperSystemStatus reaper_engine_online_session_open(
    const ReaperEngineOnlineRuntime *runtime,
    const ReaperEngineOnlineEndpoint *endpoint,
    ReaperEngineOnlineSession *session,
    ReaperSystemError *error
) {
    ReaperSystemStatus status;
    ReaperEngineOnlineHostHandle resolved;
    ReaperEngineOnlineHostHandle socket;
    ReaperEngineOnlineHostHandle connected;
    ReaperEngineOnlineSocketOpenRequest socket_request;
    ReaperEngineOnlineConnectRequest connect_request;
    size_t output_size = 0U;

    status = online_runtime_validate(runtime, error);
    if (status != REAPER_SYSTEM_OK) return status;
    status = reaper_engine_online_endpoint_validate(endpoint, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (session == NULL || endpoint->max_packet_bytes > runtime->max_packet_bytes) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_CONNECT, "session output or endpoint packet limit is invalid");
    }

    memset(session, 0, sizeof(*session));
    memset(&resolved, 0, sizeof(resolved));
    status = reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_RESOLVE,
                                  endpoint, sizeof(*endpoint), &resolved, sizeof(resolved),
                                  &output_size, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (output_size != sizeof(resolved) || !online_host_handle_valid(&resolved)) {
        return online_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION,
                            REAPER_SYSTEM_NET_RESOLVE, "host returned an invalid resolved-address handle");
    }

    memset(&socket_request, 0, sizeof(socket_request));
    socket_request.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    socket_request.struct_size = (uint32_t)sizeof(socket_request);
    socket_request.protocol = endpoint->protocol;
    socket_request.secure_transport = endpoint->secure_transport;
    socket_request.max_packet_bytes = endpoint->max_packet_bytes;
    memset(&socket, 0, sizeof(socket));
    output_size = 0U;
    status = reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_SOCKET_OPEN,
                                  &socket_request, sizeof(socket_request),
                                  &socket, sizeof(socket), &output_size, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (output_size != sizeof(socket) || !online_host_handle_valid(&socket)) {
        return online_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION,
                            REAPER_SYSTEM_NET_SOCKET_OPEN, "host returned an invalid socket handle");
    }

    memset(&connect_request, 0, sizeof(connect_request));
    connect_request.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    connect_request.struct_size = (uint32_t)sizeof(connect_request);
    connect_request.address_handle = resolved.value;
    connect_request.socket_handle = socket.value;
    connect_request.protocol = endpoint->protocol;
    connect_request.secure_transport = endpoint->secure_transport;
    connect_request.timeout_ms = endpoint->timeout_ms;
    memset(&connected, 0, sizeof(connected));
    output_size = 0U;
    status = reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_CONNECT,
                                  &connect_request, sizeof(connect_request),
                                  &connected, sizeof(connected), &output_size, error);
    if (status != REAPER_SYSTEM_OK) {
        ReaperSystemError ignored_error;
        (void)online_shutdown_handle(runtime, socket.value,
                                     REAPER_ENGINE_ONLINE_HANDLE_SOCKET, &ignored_error);
        return status;
    }
    if (output_size != sizeof(connected) || !online_host_handle_valid(&connected)) {
        ReaperSystemError ignored_error;
        (void)online_shutdown_handle(runtime, socket.value,
                                     REAPER_ENGINE_ONLINE_HANDLE_SOCKET, &ignored_error);
        return online_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION,
                            REAPER_SYSTEM_NET_CONNECT, "host returned an invalid secure-session handle");
    }

    session->handle = connected.value;
    session->next_send_sequence = 1U;
    session->last_receive_sequence = 0U;
    session->max_packet_bytes = endpoint->max_packet_bytes;
    session->timeout_ms = endpoint->timeout_ms;
    session->protocol = endpoint->protocol;
    session->secure_transport = endpoint->secure_transport;
    session->active = 1U;
    return online_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_NET_CONNECT, "online session established");
}

ReaperSystemStatus reaper_engine_online_send(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    const void *payload,
    size_t payload_size,
    ReaperSystemError *error
) {
    ReaperSystemStatus status;
    ReaperEngineOnlineSendRequest request;
    unsigned char *buffer;
    size_t request_size;
    size_t output_size = 0U;

    status = online_runtime_validate(runtime, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (session == NULL || session->active != 1U || session->handle == 0U ||
        session->secure_transport != 1U || payload == NULL || payload_size == 0U ||
        payload_size > session->max_packet_bytes ||
        payload_size > runtime->max_packet_bytes ||
        session->next_send_sequence == 0U || session->next_send_sequence == UINT64_MAX) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_SEND, "send request is invalid or exceeds session limits");
    }
    if (payload_size > REAPER_SYSTEM_MAX_IO_BYTES - sizeof(request)) {
        return online_error(error, REAPER_SYSTEM_IO_LIMIT,
                            REAPER_SYSTEM_NET_SEND, "send frame exceeds System Runtime limit");
    }
    request_size = sizeof(request) + payload_size;
    buffer = (unsigned char *)malloc(request_size);
    if (buffer == NULL) {
        return online_error(error, REAPER_SYSTEM_HOST_FAILURE,
                            REAPER_SYSTEM_NET_SEND, "unable to allocate bounded send frame");
    }

    memset(&request, 0, sizeof(request));
    request.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.handle = session->handle;
    request.sequence = session->next_send_sequence;
    request.payload_size = (uint32_t)payload_size;
    (void)memcpy(buffer, &request, sizeof(request));
    (void)memcpy(buffer + sizeof(request), payload, payload_size);
    status = reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_SEND,
                                  buffer, request_size, NULL, 0U, &output_size, error);
    free(buffer);
    if (status == REAPER_SYSTEM_OK) session->next_send_sequence += 1U;
    return status;
}

ReaperSystemStatus reaper_engine_online_receive(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    void *payload_output,
    size_t output_capacity,
    size_t *payload_size,
    uint64_t *sequence,
    ReaperSystemError *error
) {
    ReaperSystemStatus status;
    ReaperEngineOnlineReceiveRequest request;
    ReaperEngineOnlineFrameHeader frame;
    unsigned char *buffer;
    size_t frame_capacity;
    size_t output_size = 0U;

    if (payload_size == NULL || sequence == NULL) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RECEIVE, "receive size and sequence outputs are required");
    }
    *payload_size = 0U;
    *sequence = 0U;

    status = online_runtime_validate(runtime, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (session == NULL || session->active != 1U || session->handle == 0U ||
        session->secure_transport != 1U ||
        (output_capacity > 0U && payload_output == NULL) ||
        output_capacity > session->max_packet_bytes ||
        output_capacity > runtime->max_packet_bytes ||
        output_capacity > REAPER_SYSTEM_MAX_IO_BYTES - sizeof(frame)) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_RECEIVE, "receive request is invalid or exceeds session limits");
    }

    frame_capacity = sizeof(frame) + output_capacity;
    buffer = (unsigned char *)malloc(frame_capacity);
    if (buffer == NULL) {
        return online_error(error, REAPER_SYSTEM_HOST_FAILURE,
                            REAPER_SYSTEM_NET_RECEIVE, "unable to allocate bounded receive frame");
    }

    memset(&request, 0, sizeof(request));
    request.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.handle = session->handle;
    request.after_sequence = session->last_receive_sequence;
    request.max_frame_bytes = (uint32_t)frame_capacity;
    request.timeout_ms = session->timeout_ms;
    status = reaper_system_invoke(runtime->system_host, REAPER_SYSTEM_NET_RECEIVE,
                                  &request, sizeof(request), buffer, frame_capacity,
                                  &output_size, error);
    if (status != REAPER_SYSTEM_OK) {
        free(buffer);
        return status;
    }
    if (output_size == 0U) {
        free(buffer);
        return online_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_NET_RECEIVE, "no frame available");
    }
    if (output_size < sizeof(frame)) {
        free(buffer);
        return online_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION,
                            REAPER_SYSTEM_NET_RECEIVE, "host returned a truncated online frame");
    }

    (void)memcpy(&frame, buffer, sizeof(frame));
    if (frame.abi_version != REAPER_ENGINE_ONLINE_ABI_VERSION ||
        frame.struct_size != (uint32_t)sizeof(frame) ||
        frame.sequence <= session->last_receive_sequence ||
        frame.payload_size == 0U ||
        frame.payload_size > session->max_packet_bytes ||
        (size_t)frame.payload_size > output_capacity ||
        output_size != sizeof(frame) + (size_t)frame.payload_size) {
        free(buffer);
        return online_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION,
                            REAPER_SYSTEM_NET_RECEIVE, "host returned an invalid, replayed or oversized frame");
    }

    (void)memcpy(payload_output, buffer + sizeof(frame), (size_t)frame.payload_size);
    *payload_size = (size_t)frame.payload_size;
    *sequence = frame.sequence;
    session->last_receive_sequence = frame.sequence;
    free(buffer);
    return online_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_NET_RECEIVE, "frame accepted");
}

ReaperSystemStatus reaper_engine_online_session_close(
    const ReaperEngineOnlineRuntime *runtime,
    ReaperEngineOnlineSession *session,
    ReaperSystemError *error
) {
    ReaperSystemStatus status = online_runtime_validate(runtime, error);
    if (status != REAPER_SYSTEM_OK) return status;
    if (session == NULL || session->active != 1U || session->handle == 0U) {
        return online_error(error, REAPER_SYSTEM_INVALID_ARGUMENT,
                            REAPER_SYSTEM_NET_SHUTDOWN, "online session is not active");
    }
    status = online_shutdown_handle(runtime, session->handle,
                                    REAPER_ENGINE_ONLINE_HANDLE_SESSION, error);
    if (status == REAPER_SYSTEM_OK) memset(session, 0, sizeof(*session));
    return status;
}
