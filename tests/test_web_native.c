#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "reaper/web_native.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <io.h>
#include <process.h>
typedef SOCKET TestSocket;
#define TEST_INVALID_SOCKET INVALID_SOCKET
#define test_close_socket closesocket
static int socket_send(TestSocket s, const char *data, size_t length) {
    if (length > (size_t)INT_MAX) return SOCKET_ERROR;
    return send(s, data, (int)length, 0);
}
static int socket_receive(TestSocket s, char *data, int length) { return recv(s, data, length, 0); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int TestSocket;
#define TEST_INVALID_SOCKET (-1)
#define test_close_socket close
static ssize_t socket_send(TestSocket s, const char *data, size_t length) { return send(s, data, length, 0); }
static ssize_t socket_receive(TestSocket s, char *data, size_t length) { return recv(s, data, length, 0); }
#endif

static int app_initialize(ReaperWebNativeContext *context, void *data, char *error_text, size_t error_capacity) {
    static const char create_sql[] = "CREATE TABLE IF NOT EXISTS native_test_data (id INTEGER PRIMARY KEY,value TEXT NOT NULL)";
    ReaperDb *database = NULL;
    ReaperDbError error;
    ReaperDbStatus status;
    (void)data;
    status = reaper_web_native_db_open(context, &database, &error);
    if (status == REAPER_DB_OK) {
        status = reaper_db_execute(database, create_sql, sizeof(create_sql) - 1u, NULL, 0u, NULL, &error);
    }
    if (database != NULL) {
        ReaperDbError close_error;
        if (reaper_db_close(&database, &close_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
            status = close_error.status;
            error = close_error;
        }
    }
    if (status != REAPER_DB_OK) {
        (void)snprintf(error_text, error_capacity, "%s", error.message);
        return 1;
    }
    return 0;
}

static int health_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                          ReaperWebNativeResponse *response, void *data, char *error_text, size_t error_capacity) {
    static const char body[] = "{\"ok\":true,\"runtime\":\"reaper-native\"}";
    (void)context; (void)request; (void)data; (void)error_text; (void)error_capacity;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    return reaper_web_native_response_write(response, body, sizeof(body) - 1u) ? 0 : 1;
}

static int hello_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                         ReaperWebNativeResponse *response, void *data, char *error_text, size_t error_capacity) {
    char body[128];
    int written;
    (void)context; (void)data; (void)error_text; (void)error_capacity;
    if (request->param_count != 1u || strcmp(request->params[0].name, "name") != 0) return 1;
    written = snprintf(body, sizeof(body), "Hello %s", request->params[0].value);
    if (written <= 0 || (size_t)written >= sizeof(body)) return 1;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "text/plain; charset=utf-8");
    return reaper_web_native_response_write(response, body, (size_t)written) ? 0 : 1;
}

static int secure_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                          ReaperWebNativeResponse *response, void *data, char *error_text, size_t error_capacity) {
    (void)context; (void)request; (void)data; (void)error_text; (void)error_capacity;
    return reaper_web_native_response_write(response, "secure", 6u) ? 0 : 1;
}

static int session_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                           ReaperWebNativeResponse *response, void *data, char *error_text, size_t error_capacity) {
    char json[256];
    size_t length = 0u;
    ReaperWebNativeStatus status;
    (void)data; (void)error_text; (void)error_capacity;
    status = reaper_web_native_session_load(context, request, json, sizeof(json), &length);
    if (status == REAPER_WEB_NATIVE_NOT_FOUND) {
        static const char initial[] = "{\"v\":1}";
        status = reaper_web_native_session_save(context, request, response, initial, sizeof(initial) - 1u, 3600u);
        if (status != REAPER_WEB_NATIVE_OK) return 1;
        memcpy(json, initial, sizeof(initial));
        length = sizeof(initial) - 1u;
    } else if (status == REAPER_WEB_NATIVE_OK) {
        status = reaper_web_native_session_save(context, request, response, json, length, 3600u);
        if (status != REAPER_WEB_NATIVE_OK) return 1;
    } else {
        return 1;
    }
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    return reaper_web_native_response_write(response, json, length) ? 0 : 1;
}

static int invalid_response_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                                    ReaperWebNativeResponse *response, void *data,
                                    char *error_text, size_t error_capacity) {
    (void)context; (void)request; (void)data; (void)error_text; (void)error_capacity;
    response->header_count = REAPER_WEB_NATIVE_MAX_HEADERS + 1u;
    return 0;
}

static int logout_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                          ReaperWebNativeResponse *response, void *data, char *error_text, size_t error_capacity) {
    char session_json[256];
    size_t session_length = 0u;
    ReaperWebNativeStatus status;
    (void)data; (void)error_text; (void)error_capacity;
    status = reaper_web_native_session_load(context, request, session_json,
                                            sizeof(session_json), &session_length);
    if (status != REAPER_WEB_NATIVE_OK) return 1;
    if (reaper_web_native_session_destroy(context, request, response) != REAPER_WEB_NATIVE_OK) return 1;
    return reaper_web_native_response_write(response, "logged-out", 10u) ? 0 : 1;
}

static int unvalidated_logout_handler(ReaperWebNativeContext *context, ReaperWebNativeRequest *request,
                                      ReaperWebNativeResponse *response, void *data,
                                      char *error_text, size_t error_capacity) {
    (void)data; (void)error_text; (void)error_capacity;
    if (reaper_web_native_session_destroy(context, request, response) != REAPER_WEB_NATIVE_OK) return 1;
    return reaper_web_native_response_write(response, "ignored", 7u) ? 0 : 1;
}

static const ReaperWebNativeRoute routes[] = {
    {"GET", "/healthz", health_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"GET", "/hello/{name}", hello_handler, 0u, 0u},
    {"GET", "/secure", secure_handler, REAPER_WEB_NATIVE_ROUTE_BEARER, 0u},
    {"GET", "/session", session_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"POST", "/logout", logout_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"POST", "/unvalidated-logout", unvalidated_logout_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"GET", "/invalid-response", invalid_response_handler, 0u, 0u}
};

static const ReaperWebNativeApp application = {
    REAPER_WEB_NATIVE_ABI_VERSION, "native-test", routes,
    sizeof(routes) / sizeof(routes[0]), app_initialize, NULL, NULL
};

typedef struct {
    ReaperWebNativeServer *server;
    volatile int stop;
    ReaperWebNativeStatus result;
} ServerRunner;

#ifdef _WIN32
static DWORD WINAPI run_server(LPVOID opaque) {
    ServerRunner *runner = (ServerRunner *)opaque;
    char error[256] = {0};
    runner->result = reaper_web_native_server_run(runner->server, &runner->stop, error, sizeof(error));
    return 0u;
}
#else
static void *run_server(void *opaque) {
    ServerRunner *runner = (ServerRunner *)opaque;
    char error[256] = {0};
    runner->result = reaper_web_native_server_run(runner->server, &runner->stop, error, sizeof(error));
    return NULL;
}
#endif

static void init_request(ReaperWebNativeRequest *request, const char *method, const char *path) {
    memset(request, 0, sizeof(*request));
    (void)snprintf(request->method, sizeof(request->method), "%s", method);
    (void)snprintf(request->path, sizeof(request->path), "%s", path);
}

static void test_dispatch_and_sessions(
    ReaperWebNativeServer *server,
    char persisted_session_id[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u]
) {
    uint8_t body[4096];
    ReaperWebNativeResponse bounded_response;
    uint8_t tiny_buffer[2];
    reaper_web_native_response_reset(&bounded_response, tiny_buffer, sizeof(tiny_buffer));
    assert(reaper_web_native_response_write(&bounded_response, "abc", 3u) == 0);
    bounded_response.body_length = 3u;
    assert(reaper_web_native_response_write(&bounded_response, "x", 1u) == 0);
    ReaperWebNativeResponse response;
    ReaperWebNativeRequest request;
    init_request(&request, "GET", "/hello/worker");
    reaper_web_native_response_reset(&response, body, sizeof(body));
    assert(reaper_web_native_dispatch(server, &request, &response) == REAPER_WEB_NATIVE_OK);
    assert(response.status == 200 && response.body_length == 12u);
    assert(memcmp(response.body, "Hello worker", 12u) == 0);

    init_request(&request, "GET", "/invalid-response");
    reaper_web_native_response_reset(&response, body, sizeof(body));
    assert(reaper_web_native_dispatch(server, &request, &response) == REAPER_WEB_NATIVE_INTERNAL_ERROR);
    assert(response.status == 500 && response.header_count == 0u);

    init_request(&request, "GET", "/secure");
    reaper_web_native_response_reset(&response, body, sizeof(body));
    assert(reaper_web_native_dispatch(server, &request, &response) == REAPER_WEB_NATIVE_AUTH_ERROR);
    assert(response.status == 401);

    init_request(&request, "GET", "/secure");
    request.header_count = 1u;
    (void)snprintf(request.headers[0].name, sizeof(request.headers[0].name), "%s", "Authorization");
    (void)snprintf(request.headers[0].value, sizeof(request.headers[0].value), "%s", "Bearer native-test-token");
    reaper_web_native_response_reset(&response, body, sizeof(body));
    assert(reaper_web_native_dispatch(server, &request, &response) == REAPER_WEB_NATIVE_OK);
    assert(response.body_length == 6u && memcmp(response.body, "secure", 6u) == 0);

    init_request(&request, "GET", "/session");
    reaper_web_native_response_reset(&response, body, sizeof(body));
    assert(reaper_web_native_dispatch(server, &request, &response) == REAPER_WEB_NATIVE_OK);
    assert(strlen(request.session_id) == REAPER_WEB_NATIVE_SESSION_ID_BYTES);
    (void)snprintf(persisted_session_id, REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u, "%s", request.session_id);
    assert(response.header_count == 2u);
    assert(strcmp(response.headers[0].name, "Set-Cookie") == 0);
    assert(strstr(response.headers[0].value, "; Secure") != NULL);

    {
        ReaperWebNativeRequest next_request;
        ReaperWebNativeResponse next_response;
        uint8_t next_body[256];
        init_request(&next_request, "GET", "/session");
        (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%s", request.session_id);
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(next_response.body_length == 7u && memcmp(next_response.body, "{\"v\":1}", 7u) == 0);
        assert(next_response.header_count == 2u);
        assert(strcmp(next_request.session_id, request.session_id) == 0);
        assert(strstr(next_response.headers[0].value, request.session_id) != NULL);

        init_request(&next_request, "GET", "/session");
        (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%064d", 0);
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(strlen(next_request.session_id) == REAPER_WEB_NATIVE_SESSION_ID_BYTES);
        assert(strcmp(next_request.session_id, request.session_id) != 0);
        assert(strstr(next_response.headers[0].value, next_request.session_id) != NULL);
        {
            char forged_session_id[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u];
            (void)snprintf(forged_session_id, sizeof(forged_session_id), "%s", next_request.session_id);
            init_request(&next_request, "POST", "/unvalidated-logout");
            (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%s", forged_session_id);
        }
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(next_request.session_id[0] == '\0');
        assert(strstr(next_response.headers[0].value, "Max-Age=0") != NULL);

        /* A syntactically valid but unvalidated client ID must not delete a stored session. */
        init_request(&next_request, "GET", "/session");
        (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%s", forged_session_id);
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(next_request.session_loaded == 1);
        assert(strcmp(next_request.session_id, forged_session_id) == 0);

        /* A genuine logout removes the loaded session; the next save rotates. */
        init_request(&next_request, "POST", "/logout");
        (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%s", forged_session_id);
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(next_request.session_loaded == 0 && next_request.session_id[0] == '\0');
        init_request(&next_request, "GET", "/session");
        (void)snprintf(next_request.session_id, sizeof(next_request.session_id), "%s", forged_session_id);
        reaper_web_native_response_reset(&next_response, next_body, sizeof(next_body));
        assert(reaper_web_native_dispatch(server, &next_request, &next_response) == REAPER_WEB_NATIVE_OK);
        assert(next_request.session_loaded == 1);
        assert(strcmp(next_request.session_id, forged_session_id) != 0);
    }
}

int main(void) {
    char database_path[512];
    ReaperWebNativeConfig config;
    ReaperWebNativeServer *server = NULL;
    char error[256] = {0};
    char persisted_session_id[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u] = {0};
    ReaperWebNativeStatus status;
    ServerRunner runner;
    struct sockaddr_in address;
    TestSocket client;
    char response[2048];
#ifdef _WIN32
    HANDLE thread;
    char temporary_directory[MAX_PATH];
    char temporary_file[MAX_PATH];
    assert(GetTempPathA((DWORD)sizeof(temporary_directory), temporary_directory) > 0u);
    assert(GetTempFileNameA(temporary_directory, "rpr", 0u, temporary_file) != 0);
    (void)snprintf(database_path, sizeof(database_path), "%s", temporary_file);
#else
    int descriptor;
    (void)snprintf(database_path, sizeof(database_path), "%s", "/tmp/reaper-web-native-test-XXXXXX");
    descriptor = mkstemp(database_path);
    assert(descriptor >= 0);
    (void)close(descriptor);
    pthread_t thread;
#endif
    memset(&config, 0, sizeof(config));
    config.bind_address = "127.0.0.1";
    config.port = 0u;
    config.database_path = database_path;
    config.bearer_token = "native-test-token";
    config.max_workers = 4u;
    config.max_body_bytes = 65536u;
    config.max_response_bytes = 65536u;
    config.cookie_secure = 1;
    status = reaper_web_native_server_open(&config, &application, &server, error, sizeof(error));
    if (status != REAPER_WEB_NATIVE_OK) fprintf(stderr, "server open error: %s (%d)\n", error, (int)status);
    assert(status == REAPER_WEB_NATIVE_OK && reaper_web_native_server_port(server) != 0u);
    test_dispatch_and_sessions(server, persisted_session_id);

    memset(&runner, 0, sizeof(runner));
    runner.server = server;
#ifdef _WIN32
    thread = CreateThread(NULL, 0u, run_server, &runner, 0u, NULL);
    assert(thread != NULL);
#else
    assert(pthread_create(&thread, NULL, run_server, &runner) == 0);
#endif
    client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    assert(client != TEST_INVALID_SOCKET);
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(reaper_web_native_server_port(server));
    assert(inet_pton(AF_INET, "127.0.0.1", &address.sin_addr) == 1);
    assert(connect(client, (struct sockaddr *)&address, (int)sizeof(address)) == 0);
    {
        const char *request = "GET /healthz HTTP/1.1\r\nHost: localhost\r\n\r\n";
        assert(socket_send(client, request, strlen(request)) == (int)strlen(request));
    }
    {
        size_t total = 0u;
        for (;;) {
#ifdef _WIN32
            const int count = socket_receive(client, response + total, (int)(sizeof(response) - 1u - total));
#else
            const ssize_t count = socket_receive(client, response + total, sizeof(response) - 1u - total);
#endif
            if (count <= 0) break;
            total += (size_t)count;
            if (total >= sizeof(response) - 1u) break;
        }
        response[total] = '\0';
    }
    assert(strstr(response, "HTTP/1.1 200 OK") != NULL);
    assert(strstr(response, "reaper-native") != NULL);
    test_close_socket(client);
    runner.stop = 1;
#ifdef _WIN32
    assert(WaitForSingleObject(thread, 5000u) == WAIT_OBJECT_0);
    (void)CloseHandle(thread);
#else
    assert(pthread_join(thread, NULL) == 0);
#endif
    assert(runner.result == REAPER_WEB_NATIVE_OK);
    reaper_web_native_server_close(&server);
    assert(server == NULL);
    status = reaper_web_native_server_open(&config, &application, &server, error, sizeof(error));
    assert(status == REAPER_WEB_NATIVE_OK);
    {
        ReaperWebNativeRequest persistent_request;
        ReaperWebNativeResponse persistent_response;
        uint8_t persistent_body[256];
        init_request(&persistent_request, "GET", "/session");
        (void)snprintf(persistent_request.session_id, sizeof(persistent_request.session_id), "%s", persisted_session_id);
        reaper_web_native_response_reset(&persistent_response, persistent_body, sizeof(persistent_body));
        assert(reaper_web_native_dispatch(server, &persistent_request, &persistent_response) == REAPER_WEB_NATIVE_OK);
        assert(persistent_request.session_loaded == 1);
        assert(strcmp(persistent_request.session_id, persisted_session_id) == 0);
        assert(persistent_response.body_length == 7u && memcmp(persistent_response.body, "{\"v\":1}", 7u) == 0);
    }
    reaper_web_native_server_close(&server);
    assert(server == NULL);
#ifdef _WIN32
    (void)DeleteFileA(database_path);
#else
    (void)unlink(database_path);
#endif
    puts("native web runtime, SQLite sessions, auth, routing and socket smoke tests passed");
    return 0;
}
