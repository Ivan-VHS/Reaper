#include "reaper/web_native.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#define REAPER_WEB_EXPORT __declspec(dllexport)
#else
#define REAPER_WEB_EXPORT __attribute__((visibility("default")))
#endif

static int application_initialize(
    ReaperWebNativeContext *context,
    void *application_data,
    char *error_message,
    size_t error_capacity
) {
    static const char create_sql[] =
        "CREATE TABLE IF NOT EXISTS native_web_counter ("
        "id INTEGER PRIMARY KEY CHECK(id=1), value INTEGER NOT NULL)";
    static const char seed_sql[] =
        "INSERT OR IGNORE INTO native_web_counter(id,value) VALUES(1,0)";
    ReaperDb *database = NULL;
    ReaperDbError error;
    ReaperDbStatus status;
    (void)application_data;
    status = reaper_web_native_db_open(context, &database, &error);
    if (status == REAPER_DB_OK) {
        status = reaper_db_execute(database, create_sql, sizeof(create_sql) - 1u,
                                   NULL, 0u, NULL, &error);
    }
    if (status == REAPER_DB_OK) {
        status = reaper_db_execute(database, seed_sql, sizeof(seed_sql) - 1u,
                                   NULL, 0u, NULL, &error);
    }
    if (database != NULL) {
        ReaperDbError close_error;
        if (reaper_db_close(&database, &close_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
            status = close_error.status;
            error = close_error;
        }
    }
    if (status != REAPER_DB_OK) {
        if (error_message != NULL && error_capacity > 0u) {
            (void)snprintf(error_message, error_capacity, "counter schema initialization failed: %s", error.message);
        }
        return 1;
    }
    return 0;
}

static int health_handler(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    void *application_data,
    char *error_message,
    size_t error_capacity
) {
    static const char payload[] = "{\"ok\":true,\"runtime\":\"reaper-native\"}";
    (void)context; (void)request; (void)application_data; (void)error_message; (void)error_capacity;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    return reaper_web_native_response_write(response, payload, sizeof(payload) - 1u) ? 0 : 1;
}

static int hello_handler(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    void *application_data,
    char *error_message,
    size_t error_capacity
) {
    char payload[384];
    int written;
    (void)context; (void)application_data; (void)error_message; (void)error_capacity;
    if (request->param_count != 1u || strcmp(request->params[0].name, "name") != 0) return 1;
    written = snprintf(payload, sizeof(payload), "Hello, %s. This response came from a native Reaper application.\n",
                       request->params[0].value);
    if (written < 0 || (size_t)written >= sizeof(payload)) return 1;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "text/plain; charset=utf-8");
    return reaper_web_native_response_write(response, payload, (size_t)written) ? 0 : 1;
}

static int session_handler(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    void *application_data,
    char *error_message,
    size_t error_capacity
) {
    char session_json[4096];
    size_t length = 0u;
    ReaperWebNativeStatus status;
    (void)application_data; (void)error_message; (void)error_capacity;
    status = reaper_web_native_session_load(context, request, session_json, sizeof(session_json), &length);
    if (status == REAPER_WEB_NATIVE_NOT_FOUND) {
        static const char initial[] = "{\"visits\":1}";
        status = reaper_web_native_session_save(context, request, response, initial, sizeof(initial) - 1u, 86400u);
        if (status != REAPER_WEB_NATIVE_OK) return 1;
        memcpy(session_json, initial, sizeof(initial));
        length = sizeof(initial) - 1u;
    } else if (status == REAPER_WEB_NATIVE_OK) {
        /* Loading proves the cookie names an existing, unexpired session. */
        status = reaper_web_native_session_save(context, request, response,
                                                session_json, length, 86400u);
        if (status != REAPER_WEB_NATIVE_OK) return 1;
    } else {
        return 1;
    }
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    return reaper_web_native_response_write(response, session_json, length) ? 0 : 1;
}

static int counter_handler(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    void *application_data,
    char *error_message,
    size_t error_capacity
) {
    static const char increment_sql[] = "UPDATE native_web_counter SET value=value+1 WHERE id=1";
    static const char select_sql[] = "SELECT value FROM native_web_counter WHERE id=1";
    ReaperDb *database = NULL;
    ReaperDbStmt *statement = NULL;
    ReaperDbTransaction *transaction = NULL;
    ReaperDbRow *row = NULL;
    ReaperDbError error;
    ReaperDbStatus status;
    bool has_row = false;
    int64_t count = 0;
    char payload[96];
    int written;
    (void)application_data;
    status = reaper_web_native_db_open(context, &database, &error);
    if (status == REAPER_DB_OK) {
        status = reaper_db_transaction_begin(database, REAPER_DB_TRANSACTION_IMMEDIATE,
                                             &transaction, &error);
    }
    if (status == REAPER_DB_OK && strcmp(request->method, "POST") == 0) {
        status = reaper_db_execute(database, increment_sql, sizeof(increment_sql) - 1u,
                                   NULL, 0u, NULL, &error);
    }
    if (status == REAPER_DB_OK) status = reaper_db_prepare(database, select_sql, sizeof(select_sql) - 1u, &statement, &error);
    if (status == REAPER_DB_OK) status = reaper_db_stmt_step(statement, &row, &has_row, &error);
    if (status == REAPER_DB_OK && has_row) status = reaper_db_row_get_int64(row, 0u, &count, &error);
    if (statement != NULL) {
        ReaperDbError cleanup_error;
        if (reaper_db_stmt_finalize(&statement, &cleanup_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
            status = cleanup_error.status;
            error = cleanup_error;
        }
    }
    reaper_db_row_free(&row);
    if (transaction != NULL) {
        ReaperDbError cleanup_error;
        const ReaperDbStatus cleanup_status = status == REAPER_DB_OK
            ? reaper_db_transaction_commit(&transaction, &cleanup_error)
            : reaper_db_transaction_destroy(&transaction, &cleanup_error);
        if (cleanup_status != REAPER_DB_OK && status == REAPER_DB_OK) {
            status = cleanup_status;
            error = cleanup_error;
        }
    }
    if (database != NULL) {
        ReaperDbError cleanup_error;
        if (reaper_db_close(&database, &cleanup_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
            status = cleanup_error.status;
            error = cleanup_error;
        }
    }
    if (status != REAPER_DB_OK || !has_row) {
        if (error_message != NULL && error_capacity > 0u) {
            (void)snprintf(error_message, error_capacity, "counter query failed: %s", error.message);
        }
        return 1;
    }
    written = snprintf(payload, sizeof(payload), "{\"counter\":%" PRId64 "}", count);
    if (written < 0 || (size_t)written >= sizeof(payload)) return 1;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    return reaper_web_native_response_write(response, payload, (size_t)written) ? 0 : 1;
}

static const ReaperWebNativeRoute routes[] = {
    {"GET", "/healthz", health_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"GET", "/hello/{name}", hello_handler, 0u, 0u},
    {"GET", "/session", session_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"GET", "/api/counter", counter_handler, REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u},
    {"POST", "/api/counter", counter_handler, REAPER_WEB_NATIVE_ROUTE_BEARER | REAPER_WEB_NATIVE_ROUTE_NO_STORE, 0u}
};

static const ReaperWebNativeApp application = {
    REAPER_WEB_NATIVE_ABI_VERSION,
    "Reaper Native Web Example",
    routes,
    sizeof(routes) / sizeof(routes[0]),
    application_initialize,
    NULL,
    NULL
};

REAPER_WEB_EXPORT const ReaperWebNativeApp *reaper_web_native_app_v1(void) {
    return &application;
}
