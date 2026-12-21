#define _POSIX_C_SOURCE 200809L
#include "reaper/web_native.h"
#include "reaper/http_request.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#endif
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
typedef SOCKET WebSocket;
typedef int WebSockLen;
#define WEB_INVALID_SOCKET INVALID_SOCKET
#define web_close_socket closesocket
#define web_shutdown_both SD_BOTH
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#if defined(__linux__)
#include <sys/random.h>
#endif
typedef int WebSocket;
typedef socklen_t WebSockLen;
#define WEB_INVALID_SOCKET (-1)
#define web_close_socket close
#define web_shutdown_both SHUT_RDWR
#endif

#define WEB_SESSION_TTL_MAX UINT32_C(2592000)
#define WEB_SESSION_COOKIE "reaper_session"
#define WEB_READ_CHUNK 4096u
#define WEB_RESPONSE_HEADER_BLOCK 8192u

typedef struct WebWorkerArgs {
    struct ReaperWebNativeServer *server;
    WebSocket client;
    struct sockaddr_in peer;
} WebWorkerArgs;

struct ReaperWebNativeContext {
    char *database_path;
    int cookie_secure;
};

struct ReaperWebNativeServer {
    WebSocket listener;
    uint16_t port;
    size_t max_body_bytes;
    size_t max_response_bytes;
    unsigned int max_workers;
    unsigned int idle_timeout_seconds;
    char *database_path;
    char *bearer_token;
    char *trusted_proxy_cidr;
    uint32_t proxy_network;
    uint32_t proxy_mask;
    int has_proxy_network;
    int bind_is_loopback;
    int cookie_secure;
    int application_initialized;
#ifdef _WIN32
    volatile LONG active_workers;
#else
    unsigned int active_workers;
#endif
    const ReaperWebNativeApp *application;
    ReaperWebNativeContext context;
#ifdef _WIN32
    int winsock_started;
#endif
};

static unsigned int active_workers_load(const ReaperWebNativeServer *server) {
#ifdef _WIN32
    return (unsigned int)InterlockedCompareExchange((volatile LONG *)&server->active_workers, 0, 0);
#else
    return __atomic_load_n(&server->active_workers, __ATOMIC_RELAXED);
#endif
}

static void active_workers_increment(ReaperWebNativeServer *server) {
#ifdef _WIN32
    (void)InterlockedIncrement(&server->active_workers);
#else
    (void)__atomic_add_fetch(&server->active_workers, 1u, __ATOMIC_RELAXED);
#endif
}

static void active_workers_decrement(ReaperWebNativeServer *server) {
#ifdef _WIN32
    (void)InterlockedDecrement(&server->active_workers);
#else
    (void)__atomic_sub_fetch(&server->active_workers, 1u, __ATOMIC_RELAXED);
#endif
}

static void set_error(char *buffer, size_t capacity, const char *message) {
    if (buffer != NULL && capacity > 0u) {
        (void)snprintf(buffer, capacity, "%s", message != NULL ? message : "native web runtime error");
    }
}

static size_t bounded_string_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return 0u;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static char *copy_string(const char *value) {
    size_t length;
    char *copy;
    if (value == NULL) return NULL;
    length = strlen(value);
    if (length == SIZE_MAX) return NULL;
    copy = (char *)malloc(length + 1u);
    if (copy != NULL) memcpy(copy, value, length + 1u);
    return copy;
}

static int is_loopback_address(uint32_t address_network_order) {
    const uint32_t host = ntohl(address_network_order);
    return (host >> 24u) == 127u;
}

static int parse_ipv4_cidr(const char *text, uint32_t *network, uint32_t *mask) {
    char address_text[64];
    const char *slash;
    unsigned long prefix = 32ul;
    size_t address_length;
    struct in_addr parsed;
    uint32_t host_mask;
    if (text == NULL || network == NULL || mask == NULL) return 0;
    slash = strchr(text, '/');
    address_length = slash != NULL ? (size_t)(slash - text) : strlen(text);
    if (address_length == 0u || address_length >= sizeof(address_text)) return 0;
    memcpy(address_text, text, address_length);
    address_text[address_length] = '\0';
    if (slash != NULL) {
        char *end = NULL;
        if (slash[1] == '\0') return 0;
        errno = 0;
        prefix = strtoul(slash + 1, &end, 10);
        if (errno != 0 || end == slash + 1 || *end != '\0' || prefix > 32ul) return 0;
    }
    if (inet_pton(AF_INET, address_text, &parsed) != 1) return 0;
    {
        const uint32_t host_address = ntohl(parsed.s_addr);
        const int is_ten = (host_address >> 24u) == 10u;
        const int is_private_172 = (host_address >> 20u) == 0xac1u;
        const int is_private_192 = (host_address >> 16u) == 0xc0a8u;
        const int is_loopback = (host_address >> 24u) == 127u;
        if (!((is_ten && prefix >= 8ul) ||
              (is_private_172 && prefix >= 12ul) ||
              (is_private_192 && prefix >= 16ul) ||
              (is_loopback && prefix >= 8ul))) return 0;
    }
    host_mask = prefix == 0ul ? 0u : UINT32_MAX << (32u - (unsigned int)prefix);
    *mask = htonl(host_mask);
    *network = parsed.s_addr & *mask;
    return 1;
}

static int peer_is_trusted(const ReaperWebNativeServer *server, const struct sockaddr_in *peer) {
    if (is_loopback_address(peer->sin_addr.s_addr)) return 1;
    if (server->bind_is_loopback || !server->has_proxy_network) return 0;
    return (peer->sin_addr.s_addr & server->proxy_mask) == server->proxy_network;
}

static int secure_random_bytes(uint8_t *output, size_t length) {
    if (output == NULL || length == 0u) return 0;
#ifdef _WIN32
    while (length > 0u) {
        ULONG chunk = length > (size_t)ULONG_MAX ? ULONG_MAX : (ULONG)length;
        if (BCryptGenRandom(NULL, output, chunk, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) return 0;
        output += chunk;
        length -= (size_t)chunk;
    }
    return 1;
#elif defined(__APPLE__)
    arc4random_buf(output, length);
    return 1;
#else
#if defined(__linux__)
    while (length > 0u) {
        const ssize_t count = getrandom(output, length, 0);
        if (count > 0) {
            output += (size_t)count;
            length -= (size_t)count;
            continue;
        }
        if (count < 0 && errno == EINTR) continue;
        break;
    }
    if (length == 0u) return 1;
#endif
    {
        int descriptor = open("/dev/urandom", O_RDONLY);
        if (descriptor < 0) return 0;
        while (length > 0u) {
            const ssize_t count = read(descriptor, output, length);
            if (count > 0) {
                output += (size_t)count;
                length -= (size_t)count;
            } else if (count < 0 && errno == EINTR) {
                continue;
            } else {
                (void)close(descriptor);
                return 0;
            }
        }
        (void)close(descriptor);
    }
    return 1;
#endif
}

static void make_session_id(char output[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u]) {
    static const char hex[] = "0123456789abcdef";
    uint8_t bytes[REAPER_WEB_NATIVE_SESSION_ID_BYTES / 2u];
    size_t index;
    if (!secure_random_bytes(bytes, sizeof(bytes))) {
        output[0] = '\0';
        return;
    }
    for (index = 0u; index < sizeof(bytes); ++index) {
        output[index * 2u] = hex[(bytes[index] >> 4u) & 0x0fu];
        output[index * 2u + 1u] = hex[bytes[index] & 0x0fu];
    }
    output[REAPER_WEB_NATIVE_SESSION_ID_BYTES] = '\0';
}

static int valid_session_id(const char *value) {
    size_t index;
    if (value == NULL || bounded_string_length(value, REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u) !=
        REAPER_WEB_NATIVE_SESSION_ID_BYTES) return 0;
    for (index = 0u; index < REAPER_WEB_NATIVE_SESSION_ID_BYTES; ++index) {
        if (!((value[index] >= '0' && value[index] <= '9') ||
              (value[index] >= 'a' && value[index] <= 'f'))) return 0;
    }
    return 1;
}

static int constant_time_equal(const char *left, const char *right) {
    size_t left_length;
    size_t right_length;
    size_t index;
    unsigned int difference;
    if (left == NULL || right == NULL) return 0;
    left_length = bounded_string_length(left, 1025u);
    right_length = bounded_string_length(right, 1025u);
    difference = (unsigned int)(left_length ^ right_length);
    for (index = 0u; index < 1024u; ++index) {
        const unsigned char left_byte = index < left_length ? (unsigned char)left[index] : 0u;
        const unsigned char right_byte = index < right_length ? (unsigned char)right[index] : 0u;
        difference |= (unsigned int)(left_byte ^ right_byte);
    }
    return difference == 0u && left_length <= 1024u && right_length <= 1024u;
}

static int ascii_alphanumeric(unsigned char value) {
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9');
}

static int header_name_valid(const char *name) {
    const unsigned char *cursor = (const unsigned char *)name;
    if (name == NULL || *name == '\0') return 0;
    while (*cursor != 0u) {
        const unsigned char value = *cursor++;
        if (!(ascii_alphanumeric(value) || strchr("!#$%&'*+-.^_\x60|~", (int)value) != NULL)) return 0;
    }
    return 1;
}

static int valid_utf8(const uint8_t *bytes, size_t length) {
    size_t index = 0u;
    if (bytes == NULL && length != 0u) return 0;
    while (index < length) {
        const uint8_t first = bytes[index++];
        if (first <= 0x7fu) continue;
        if (first >= 0xc2u && first <= 0xdfu) {
            if (index >= length || (bytes[index] & 0xc0u) != 0x80u) return 0;
            ++index;
            continue;
        }
        if (first >= 0xe0u && first <= 0xefu) {
            uint8_t second;
            uint8_t third;
            if (index + 1u >= length) return 0;
            second = bytes[index];
            third = bytes[index + 1u];
            if ((third & 0xc0u) != 0x80u ||
                (first == 0xe0u ? (second < 0xa0u || second > 0xbfu) :
                 first == 0xedu ? (second < 0x80u || second > 0x9fu) :
                 (second & 0xc0u) != 0x80u)) return 0;
            index += 2u;
            continue;
        }
        if (first >= 0xf0u && first <= 0xf4u) {
            uint8_t second;
            if (index + 2u >= length) return 0;
            second = bytes[index];
            if ((bytes[index + 1u] & 0xc0u) != 0x80u ||
                (bytes[index + 2u] & 0xc0u) != 0x80u ||
                (first == 0xf0u ? (second < 0x90u || second > 0xbfu) :
                 first == 0xf4u ? (second < 0x80u || second > 0x8fu) :
                 (second & 0xc0u) != 0x80u)) return 0;
            index += 3u;
            continue;
        }
        return 0;
    }
    return 1;
}

static int header_value_valid(const char *value) {
    const unsigned char *cursor = (const unsigned char *)value;
    if (value == NULL) return 0;
    while (*cursor != 0u) {
        const unsigned char character = *cursor++;
        if (character == '\r' || character == '\n' || character == 0x7fu ||
            (character < 0x20u && character != '\t')) return 0;
    }
    return 1;
}

uint32_t reaper_web_native_abi_version(void) {
    return REAPER_WEB_NATIVE_ABI_VERSION;
}

const char *reaper_web_native_version(void) {
    return "1.0.0-native";
}

void reaper_web_native_response_reset(
    ReaperWebNativeResponse *response,
    uint8_t *body_buffer,
    size_t body_capacity
) {
    if (response == NULL) return;
    memset(response, 0, sizeof(*response));
    response->status = 200;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "text/plain; charset=utf-8");
    response->body = body_buffer;
    response->body_capacity = body_capacity;
}

int reaper_web_native_response_write(
    ReaperWebNativeResponse *response,
    const void *bytes,
    size_t length
) {
    if (response == NULL || (length > 0u && bytes == NULL) ||
        (length > 0u && response->body == NULL) ||
        response->body_length > response->body_capacity ||
        length > response->body_capacity - response->body_length) return 0;
    if (length > 0u) memcpy(response->body + response->body_length, bytes, length);
    response->body_length += length;
    return 1;
}

int reaper_web_native_response_add_header(
    ReaperWebNativeResponse *response,
    const char *name,
    const char *value
) {
    size_t name_length;
    size_t value_length;
    size_t index;
    ReaperWebNativeHeader *header;
    if (response == NULL || name == NULL || value == NULL) return 0;
    name_length = bounded_string_length(name, REAPER_WEB_NATIVE_MAX_HEADER_NAME + 1u);
    value_length = bounded_string_length(value, REAPER_WEB_NATIVE_MAX_HEADER_VALUE + 1u);
    if (name_length == 0u || name_length > REAPER_WEB_NATIVE_MAX_HEADER_NAME ||
        value_length > REAPER_WEB_NATIVE_MAX_HEADER_VALUE ||
        response->header_count >= REAPER_WEB_NATIVE_MAX_HEADERS ||
        !header_name_valid(name) || !header_value_valid(value)) return 0;
    if (strcasecmp(name, "Content-Length") == 0 || strcasecmp(name, "Connection") == 0 ||
        strcasecmp(name, "Transfer-Encoding") == 0 || strcasecmp(name, "Content-Type") == 0) return 0;
    for (index = 0u; index < response->header_count; ++index) {
        if (strcasecmp(response->headers[index].name, name) == 0 &&
            strcasecmp(name, "Set-Cookie") != 0) return 0;
    }
    header = &response->headers[response->header_count++];
    memcpy(header->name, name, name_length + 1u);
    memcpy(header->value, value, value_length + 1u);
    return 1;
}
