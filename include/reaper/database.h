#ifndef REAPER_DATABASE_H
#define REAPER_DATABASE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DATABASE_ABI_VERSION UINT32_C(1)
#define REAPER_DATABASE_ERROR_MESSAGE_CAPACITY 256u

typedef struct ReaperDb ReaperDb;
typedef struct ReaperDbStmt ReaperDbStmt;
typedef struct ReaperDbTransaction ReaperDbTransaction;
typedef struct ReaperDbRow ReaperDbRow;

typedef enum ReaperDbStatus {
    REAPER_DB_OK = 0,
    REAPER_DB_INVALID_ARGUMENT = 1,
    REAPER_DB_OUT_OF_MEMORY = 2,
    REAPER_DB_CLOSED = 3,
    REAPER_DB_BUSY = 4,
    REAPER_DB_SQLITE_ERROR = 5,
    REAPER_DB_TYPE_MISMATCH = 6,
    REAPER_DB_BOUNDS_ERROR = 7,
    REAPER_DB_STATE_ERROR = 8,
    REAPER_DB_INVALID_SQL = 9,
    REAPER_DB_RANGE_ERROR = 10
} ReaperDbStatus;

typedef enum ReaperDbValueType {
    REAPER_DB_VALUE_NULL = 0,
    REAPER_DB_VALUE_INT64 = 1,
    REAPER_DB_VALUE_FLOAT64 = 2,
    REAPER_DB_VALUE_TEXT = 3,
    REAPER_DB_VALUE_BLOB = 4
} ReaperDbValueType;

typedef enum ReaperDbTransactionMode {
    REAPER_DB_TRANSACTION_DEFERRED = 0,
    REAPER_DB_TRANSACTION_IMMEDIATE = 1,
    REAPER_DB_TRANSACTION_EXCLUSIVE = 2
} ReaperDbTransactionMode;

typedef struct ReaperDbError {
    ReaperDbStatus status;
    int32_t sqlite_code;
    char message[REAPER_DATABASE_ERROR_MESSAGE_CAPACITY];
} ReaperDbError;

typedef struct ReaperDbValue {
    ReaperDbValueType type;
    union {
        int64_t int64_value;
        double float64_value;
        struct {
            const uint8_t *data;
            size_t length;
        } bytes;
    } as;
} ReaperDbValue;

uint32_t reaper_database_abi_version(void);
const char *reaper_database_sqlite_version(void);

/* Connections are serialized by the caller. SQLite is opened in FULLMUTEX mode. */
ReaperDbStatus reaper_db_open(const char *utf8_path, ReaperDb **out_db, ReaperDbError *error);
ReaperDbStatus reaper_db_open_readonly(const char *utf8_path, ReaperDb **out_db, ReaperDbError *error);
ReaperDbStatus reaper_db_open_memory(ReaperDb **out_db, ReaperDbError *error);
/* Close refuses to consume a connection while statements or transactions remain active. */
ReaperDbStatus reaper_db_close(ReaperDb **db, ReaperDbError *error);

/* SQL must contain exactly one statement. SQL lengths are UTF-8 byte counts. */
ReaperDbStatus reaper_db_prepare(
    ReaperDb *db, const char *sql, size_t sql_length,
    ReaperDbStmt **out_stmt, ReaperDbError *error);
ReaperDbStatus reaper_db_stmt_bind(
    ReaperDbStmt *stmt, size_t zero_based_index,
    const ReaperDbValue *value, ReaperDbError *error);
ReaperDbStatus reaper_db_stmt_bind_all(
    ReaperDbStmt *stmt, const ReaperDbValue *values,
    size_t value_count, ReaperDbError *error);
/* has_row=false means SQLITE_DONE. Returned rows own copies independent of stmt. */
ReaperDbStatus reaper_db_stmt_step(
    ReaperDbStmt *stmt, ReaperDbRow **out_row,
    bool *has_row, ReaperDbError *error);
ReaperDbStatus reaper_db_stmt_reset(ReaperDbStmt *stmt, ReaperDbError *error);
ReaperDbStatus reaper_db_stmt_clear_bindings(ReaperDbStmt *stmt, ReaperDbError *error);
/* Finalize consumes the statement even when SQLite reports a prior step error. */
ReaperDbStatus reaper_db_stmt_finalize(ReaperDbStmt **stmt, ReaperDbError *error);

/* Execute is for statements whose rows are intentionally discarded. */
ReaperDbStatus reaper_db_execute(
    ReaperDb *db, const char *sql, size_t sql_length,
    const ReaperDbValue *values, size_t value_count,
    int64_t *out_changes, ReaperDbError *error);
int64_t reaper_db_last_insert_rowid(const ReaperDb *db);
int64_t reaper_db_changes(const ReaperDb *db);

ReaperDbStatus reaper_db_transaction_begin(
    ReaperDb *db, ReaperDbTransactionMode mode,
    ReaperDbTransaction **out_transaction, ReaperDbError *error);
ReaperDbStatus reaper_db_transaction_commit(
    ReaperDbTransaction **transaction, ReaperDbError *error);
ReaperDbStatus reaper_db_transaction_rollback(
    ReaperDbTransaction **transaction, ReaperDbError *error);
/* Destroy rolls back an active transaction. On rollback failure the handle remains valid for retry. */
ReaperDbStatus reaper_db_transaction_destroy(
    ReaperDbTransaction **transaction, ReaperDbError *error);

size_t reaper_db_row_column_count(const ReaperDbRow *row);
const char *reaper_db_row_column_name(const ReaperDbRow *row, size_t zero_based_index);
ReaperDbStatus reaper_db_row_find_column(
    const ReaperDbRow *row, const char *name, size_t *out_index, ReaperDbError *error);
ReaperDbValueType reaper_db_row_value_type(const ReaperDbRow *row, size_t zero_based_index);
ReaperDbStatus reaper_db_row_get_int64(
    const ReaperDbRow *row, size_t zero_based_index, int64_t *out_value, ReaperDbError *error);
ReaperDbStatus reaper_db_row_get_float64(
    const ReaperDbRow *row, size_t zero_based_index, double *out_value, ReaperDbError *error);
/* Text/blob bytes are borrowed from row and remain valid until reaper_db_row_free. */
ReaperDbStatus reaper_db_row_get_text(
    const ReaperDbRow *row, size_t zero_based_index,
    const uint8_t **out_data, size_t *out_length, ReaperDbError *error);
ReaperDbStatus reaper_db_row_get_blob(
    const ReaperDbRow *row, size_t zero_based_index,
    const uint8_t **out_data, size_t *out_length, ReaperDbError *error);
ReaperDbStatus reaper_db_row_is_null(
    const ReaperDbRow *row, size_t zero_based_index, bool *out_is_null, ReaperDbError *error);
void reaper_db_row_free(ReaperDbRow **row);

#ifdef __cplusplus
}
#endif
#endif
