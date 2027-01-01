#include "reaper/provider_transport.h"

#if !defined(_WIN32)
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define POSIX_RESPONSE_HEADER_BYTES 168U

static uint32_t read_u32_be(const uint8_t *in) {
    return ((uint32_t)in[0] << 24) | ((uint32_t)in[1] << 16) |
           ((uint32_t)in[2] << 8) | (uint32_t)in[3];
}

uint64_t reaper_provider_posix_monotonic_now_ns(void *host_context) {
    struct timespec now;
    (void)host_context;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 || now.tv_sec < 0 || now.tv_nsec < 0)
        return 0U;
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

static ReaperProviderStatus wait_ready(int socket_fd, short events, uint64_t deadline_ns) {
    for (;;) {
        const uint64_t now_ns = reaper_provider_posix_monotonic_now_ns(NULL);
        uint64_t remaining_ns, timeout_ms;
        struct pollfd descriptor;
        int poll_result;
        if (now_ns == 0U || now_ns >= deadline_ns) return REAPER_PROVIDER_TIMEOUT;
        remaining_ns = deadline_ns - now_ns;
        timeout_ms = (remaining_ns + UINT64_C(999999)) / UINT64_C(1000000);
        if (timeout_ms > (uint64_t)INT_MAX) timeout_ms = (uint64_t)INT_MAX;
        descriptor.fd = socket_fd;
        descriptor.events = events;
        descriptor.revents = 0;
        poll_result = poll(&descriptor, 1U, (int)timeout_ms);
        if (poll_result == 0) return REAPER_PROVIDER_TIMEOUT;
        if (poll_result < 0) {
            if (errno == EINTR) continue;
            return REAPER_PROVIDER_TRANSPORT_FAILURE;
        }
        if ((descriptor.revents & (POLLERR | POLLNVAL)) != 0)
            return REAPER_PROVIDER_TRANSPORT_FAILURE;
        if ((descriptor.revents & events) != 0) return REAPER_PROVIDER_OK;
        if ((descriptor.revents & POLLHUP) != 0) return REAPER_PROVIDER_TRANSPORT_FAILURE;
    }
}

static ReaperProviderStatus write_exact(int socket_fd, const uint8_t *bytes,
                                        uint32_t size, uint64_t deadline_ns) {
    uint32_t offset = 0U;
#if defined(MSG_NOSIGNAL)
    const int send_flags = MSG_DONTWAIT | MSG_NOSIGNAL;
#else
    const int send_flags = MSG_DONTWAIT;
#if defined(SO_NOSIGPIPE)
    {
        const int enabled = 1;
        if (setsockopt(socket_fd, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof enabled) != 0)
            return REAPER_PROVIDER_TRANSPORT_FAILURE;
    }
#endif
#endif
    while (offset < size) {
        ReaperProviderStatus status = wait_ready(socket_fd, POLLOUT, deadline_ns);
        ssize_t count;
        if (status != REAPER_PROVIDER_OK) return status;
        count = send(socket_fd, bytes + offset, (size_t)(size - offset), send_flags);
        if (count > 0) {
            offset += (uint32_t)count;
            continue;
        }
        if (count < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
            continue;
        return REAPER_PROVIDER_TRANSPORT_FAILURE;
    }
    return REAPER_PROVIDER_OK;
}

static ReaperProviderStatus read_exact(int socket_fd, uint8_t *bytes,
                                       uint32_t size, uint64_t deadline_ns) {
    uint32_t offset = 0U;
    while (offset < size) {
        ReaperProviderStatus status = wait_ready(socket_fd, POLLIN, deadline_ns);
        ssize_t count;
        if (status != REAPER_PROVIDER_OK) return status;
        count = recv(socket_fd, bytes + offset, (size_t)(size - offset), MSG_DONTWAIT);
        if (count > 0) {
            offset += (uint32_t)count;
            continue;
        }
        if (count < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
            continue;
        return REAPER_PROVIDER_TRANSPORT_FAILURE;
    }
    return REAPER_PROVIDER_OK;
}

ReaperProviderStatus reaper_provider_posix_stream_exchange_v1(
    const uint8_t *request_frame, uint32_t request_frame_size,
    uint8_t *response_frame, uint32_t response_frame_capacity,
    uint32_t *response_frame_size, uint64_t deadline_ns,
    void *host_context) {
    const ReaperProviderPosixStreamV1 *channel =
        (const ReaperProviderPosixStreamV1 *)host_context;
    ReaperProviderStatus status;
    uint32_t payload_size;
    if (channel == NULL || channel->socket_fd < 0 || request_frame == NULL ||
        request_frame_size < REAPER_PROVIDER_REQUEST_HEADER_BYTES ||
        response_frame == NULL || response_frame_size == NULL ||
        response_frame_capacity < POSIX_RESPONSE_HEADER_BYTES)
        return REAPER_PROVIDER_INVALID_ARGUMENT;

    *response_frame_size = 0U;
    status = write_exact(channel->socket_fd, request_frame, request_frame_size, deadline_ns);
    if (status != REAPER_PROVIDER_OK) return status;
    status = read_exact(channel->socket_fd, response_frame,
                        POSIX_RESPONSE_HEADER_BYTES, deadline_ns);
    if (status != REAPER_PROVIDER_OK) return status;
    if (memcmp(response_frame, "RPRS", 4U) != 0 ||
        response_frame[4U] != 0U || response_frame[5U] != 1U)
        return REAPER_PROVIDER_PROTOCOL_FAILURE;
    payload_size = read_u32_be(response_frame + 16U);
    if (payload_size > response_frame_capacity - POSIX_RESPONSE_HEADER_BYTES)
        return REAPER_PROVIDER_RESOURCE_LIMIT;
    status = read_exact(channel->socket_fd,
                        response_frame + POSIX_RESPONSE_HEADER_BYTES,
                        payload_size, deadline_ns);
    if (status != REAPER_PROVIDER_OK) return status;
    *response_frame_size = POSIX_RESPONSE_HEADER_BYTES + payload_size;
    return REAPER_PROVIDER_OK;
}
#endif
