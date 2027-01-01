#ifndef REAPER_WEB_NATIVE_H
#define REAPER_WEB_NATIVE_H

#include <stddef.h>
#include <stdint.h>

#include "reaper/database.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WEB_NATIVE_ABI_VERSION UINT32_C(1)
#define REAPER_WEB_NATIVE_SESSION_ID_BYTES 64u
#define REAPER_WEB_NATIVE_MAX_HEADERS 32u
#define REAPER_WEB_NATIVE_MAX_ROUTE_PARAMS 8u
#define REAPER_WEB_NATIVE_MAX_PATH 2048u
#define REAPER_WEB_NATIVE_MAX_QUERY 2048u
#define REAPER_WEB_NATIVE_MAX_HEADER_NAME 64u
#define REAPER_WEB_NATIVE_MAX_HEADER_VALUE 1024u
#define REAPER_WEB_NATIVE_MAX_COOKIE 2048u
#define REAPER_WEB_NATIVE_DEFAULT_BODY_BYTES (1024u * 1024u)
#define REAPER_WEB_NATIVE_DEFAULT_RESPONSE_BYTES (4u * 1024u * 1024u)
#define REAPER_WEB_NATIVE_DEFAULT_WORKERS 8u

typedef struct ReaperWebNativeContext ReaperWebNativeContext;
typedef struct ReaperWebNativeServer ReaperWebNativeServer;

typedef enum ReaperWebNativeStatus {
    REAPER_WEB_NATIVE_OK = 0,
    REAPER_WEB_NATIVE_INVALID_ARGUMENT = 1,
    REAPER_WEB_NATIVE_OUT_OF_MEMORY = 2,
    REAPER_WEB_NATIVE_IO_ERROR = 3,
    REAPER_WEB_NATIVE_PROTOCOL_ERROR = 4,
    REAPER_WEB_NATIVE_LIMIT_ERROR = 5,
    REAPER_WEB_NATIVE_DATABASE_ERROR = 6,
    REAPER_WEB_NATIVE_AUTH_ERROR = 7,
    REAPER_WEB_NATIVE_ROUTE_NOT_FOUND = 8,
    REAPER_WEB_NATIVE_INTERNAL_ERROR = 9,
    REAPER_WEB_NATIVE_NOT_FOUND = 10
} ReaperWebNativeStatus;

typedef struct ReaperWebNativeHeader {
    char name[REAPER_WEB_NATIVE_MAX_HEADER_NAME + 1u];
    char value[REAPER_WEB_NATIVE_MAX_HEADER_VALUE + 1u];
} ReaperWebNativeHeader;

typedef struct ReaperWebNativePathParam {
    char name[64];
    char value[256];
} ReaperWebNativePathParam;

typedef struct ReaperWebNativeRequest {
    char method[17];
    char target[REAPER_WEB_NATIVE_MAX_PATH + REAPER_WEB_NATIVE_MAX_QUERY + 1u];
    char path[REAPER_WEB_NATIVE_MAX_PATH + 1u];
    char query[REAPER_WEB_NATIVE_MAX_QUERY + 1u];
    char remote_address[48];
    char session_id[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u];
    int session_loaded; /* Set only after a successful lookup in the persistent session table. */
    ReaperWebNativeHeader headers[REAPER_WEB_NATIVE_MAX_HEADERS];
    size_t header_count;
    ReaperWebNativePathParam params[REAPER_WEB_NATIVE_MAX_ROUTE_PARAMS];
    size_t param_count;
    const uint8_t *body;
    size_t body_length;
} ReaperWebNativeRequest;

typedef struct ReaperWebNativeResponse {
    int status;
    char content_type[128];
    ReaperWebNativeHeader headers[REAPER_WEB_NATIVE_MAX_HEADERS];
    size_t header_count;
    uint8_t *body;
    size_t body_length;
    size_t body_capacity;
} ReaperWebNativeResponse;

typedef int (*ReaperWebNativeHandler)(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    void *application_data,
    char *error_message,
    size_t error_capacity
);

typedef struct ReaperWebNativeRoute {
    const char *method;
    const char *path_pattern;
    ReaperWebNativeHandler handler;
    uint32_t flags;
    size_t max_body_bytes;
} ReaperWebNativeRoute;

enum {
    REAPER_WEB_NATIVE_ROUTE_BEARER = UINT32_C(1) << 0,
    REAPER_WEB_NATIVE_ROUTE_NO_STORE = UINT32_C(1) << 1
};

typedef struct ReaperWebNativeApp {
    uint32_t abi_version;
    const char *name;
    const ReaperWebNativeRoute *routes;
    size_t route_count;
    int (*initialize)(ReaperWebNativeContext *context, void *application_data,
                      char *error_message, size_t error_capacity);
    void (*shutdown)(ReaperWebNativeContext *context, void *application_data);
    void *application_data;
} ReaperWebNativeApp;

typedef const ReaperWebNativeApp *(*ReaperWebNativeGetApp)(void);

typedef struct ReaperWebNativeConfig {
    const char *bind_address;       /* Numeric IPv4. Defaults to 127.0.0.1. */
    uint16_t port;                  /* 0 asks the OS for an ephemeral port. */
    const char *database_path;      /* Persistent SQLite database path. */
    const char *bearer_token;       /* Optional host-owned bearer secret. */
    const char *trusted_proxy_cidr; /* Required for non-loopback binding. */
    size_t max_body_bytes;
    size_t max_response_bytes;
    unsigned int max_workers;
    unsigned int idle_timeout_seconds;
    int cookie_secure;
} ReaperWebNativeConfig;

uint32_t reaper_web_native_abi_version(void);
const char *reaper_web_native_version(void);

void reaper_web_native_response_reset(
    ReaperWebNativeResponse *response,
    uint8_t *body_buffer,
    size_t body_capacity
);
int reaper_web_native_response_write(
    ReaperWebNativeResponse *response,
    const void *bytes,
    size_t length
);
int reaper_web_native_response_add_header(
    ReaperWebNativeResponse *response,
    const char *name,
    const char *value
);

/* Open a separate serialized database connection for one handler operation. */
ReaperDbStatus reaper_web_native_db_open(
    ReaperWebNativeContext *context,
    ReaperDb **out_db,
    ReaperDbError *error
);

/* Session payload is an opaque UTF-8 JSON document owned by the application.
 * load marks the request session trusted only after an unexpired row is found;
 * save rotates unknown/unvalidated IDs to prevent session fixation. */
ReaperWebNativeStatus reaper_web_native_session_load(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    char *out_json,
    size_t out_capacity,
    size_t *out_length
);
ReaperWebNativeStatus reaper_web_native_session_save(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    const char *json,
    size_t json_length,
    uint32_t ttl_seconds
);
ReaperWebNativeStatus reaper_web_native_session_destroy(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response
);
ReaperWebNativeStatus reaper_web_native_sessions_cleanup(
    ReaperWebNativeContext *context,
    size_t *out_deleted
);

/* Dispatch an already framed request. Useful for deterministic host tests. */
ReaperWebNativeStatus reaper_web_native_dispatch(
    ReaperWebNativeServer *server,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response
);

ReaperWebNativeStatus reaper_web_native_server_open(
    const ReaperWebNativeConfig *config,
    const ReaperWebNativeApp *application,
    ReaperWebNativeServer **out_server,
    char *error_message,
    size_t error_capacity
);
uint16_t reaper_web_native_server_port(const ReaperWebNativeServer *server);
/* Blocks until stop_flag becomes non-zero or the listening socket fails. */
ReaperWebNativeStatus reaper_web_native_server_run(
    ReaperWebNativeServer *server,
    const volatile int *stop_flag,
    char *error_message,
    size_t error_capacity
);
void reaper_web_native_server_close(ReaperWebNativeServer **server);

#ifdef __cplusplus
}
#endif
#endif
