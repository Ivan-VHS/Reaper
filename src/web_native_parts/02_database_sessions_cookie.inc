ReaperDbStatus reaper_web_native_db_open(
    ReaperWebNativeContext *context,
    ReaperDb **out_db,
    ReaperDbError *error
) {
    ReaperDbStatus status;
    if (context == NULL || context->database_path == NULL || out_db == NULL) {
        if (error != NULL) {
            memset(error, 0, sizeof(*error));
            error->status = REAPER_DB_INVALID_ARGUMENT;
            (void)snprintf(error->message, sizeof(error->message), "%s", "native web database context is missing");
        }
        return REAPER_DB_INVALID_ARGUMENT;
    }
    status = reaper_db_open(context->database_path, out_db, error);
    if (status != REAPER_DB_OK) return status;
    status = reaper_db_execute(*out_db, "PRAGMA busy_timeout=5000", sizeof("PRAGMA busy_timeout=5000") - 1u, NULL, 0u, NULL, error);
    if (status == REAPER_DB_OK) {
        status = reaper_db_execute(*out_db, "PRAGMA synchronous=NORMAL", sizeof("PRAGMA synchronous=NORMAL") - 1u, NULL, 0u, NULL, error);
    }
    if (status != REAPER_DB_OK) {
        ReaperDbError close_error;
        (void)reaper_db_close(out_db, &close_error);
    }
    return status;
}

static ReaperWebNativeStatus session_schema(ReaperWebNativeContext *context) {
    static const char schema[] =
        "CREATE TABLE IF NOT EXISTS reaper_web_sessions ("
        "session_id TEXT PRIMARY KEY NOT NULL CHECK(length(session_id)=64),"
        "data TEXT NOT NULL, created_at INTEGER NOT NULL,"
        "updated_at INTEGER NOT NULL, expires_at INTEGER NOT NULL)";
    static const char index_sql[] =
        "CREATE INDEX IF NOT EXISTS reaper_web_sessions_expiry ON reaper_web_sessions(expires_at)";
    ReaperDb *database = NULL;
    ReaperDbError error;
    ReaperDbStatus status = reaper_web_native_db_open(context, &database, &error);
    if (status == REAPER_DB_OK) {
        status = reaper_db_execute(database, "PRAGMA journal_mode=WAL", sizeof("PRAGMA journal_mode=WAL") - 1u, NULL, 0u, NULL, &error);
        if (status == REAPER_DB_OK) {
            status = reaper_db_execute(database, schema, sizeof(schema) - 1u, NULL, 0u, NULL, &error);
        }
        if (status == REAPER_DB_OK) {
            status = reaper_db_execute(database, index_sql, sizeof(index_sql) - 1u, NULL, 0u, NULL, &error);
        }
        {
            ReaperDbError close_error;
            if (reaper_db_close(&database, &close_error) != REAPER_DB_OK && status == REAPER_DB_OK) status = close_error.status;
        }
    }
    return status == REAPER_DB_OK ? REAPER_WEB_NATIVE_OK : REAPER_WEB_NATIVE_DATABASE_ERROR;
}

static int64_t current_epoch_seconds(void) {
    const time_t now = time(NULL);
    if (now < (time_t)0) return 0;
    return (int64_t)now;
}

static ReaperDbValue text_value(const char *text, size_t length) {
    ReaperDbValue value;
    value.type = REAPER_DB_VALUE_TEXT;
    value.as.bytes.data = (const uint8_t *)text;
    value.as.bytes.length = length;
    return value;
}

static ReaperDbValue integer_value(int64_t number) {
    ReaperDbValue value;
    value.type = REAPER_DB_VALUE_INT64;
    value.as.int64_value = number;
    return value;
}

static void close_database(ReaperDb **database) {
    ReaperDbError error;
    if (database != NULL && *database != NULL) (void)reaper_db_close(database, &error);
}

ReaperWebNativeStatus reaper_web_native_session_load(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    char *out_json,
    size_t out_capacity,
    size_t *out_length
) {
    static const char sql[] = "SELECT data FROM reaper_web_sessions WHERE session_id=?1 AND expires_at>?2";
    ReaperDb *database = NULL;
    ReaperDbStmt *statement = NULL;
    ReaperDbRow *row = NULL;
    ReaperDbError error;
    ReaperDbValue values[2];
    ReaperDbStatus status;
    bool has_row = false;
    const uint8_t *bytes = NULL;
    size_t length = 0u;
    ReaperWebNativeStatus result = REAPER_WEB_NATIVE_DATABASE_ERROR;
    if (out_length != NULL) *out_length = 0u;
    if (request != NULL) request->session_loaded = 0;
    if (out_json != NULL && out_capacity > 0u) out_json[0] = '\0';
    if (context == NULL || request == NULL || out_json == NULL || out_capacity == 0u ||
        out_length == NULL) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    if (!valid_session_id(request->session_id)) return REAPER_WEB_NATIVE_NOT_FOUND;
    status = reaper_web_native_db_open(context, &database, &error);
    if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;
    values[0] = text_value(request->session_id, REAPER_WEB_NATIVE_SESSION_ID_BYTES);
    values[1] = integer_value(current_epoch_seconds());
    status = reaper_db_prepare(database, sql, sizeof(sql) - 1u, &statement, &error);
    if (status == REAPER_DB_OK) status = reaper_db_stmt_bind_all(statement, values, 2u, &error);
    if (status == REAPER_DB_OK) status = reaper_db_stmt_step(statement, &row, &has_row, &error);
    if (status == REAPER_DB_OK && !has_row) {
        result = REAPER_WEB_NATIVE_NOT_FOUND;
    } else if (status == REAPER_DB_OK && row != NULL &&
               reaper_db_row_get_text(row, 0u, &bytes, &length, &error) == REAPER_DB_OK) {
        if (length >= out_capacity) {
            result = REAPER_WEB_NATIVE_LIMIT_ERROR;
        } else if (memchr(bytes, 0, length) != NULL || !valid_utf8(bytes, length)) {
            result = REAPER_WEB_NATIVE_PROTOCOL_ERROR;
        } else {
            if (length > 0u) memcpy(out_json, bytes, length);
            out_json[length] = '\0';
            *out_length = length;
            request->session_loaded = 1;
            result = REAPER_WEB_NATIVE_OK;
        }
    }
    reaper_db_row_free(&row);
    if (statement != NULL) {
        ReaperDbError finalize_error;
        (void)reaper_db_stmt_finalize(&statement, &finalize_error);
    }
    close_database(&database);
    return result;
}

static int set_session_cookie(
    ReaperWebNativeContext *context,
    ReaperWebNativeResponse *response,
    const char *session_id,
    uint32_t max_age
) {
    char cookie[256];
    const int written = snprintf(
        cookie, sizeof(cookie),
        "%s=%s; Path=/; HttpOnly; SameSite=Strict; Max-Age=%u%s",
        WEB_SESSION_COOKIE, session_id, max_age,
        context->cookie_secure ? "; Secure" : "");
    return written > 0 && (size_t)written < sizeof(cookie) &&
           reaper_web_native_response_add_header(response, "Set-Cookie", cookie);
}

ReaperWebNativeStatus reaper_web_native_session_save(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response,
    const char *json,
    size_t json_length,
    uint32_t ttl_seconds
) {
    static const char update_sql[] =
        "UPDATE reaper_web_sessions SET data=?2,updated_at=?3,expires_at=?4 "
        "WHERE session_id=?1 AND expires_at>?5";
    static const char insert_sql[] =
        "INSERT INTO reaper_web_sessions(session_id,data,created_at,updated_at,expires_at) "
        "VALUES(?1,?2,?3,?3,?4)";
    ReaperDb *database = NULL;
    ReaperDbStmt *statement = NULL;
    ReaperDbError error;
    ReaperDbValue values[5];
    ReaperDbStatus status;
    int64_t now;
    int64_t changed_rows = 0;
    int reuse_existing_session = 0;
    char session_id[REAPER_WEB_NATIVE_SESSION_ID_BYTES + 1u];
    if (context == NULL || request == NULL || response == NULL || json == NULL ||
        json_length == 0u || json_length > 65536u || ttl_seconds == 0u ||
        ttl_seconds > WEB_SESSION_TTL_MAX) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    if (memchr(json, 0, json_length) != NULL ||
        !valid_utf8((const uint8_t *)json, json_length)) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;

    now = current_epoch_seconds();
    status = reaper_web_native_db_open(context, &database, &error);
    if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;

    if (request->session_loaded && valid_session_id(request->session_id)) {
        memcpy(session_id, request->session_id, sizeof(session_id));
        values[0] = text_value(session_id, REAPER_WEB_NATIVE_SESSION_ID_BYTES);
        values[1] = text_value(json, json_length);
        values[2] = integer_value(now);
        values[3] = integer_value(now + (int64_t)ttl_seconds);
        values[4] = integer_value(now);
        status = reaper_db_prepare(database, update_sql, sizeof(update_sql) - 1u, &statement, &error);
        if (status == REAPER_DB_OK) status = reaper_db_stmt_bind_all(statement, values, 5u, &error);
        if (status == REAPER_DB_OK) {
            ReaperDbRow *row = NULL;
            bool has_row = false;
            status = reaper_db_stmt_step(statement, &row, &has_row, &error);
            reaper_db_row_free(&row);
            if (status == REAPER_DB_OK && has_row) status = REAPER_DB_STATE_ERROR;
            if (status == REAPER_DB_OK) changed_rows = reaper_db_changes(database);
        }
        if (statement != NULL) {
            ReaperDbError finalize_error;
            if (reaper_db_stmt_finalize(&statement, &finalize_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
                status = finalize_error.status;
            }
        }
        if (status == REAPER_DB_OK && changed_rows > 0) reuse_existing_session = 1;
    }

    /* If logout/expiry deleted a validated row between load and save, rotate
       instead of recreating the stale identifier. Unknown IDs are never inserted. */
    if (status == REAPER_DB_OK && !reuse_existing_session) {
        make_session_id(session_id);
        if (session_id[0] == '\0') {
            status = REAPER_DB_STATE_ERROR;
        } else {
            values[0] = text_value(session_id, REAPER_WEB_NATIVE_SESSION_ID_BYTES);
            values[1] = text_value(json, json_length);
            values[2] = integer_value(now);
            values[3] = integer_value(now + (int64_t)ttl_seconds);
            status = reaper_db_prepare(database, insert_sql, sizeof(insert_sql) - 1u, &statement, &error);
            if (status == REAPER_DB_OK) status = reaper_db_stmt_bind_all(statement, values, 4u, &error);
            if (status == REAPER_DB_OK) {
                ReaperDbRow *row = NULL;
                bool has_row = false;
                status = reaper_db_stmt_step(statement, &row, &has_row, &error);
                reaper_db_row_free(&row);
                if (status == REAPER_DB_OK && has_row) status = REAPER_DB_STATE_ERROR;
            }
            if (statement != NULL) {
                ReaperDbError finalize_error;
                if (reaper_db_stmt_finalize(&statement, &finalize_error) != REAPER_DB_OK && status == REAPER_DB_OK) {
                    status = finalize_error.status;
                }
            }
        }
    }
    close_database(&database);
    if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;

    memcpy(request->session_id, session_id, sizeof(session_id));
    request->session_loaded = 1;
    if (!set_session_cookie(context, response, session_id, ttl_seconds)) return REAPER_WEB_NATIVE_LIMIT_ERROR;
    return REAPER_WEB_NATIVE_OK;
}
ReaperWebNativeStatus reaper_web_native_session_destroy(
    ReaperWebNativeContext *context,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response
) {
    static const char sql[] = "DELETE FROM reaper_web_sessions WHERE session_id=?1";
    ReaperDb *database = NULL;
    ReaperDbStmt *statement = NULL;
    ReaperDbError error;
    ReaperDbValue value;
    ReaperDbStatus status;
    char expired_cookie[160];
    if (context == NULL || request == NULL || response == NULL) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    (void)snprintf(expired_cookie, sizeof(expired_cookie), "%s", context->cookie_secure
        ? "reaper_session=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0; Secure"
        : "reaper_session=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0");
    if (request->session_loaded && valid_session_id(request->session_id)) {
        status = reaper_web_native_db_open(context, &database, &error);
        if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;
        value = text_value(request->session_id, REAPER_WEB_NATIVE_SESSION_ID_BYTES);
        status = reaper_db_prepare(database, sql, sizeof(sql) - 1u, &statement, &error);
        if (status == REAPER_DB_OK) status = reaper_db_stmt_bind(statement, 0u, &value, &error);
        if (status == REAPER_DB_OK) {
            ReaperDbRow *row = NULL;
            bool has_row = false;
            status = reaper_db_stmt_step(statement, &row, &has_row, &error);
            reaper_db_row_free(&row);
            if (status == REAPER_DB_OK && has_row) status = REAPER_DB_STATE_ERROR;
        }
        if (statement != NULL) {
            ReaperDbError finalize_error;
            if (reaper_db_stmt_finalize(&statement, &finalize_error) != REAPER_DB_OK && status == REAPER_DB_OK) status = finalize_error.status;
        }
        close_database(&database);
        if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;
    }
    request->session_id[0] = '\0';
    request->session_loaded = 0;
    if (!reaper_web_native_response_add_header(response, "Set-Cookie", expired_cookie)) return REAPER_WEB_NATIVE_LIMIT_ERROR;
    return REAPER_WEB_NATIVE_OK;
}

ReaperWebNativeStatus reaper_web_native_sessions_cleanup(
    ReaperWebNativeContext *context,
    size_t *out_deleted
) {
    static const char sql[] = "DELETE FROM reaper_web_sessions WHERE expires_at<=?1";
    ReaperDb *database = NULL;
    ReaperDbStmt *statement = NULL;
    ReaperDbError error;
    ReaperDbValue value;
    ReaperDbStatus status;
    if (out_deleted != NULL) *out_deleted = 0u;
    if (context == NULL || out_deleted == NULL) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    status = reaper_web_native_db_open(context, &database, &error);
    if (status != REAPER_DB_OK) return REAPER_WEB_NATIVE_DATABASE_ERROR;
    value = integer_value(current_epoch_seconds());
    status = reaper_db_prepare(database, sql, sizeof(sql) - 1u, &statement, &error);
    if (status == REAPER_DB_OK) status = reaper_db_stmt_bind(statement, 0u, &value, &error);
    if (status == REAPER_DB_OK) {
        ReaperDbRow *row = NULL;
        bool has_row = false;
        status = reaper_db_stmt_step(statement, &row, &has_row, &error);
        reaper_db_row_free(&row);
        if (status == REAPER_DB_OK && has_row) status = REAPER_DB_STATE_ERROR;
    }
    if (status == REAPER_DB_OK) *out_deleted = (size_t)reaper_db_changes(database);
    if (statement != NULL) {
        ReaperDbError finalize_error;
        if (reaper_db_stmt_finalize(&statement, &finalize_error) != REAPER_DB_OK && status == REAPER_DB_OK) status = finalize_error.status;
    }
    close_database(&database);
    return status == REAPER_DB_OK ? REAPER_WEB_NATIVE_OK : REAPER_WEB_NATIVE_DATABASE_ERROR;
}

static const char *header_find(const ReaperWebNativeRequest *request, const char *name) {
    size_t index;
    for (index = 0u; index < request->header_count; ++index) {
        if (strcasecmp(request->headers[index].name, name) == 0) return request->headers[index].value;
    }
    return NULL;
}

static void parse_session_cookie(ReaperWebNativeRequest *request) {
    const char *cookie = header_find(request, "Cookie");
    const char *cursor = cookie;
    const size_t key_length = sizeof(WEB_SESSION_COOKIE) - 1u;
    int seen_session_cookie = 0;
    request->session_id[0] = '\0';
    request->session_loaded = 0;
    if (cookie == NULL || bounded_string_length(cookie, REAPER_WEB_NATIVE_MAX_COOKIE + 1u) > REAPER_WEB_NATIVE_MAX_COOKIE) return;
    while (*cursor != '\0') {
        const char *end;
        while (*cursor == ' ' || *cursor == ';' || *cursor == '\t') ++cursor;
        end = strchr(cursor, ';');
        if (end == NULL) end = cursor + strlen(cursor);
        if ((size_t)(end - cursor) > key_length + 1u &&
            memcmp(cursor, WEB_SESSION_COOKIE, key_length) == 0 && cursor[key_length] == '=') {
            const size_t value_length = (size_t)(end - cursor) - key_length - 1u;
            if (seen_session_cookie) {
                request->session_id[0] = '\0';
                return;
            }
            seen_session_cookie = 1;
            if (value_length == REAPER_WEB_NATIVE_SESSION_ID_BYTES) {
                memcpy(request->session_id, cursor + key_length + 1u, value_length);
                request->session_id[value_length] = '\0';
                if (!valid_session_id(request->session_id)) request->session_id[0] = '\0';
            } else {
                request->session_id[0] = '\0';
            }
            /* Continue scanning so duplicate cookie keys are rejected. */
        }
        cursor = *end == ';' ? end + 1 : end;
    }
}
