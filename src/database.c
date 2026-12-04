#include "reaper/database.h"

#include <math.h>
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

struct ReaperDb { sqlite3 *raw; size_t statements; bool transaction; bool transaction_command; };
struct ReaperDbStmt { ReaperDb *db; sqlite3_stmt *raw; };
struct ReaperDbTransaction { ReaperDb *db; bool active; };
struct ReaperDbRow { size_t count; char **names; ReaperDbValue *values; uint8_t **owned; };

static void reset_error(ReaperDbError *e) { if (e) { memset(e, 0, sizeof *e); e->status = REAPER_DB_OK; } }
static ReaperDbStatus error(ReaperDbError *e, ReaperDbStatus s, int code, const char *message) {
    if (e) { e->status = s; e->sqlite_code = code; (void)snprintf(e->message, sizeof e->message, "%s", message ? message : "database error"); }
    return s;
}
static bool db_valid(const ReaperDb *db) { return db && db->raw; }
static int authorize_sql(void *context, int action, const char *arg1,
                         const char *arg2, const char *database, const char *trigger) {
    const ReaperDb *db = (const ReaperDb *)context;
    (void)arg1; (void)arg2; (void)database; (void)trigger;
    if ((action == SQLITE_TRANSACTION || action == SQLITE_SAVEPOINT) &&
        db != NULL && !db->transaction_command) return SQLITE_DENY;
    return SQLITE_OK;
}
static ReaperDbStatus sql_error(ReaperDb *db, ReaperDbError *e, int code, const char *op) {
    char message[REAPER_DATABASE_ERROR_MESSAGE_CAPACITY];
    const char *detail = db_valid(db) ? sqlite3_errmsg(db->raw) : sqlite3_errstr(code);
    (void)snprintf(message, sizeof message, "%s: %s", op, detail ? detail : "SQLite error");
    return error(e, REAPER_DB_SQLITE_ERROR, code, message);
}
static ReaperDbStatus open_db(const char *path, int flags, ReaperDb **out, ReaperDbError *e) {
    sqlite3 *raw = NULL; ReaperDb *db; int rc;
    reset_error(e);
    if (!path || !*path || !out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "path and output handle are required");
    *out = NULL; rc = sqlite3_open_v2(path, &raw, flags | SQLITE_OPEN_FULLMUTEX, NULL);
    if (rc != SQLITE_OK) { const char *m = raw ? sqlite3_errmsg(raw) : sqlite3_errstr(rc); char b[256]; (void)snprintf(b, sizeof b, "open database: %s", m ? m : "SQLite error"); if (raw) (void)sqlite3_close(raw); return error(e, REAPER_DB_SQLITE_ERROR, rc, b); }
    db = (ReaperDb *)calloc(1, sizeof *db);
    if (!db) { (void)sqlite3_close(raw); return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "allocate connection handle"); }
    db->raw = raw;
    rc = sqlite3_set_authorizer(raw, authorize_sql, db);
    if (rc != SQLITE_OK) { (void)sqlite3_close(raw); free(db); return error(e, REAPER_DB_SQLITE_ERROR, rc, "install transaction guard"); }
    *out = db; return REAPER_DB_OK;
}
uint32_t reaper_database_abi_version(void) { return REAPER_DATABASE_ABI_VERSION; }
const char *reaper_database_sqlite_version(void) { return sqlite3_libversion(); }
ReaperDbStatus reaper_db_open(const char *p, ReaperDb **o, ReaperDbError *e) { return open_db(p, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, o, e); }
ReaperDbStatus reaper_db_open_readonly(const char *p, ReaperDb **o, ReaperDbError *e) { return open_db(p, SQLITE_OPEN_READONLY, o, e); }
ReaperDbStatus reaper_db_open_memory(ReaperDb **o, ReaperDbError *e) { return open_db(":memory:", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, o, e); }
ReaperDbStatus reaper_db_close(ReaperDb **p, ReaperDbError *e) {
    ReaperDb *db; int rc; reset_error(e);
    if (!p || !*p) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "connection handle is required");
    db = *p; if (!db_valid(db)) return error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "connection is closed");
    if (db->statements || db->transaction || !sqlite3_get_autocommit(db->raw)) return error(e, REAPER_DB_BUSY, SQLITE_BUSY, "connection still owns statements or a transaction");
    rc = sqlite3_close(db->raw); if (rc != SQLITE_OK) return sql_error(db, e, rc, "close database");
    db->raw = NULL; free(db); *p = NULL; return REAPER_DB_OK;
}
static bool trailing_space_only(const char *p, const char *end) {
    while (p && p < end) { unsigned char c = (unsigned char)*p++; if (c != ' ' && c != '\t' && c != '\n' && c != '\r' && c != '\f') return false; }
    return p == end;
}
ReaperDbStatus reaper_db_prepare(ReaperDb *db, const char *sql, size_t n, ReaperDbStmt **out, ReaperDbError *e) {
    sqlite3_stmt *raw = NULL; ReaperDbStmt *stmt; const char *tail = NULL; int rc; reset_error(e);
    if (!db_valid(db)) return error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "connection is closed");
    if (!sql || !n || !out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "SQL, length, and output handle are required");
    *out = NULL;
    if (n > (size_t)INT_MAX || memchr(sql, 0, n)) return error(e, REAPER_DB_RANGE_ERROR, SQLITE_TOOBIG, "SQL contains NUL or exceeds SQLite length limit");
    rc = sqlite3_prepare_v2(db->raw, sql, (int)n, &raw, &tail); if (rc != SQLITE_OK) return sql_error(db, e, rc, "prepare SQL");
    if (!raw || !trailing_space_only(tail, sql + n)) { if (raw) (void)sqlite3_finalize(raw); return error(e, REAPER_DB_INVALID_SQL, SQLITE_MISUSE, "exactly one SQL statement is required"); }
    stmt = (ReaperDbStmt *)calloc(1, sizeof *stmt); if (!stmt) { (void)sqlite3_finalize(raw); return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "allocate statement handle"); }
    stmt->db = db; stmt->raw = raw; ++db->statements; *out = stmt; return REAPER_DB_OK;
}
static ReaperDbStatus stmt_valid(ReaperDbStmt *s, ReaperDbError *e) { return s && s->raw && db_valid(s->db) ? REAPER_DB_OK : error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "statement is closed"); }
ReaperDbStatus reaper_db_stmt_bind(ReaperDbStmt *s, size_t index, const ReaperDbValue *v, ReaperDbError *e) {
    int rc = SQLITE_MISUSE, count; static const uint8_t empty = 0; ReaperDbStatus st; reset_error(e);
    st = stmt_valid(s, e); if (st != REAPER_DB_OK) return st;
    if (!v || index >= (size_t)INT_MAX) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_RANGE, "value and zero-based parameter index are required");
    count = sqlite3_bind_parameter_count(s->raw); if (index >= (size_t)count) return error(e, REAPER_DB_BOUNDS_ERROR, SQLITE_RANGE, "parameter index is out of range");
    switch (v->type) {
        case REAPER_DB_VALUE_NULL: rc = sqlite3_bind_null(s->raw, (int)index + 1); break;
        case REAPER_DB_VALUE_INT64: rc = sqlite3_bind_int64(s->raw, (int)index + 1, v->as.int64_value); break;
        case REAPER_DB_VALUE_FLOAT64: if (!isfinite(v->as.float64_value)) return error(e, REAPER_DB_RANGE_ERROR, SQLITE_MISMATCH, "non-finite float is not supported"); rc = sqlite3_bind_double(s->raw, (int)index + 1, v->as.float64_value); break;
        case REAPER_DB_VALUE_TEXT:
            if (v->as.bytes.length && !v->as.bytes.data) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "text pointer is null");
            rc = sqlite3_bind_text64(s->raw, (int)index + 1, v->as.bytes.data ? (const char *)v->as.bytes.data : "", (sqlite3_uint64)v->as.bytes.length, SQLITE_TRANSIENT, SQLITE_UTF8); break;
        case REAPER_DB_VALUE_BLOB:
            if (v->as.bytes.length && !v->as.bytes.data) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "blob pointer is null");
            rc = sqlite3_bind_blob64(s->raw, (int)index + 1, v->as.bytes.data ? v->as.bytes.data : &empty, (sqlite3_uint64)v->as.bytes.length, SQLITE_TRANSIENT); break;
        default: return error(e, REAPER_DB_TYPE_MISMATCH, SQLITE_MISMATCH, "unknown SQL value type");
    }
    return rc == SQLITE_OK ? REAPER_DB_OK : sql_error(s->db, e, rc, "bind parameter");
}
ReaperDbStatus reaper_db_stmt_bind_all(ReaperDbStmt *s, const ReaperDbValue *v, size_t n, ReaperDbError *e) {
    size_t i; int expected; ReaperDbStatus st; reset_error(e); st = stmt_valid(s, e); if (st != REAPER_DB_OK) return st;
    if (n && !v) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "parameter array is null");
    expected = sqlite3_bind_parameter_count(s->raw); if (n != (size_t)expected) return error(e, REAPER_DB_BOUNDS_ERROR, SQLITE_RANGE, "parameter count does not match SQL");
    for (i = 0; i < n; ++i) { st = reaper_db_stmt_bind(s, i, &v[i], e); if (st != REAPER_DB_OK) return st; } return REAPER_DB_OK;
}
static void row_clear(ReaperDbRow *r) {
    size_t i; if (!r) return; for (i = 0; i < r->count; ++i) { free(r->names ? r->names[i] : NULL); free(r->owned ? r->owned[i] : NULL); }
    free(r->names); free(r->values); free(r->owned); r->names = NULL; r->values = NULL; r->owned = NULL; r->count = 0;
}
void reaper_db_row_free(ReaperDbRow **p) { if (p && *p) { row_clear(*p); free(*p); *p = NULL; } }
static ReaperDbStatus copy_row(ReaperDbStmt *s, ReaperDbRow **out, ReaperDbError *e) {
    ReaperDbRow *r = (ReaperDbRow *)calloc(1, sizeof *r); int count = sqlite3_column_count(s->raw); size_t i;
    if (!r) { return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "allocate row"); }
    r->count = (size_t)count;
    r->names = (char **)calloc(r->count ? r->count : 1, sizeof *r->names); r->values = (ReaperDbValue *)calloc(r->count ? r->count : 1, sizeof *r->values); r->owned = (uint8_t **)calloc(r->count ? r->count : 1, sizeof *r->owned);
    if (!r->names || !r->values || !r->owned) { row_clear(r); free(r); return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "allocate row fields"); }
    for (i = 0; i < r->count; ++i) {
        const char *name = sqlite3_column_name(s->raw, (int)i); size_t nl = name ? strlen(name) : 0; int type = sqlite3_column_type(s->raw, (int)i);
        r->names[i] = (char *)malloc(nl + 1); if (!r->names[i]) goto oom; if (nl) memcpy(r->names[i], name, nl); r->names[i][nl] = 0;
        switch (type) {
            case SQLITE_INTEGER: r->values[i].type = REAPER_DB_VALUE_INT64; r->values[i].as.int64_value = sqlite3_column_int64(s->raw, (int)i); break;
            case SQLITE_FLOAT: r->values[i].type = REAPER_DB_VALUE_FLOAT64; r->values[i].as.float64_value = sqlite3_column_double(s->raw, (int)i); break;
            case SQLITE_TEXT: case SQLITE_BLOB: {
                const void *data = type == SQLITE_TEXT ? (const void *)sqlite3_column_text(s->raw, (int)i) : sqlite3_column_blob(s->raw, (int)i); int bytes = sqlite3_column_bytes(s->raw, (int)i); size_t len = bytes < 0 ? 0 : (size_t)bytes;
                r->owned[i] = (uint8_t *)malloc(len + 1); if (!r->owned[i] || (len && !data)) goto oom; if (len) memcpy(r->owned[i], data, len); r->owned[i][len] = 0;
                r->values[i].type = type == SQLITE_TEXT ? REAPER_DB_VALUE_TEXT : REAPER_DB_VALUE_BLOB; r->values[i].as.bytes.data = r->owned[i]; r->values[i].as.bytes.length = len; break;
            }
            default: r->values[i].type = REAPER_DB_VALUE_NULL; break;
        }
    }
    *out = r; return REAPER_DB_OK;
oom: row_clear(r); free(r); return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "copy SQLite row");
}
ReaperDbStatus reaper_db_stmt_step(ReaperDbStmt *s, ReaperDbRow **row, bool *has, ReaperDbError *e) {
    int rc; ReaperDbStatus st; reset_error(e); st = stmt_valid(s, e); if (st != REAPER_DB_OK) return st;
    if (!row || !has) { return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "row and has-row outputs are required"); }
    *row = NULL; *has = false; rc = sqlite3_step(s->raw);
    if (rc == SQLITE_DONE) { return REAPER_DB_OK; }
    if (rc != SQLITE_ROW) { return sql_error(s->db, e, rc, "step statement"); }
    st = copy_row(s, row, e); if (st == REAPER_DB_OK) *has = true; return st;
}
ReaperDbStatus reaper_db_stmt_reset(ReaperDbStmt *s, ReaperDbError *e) { int rc; ReaperDbStatus st; reset_error(e); st = stmt_valid(s, e); if (st != REAPER_DB_OK) return st; rc = sqlite3_reset(s->raw); return rc == SQLITE_OK ? REAPER_DB_OK : sql_error(s->db, e, rc, "reset statement"); }
ReaperDbStatus reaper_db_stmt_clear_bindings(ReaperDbStmt *s, ReaperDbError *e) { int rc; ReaperDbStatus st; reset_error(e); st = stmt_valid(s, e); if (st != REAPER_DB_OK) return st; rc = sqlite3_clear_bindings(s->raw); return rc == SQLITE_OK ? REAPER_DB_OK : sql_error(s->db, e, rc, "clear bindings"); }
ReaperDbStatus reaper_db_stmt_finalize(ReaperDbStmt **p, ReaperDbError *e) {
    ReaperDbStmt *s; int rc; reset_error(e); if (!p || !*p) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "statement handle is required"); s = *p;
    if (!s->raw || !db_valid(s->db)) { return error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "statement is closed"); }
    rc = sqlite3_finalize(s->raw); --s->db->statements; s->raw = NULL; free(s); *p = NULL;
    return rc == SQLITE_OK ? REAPER_DB_OK : error(e, REAPER_DB_SQLITE_ERROR, rc, "finalize statement returned an SQLite error");
}
ReaperDbStatus reaper_db_execute(ReaperDb *db, const char *sql, size_t n, const ReaperDbValue *v, size_t count, int64_t *changes, ReaperDbError *e) {
    ReaperDbStmt *s = NULL; ReaperDbStatus st; ReaperDbRow *row = NULL; bool has = false; st = reaper_db_prepare(db, sql, n, &s, e); if (st != REAPER_DB_OK) return st;
    st = reaper_db_stmt_bind_all(s, v, count, e); while (st == REAPER_DB_OK) { st = reaper_db_stmt_step(s, &row, &has, e); reaper_db_row_free(&row); if (st != REAPER_DB_OK || !has) break; }
    if (st == REAPER_DB_OK && changes) { *changes = sqlite3_changes(db->raw); }
    { ReaperDbError cleanup; ReaperDbStatus close_st = reaper_db_stmt_finalize(&s, &cleanup); if (st == REAPER_DB_OK && close_st != REAPER_DB_OK) { if (e) *e = cleanup; st = close_st; } }
    return st;
}
int64_t reaper_db_last_insert_rowid(const ReaperDb *db) { return db_valid(db) ? sqlite3_last_insert_rowid(db->raw) : 0; }
int64_t reaper_db_changes(const ReaperDb *db) { return db_valid(db) ? sqlite3_changes(db->raw) : 0; }
ReaperDbStatus reaper_db_transaction_begin(ReaperDb *db, ReaperDbTransactionMode mode, ReaperDbTransaction **out, ReaperDbError *e) {
    const char *sql; ReaperDbTransaction *tx; int rc; reset_error(e); if (!db_valid(db)) return error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "connection is closed"); if (!out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "transaction output is required"); *out = NULL;
    if (db->transaction) return error(e, REAPER_DB_STATE_ERROR, SQLITE_MISUSE, "transaction already active");
    sql = mode == REAPER_DB_TRANSACTION_DEFERRED ? "BEGIN DEFERRED" : mode == REAPER_DB_TRANSACTION_IMMEDIATE ? "BEGIN IMMEDIATE" : mode == REAPER_DB_TRANSACTION_EXCLUSIVE ? "BEGIN EXCLUSIVE" : NULL;
    if (!sql) { return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "unknown transaction mode"); }
    tx = (ReaperDbTransaction *)calloc(1, sizeof *tx);
    if (!tx) return error(e, REAPER_DB_OUT_OF_MEMORY, SQLITE_NOMEM, "allocate transaction");
    db->transaction_command = true;
    rc = sqlite3_exec(db->raw, sql, NULL, NULL, NULL);
    db->transaction_command = false;
    if (rc != SQLITE_OK) { free(tx); return sql_error(db, e, rc, "begin transaction"); }
    tx->db = db; tx->active = true; db->transaction = true; *out = tx; return REAPER_DB_OK;
}
static ReaperDbStatus finish_tx(ReaperDbTransaction **p, bool commit, ReaperDbError *e) {
    ReaperDbTransaction *tx; int rc; reset_error(e); if (!p || !*p || !(*p)->active || !db_valid((*p)->db)) return error(e, REAPER_DB_CLOSED, SQLITE_MISUSE, "active transaction is required"); tx = *p;
    tx->db->transaction_command = true;
    rc = sqlite3_exec(tx->db->raw, commit ? "COMMIT" : "ROLLBACK", NULL, NULL, NULL);
    tx->db->transaction_command = false;
    if (rc != SQLITE_OK) return sql_error(tx->db, e, rc, commit ? "commit transaction" : "rollback transaction");
    tx->db->transaction = false; tx->active = false; free(tx); *p = NULL; return REAPER_DB_OK;
}
ReaperDbStatus reaper_db_transaction_commit(ReaperDbTransaction **p, ReaperDbError *e) { return finish_tx(p, true, e); }
ReaperDbStatus reaper_db_transaction_rollback(ReaperDbTransaction **p, ReaperDbError *e) { return finish_tx(p, false, e); }
ReaperDbStatus reaper_db_transaction_destroy(ReaperDbTransaction **p, ReaperDbError *e) { if (!p || !*p) { reset_error(e); return REAPER_DB_OK; } return finish_tx(p, false, e); }
size_t reaper_db_row_column_count(const ReaperDbRow *r) { return r ? r->count : 0; }
const char *reaper_db_row_column_name(const ReaperDbRow *r, size_t i) { return r && i < r->count ? r->names[i] : NULL; }
ReaperDbStatus reaper_db_row_find_column(const ReaperDbRow *r, const char *name, size_t *index, ReaperDbError *e) {
    size_t i; reset_error(e); if (!r || !name || !index) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "row, name, and index output are required");
    for (i = 0; i < r->count; ++i) { const unsigned char *a = (const unsigned char *)r->names[i], *b = (const unsigned char *)name; while (*a && *b && ((*a | 32u) == (*b | 32u))) { ++a; ++b; } if (!*a && !*b) { *index = i; return REAPER_DB_OK; } }
    return error(e, REAPER_DB_BOUNDS_ERROR, SQLITE_RANGE, "column name not found");
}
ReaperDbValueType reaper_db_row_value_type(const ReaperDbRow *r, size_t i) { return r && i < r->count ? r->values[i].type : REAPER_DB_VALUE_NULL; }
static ReaperDbStatus row_check(const ReaperDbRow *r, size_t i, ReaperDbValueType t, ReaperDbError *e) { if (!r || i >= r->count) return error(e, REAPER_DB_BOUNDS_ERROR, SQLITE_RANGE, "column index is out of range"); if (r->values[i].type != t) return error(e, REAPER_DB_TYPE_MISMATCH, SQLITE_MISMATCH, "column type does not match requested type"); return REAPER_DB_OK; }
ReaperDbStatus reaper_db_row_get_int64(const ReaperDbRow *r, size_t i, int64_t *out, ReaperDbError *e) { ReaperDbStatus st; reset_error(e); if (!out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "integer output is required"); st = row_check(r, i, REAPER_DB_VALUE_INT64, e); if (st != REAPER_DB_OK) return st; *out = r->values[i].as.int64_value; return REAPER_DB_OK; }
ReaperDbStatus reaper_db_row_get_float64(const ReaperDbRow *r, size_t i, double *out, ReaperDbError *e) { ReaperDbStatus st; reset_error(e); if (!out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "float output is required"); st = row_check(r, i, REAPER_DB_VALUE_FLOAT64, e); if (st != REAPER_DB_OK) return st; *out = r->values[i].as.float64_value; return REAPER_DB_OK; }
static ReaperDbStatus row_bytes(const ReaperDbRow *r, size_t i, ReaperDbValueType t, const uint8_t **data, size_t *n, ReaperDbError *e) { ReaperDbStatus st; if (!data || !n) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "byte outputs are required"); st = row_check(r, i, t, e); if (st != REAPER_DB_OK) return st; *data = r->values[i].as.bytes.data; *n = r->values[i].as.bytes.length; return REAPER_DB_OK; }
ReaperDbStatus reaper_db_row_get_text(const ReaperDbRow *r, size_t i, const uint8_t **d, size_t *n, ReaperDbError *e) { reset_error(e); return row_bytes(r, i, REAPER_DB_VALUE_TEXT, d, n, e); }
ReaperDbStatus reaper_db_row_get_blob(const ReaperDbRow *r, size_t i, const uint8_t **d, size_t *n, ReaperDbError *e) { reset_error(e); return row_bytes(r, i, REAPER_DB_VALUE_BLOB, d, n, e); }
ReaperDbStatus reaper_db_row_is_null(const ReaperDbRow *r, size_t i, bool *out, ReaperDbError *e) { reset_error(e); if (!out) return error(e, REAPER_DB_INVALID_ARGUMENT, SQLITE_MISUSE, "null output is required"); if (!r || i >= r->count) return error(e, REAPER_DB_BOUNDS_ERROR, SQLITE_RANGE, "column index is out of range"); *out = r->values[i].type == REAPER_DB_VALUE_NULL; return REAPER_DB_OK; }
