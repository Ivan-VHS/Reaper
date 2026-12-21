#include "reaper/database.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperDbStatus execute(ReaperDb *db, const char *sql,
                              const ReaperDbValue *values, size_t count,
                              int64_t *changes, ReaperDbError *error) {
    return reaper_db_execute(db, sql, strlen(sql), values, count, changes, error);
}

static void expect_ok(ReaperDbStatus status, const ReaperDbError *error) {
    if (status != REAPER_DB_OK) {
        fprintf(stderr, "database status=%d sqlite=%d message=%s\n",
                (int)status, error != NULL ? error->sqlite_code : 0,
                error != NULL ? error->message : "(no error)");
    }
    assert(status == REAPER_DB_OK);
}

int main(void) {
    ReaperDb *db = NULL;
    ReaperDbStmt *stmt = NULL;
    ReaperDbTransaction *transaction = NULL;
    ReaperDbRow *row = NULL;
    ReaperDbError error;
    bool has_row = false;
    int64_t integer = 0;
    double real = 0.0;
    size_t index = 0u;
    const uint8_t *bytes = NULL;
    size_t byte_count = 0u;
    const char text[] = "quote ' ; DROP TABLE records; — native";
    const uint8_t blob[] = {0x00u, 0x01u, 0x7fu, 0xffu};
    ReaperDbValue insert_values[5] = {
        {.type = REAPER_DB_VALUE_INT64, .as.int64_value = 42},
        {.type = REAPER_DB_VALUE_TEXT, .as.bytes = {(const uint8_t *)text, sizeof text - 1u}},
        {.type = REAPER_DB_VALUE_BLOB, .as.bytes = {blob, sizeof blob}},
        {.type = REAPER_DB_VALUE_FLOAT64, .as.float64_value = 3.25},
        {.type = REAPER_DB_VALUE_NULL}
    };

    assert(reaper_database_abi_version() == REAPER_DATABASE_ABI_VERSION);
    assert(reaper_database_sqlite_version() != NULL);
    expect_ok(reaper_db_open_memory(&db, &error), &error);
    expect_ok(execute(db,
        "CREATE TABLE records (id INTEGER PRIMARY KEY, label TEXT NOT NULL, payload BLOB, ratio REAL, optional_value TEXT)",
        NULL, 0u, NULL, &error), &error);
    /* Transaction state is managed only through the transaction API. */
    assert(execute(db, "BEGIN", NULL, 0u, NULL, &error) == REAPER_DB_SQLITE_ERROR);

    expect_ok(reaper_db_transaction_begin(db, REAPER_DB_TRANSACTION_IMMEDIATE,
                                          &transaction, &error), &error);
    expect_ok(reaper_db_prepare(db,
        "INSERT INTO records (id, label, payload, ratio, optional_value) VALUES (?1, ?2, ?3, ?4, ?5)",
        strlen("INSERT INTO records (id, label, payload, ratio, optional_value) VALUES (?1, ?2, ?3, ?4, ?5)"),
        &stmt, &error), &error);
    assert(reaper_db_close(&db, &error) == REAPER_DB_BUSY);
    assert(db != NULL);
    expect_ok(reaper_db_stmt_bind_all(stmt, insert_values, 5u, &error), &error);
    expect_ok(reaper_db_stmt_step(stmt, &row, &has_row, &error), &error);
    assert(!has_row && row == NULL);
    expect_ok(reaper_db_stmt_finalize(&stmt, &error), &error);
    expect_ok(reaper_db_transaction_commit(&transaction, &error), &error);
    assert(transaction == NULL);

    expect_ok(reaper_db_prepare(db,
        "SELECT id, label, payload, ratio, optional_value FROM records WHERE id = ?1",
        strlen("SELECT id, label, payload, ratio, optional_value FROM records WHERE id = ?1"),
        &stmt, &error), &error);
    {
        ReaperDbValue id = {.type = REAPER_DB_VALUE_INT64, .as.int64_value = 42};
        expect_ok(reaper_db_stmt_bind(stmt, 0u, &id, &error), &error);
        assert(reaper_db_stmt_bind(stmt, 1u, &id, &error) == REAPER_DB_BOUNDS_ERROR);
    }
    expect_ok(reaper_db_stmt_step(stmt, &row, &has_row, &error), &error);
    assert(has_row && row != NULL);
    assert(reaper_db_row_column_count(row) == 5u);
    assert(strcmp(reaper_db_row_column_name(row, 1u), "label") == 0);
    expect_ok(reaper_db_row_find_column(row, "LABEL", &index, &error), &error);
    assert(index == 1u);
    expect_ok(reaper_db_row_get_int64(row, 0u, &integer, &error), &error);
    assert(integer == 42);
    assert(reaper_db_row_get_int64(row, 1u, &integer, &error) == REAPER_DB_TYPE_MISMATCH);
    assert(reaper_db_row_get_int64(row, 5u, &integer, NULL) == REAPER_DB_BOUNDS_ERROR);
    expect_ok(reaper_db_row_get_text(row, 1u, &bytes, &byte_count, &error), &error);
    assert(byte_count == sizeof text - 1u && memcmp(bytes, text, byte_count) == 0);
    expect_ok(reaper_db_row_get_blob(row, 2u, &bytes, &byte_count, &error), &error);
    assert(byte_count == sizeof blob && memcmp(bytes, blob, byte_count) == 0);
    expect_ok(reaper_db_row_get_float64(row, 3u, &real, &error), &error);
    assert(real == 3.25);
    {
        bool is_null = false;
        expect_ok(reaper_db_row_is_null(row, 4u, &is_null, &error), &error);
        assert(is_null);
    }
    expect_ok(reaper_db_stmt_finalize(&stmt, &error), &error);
    /* The row owns copied data, so it remains readable after finalize. */
    expect_ok(reaper_db_row_get_text(row, 1u, &bytes, &byte_count, &error), &error);
    assert(byte_count == sizeof text - 1u && memcmp(bytes, text, byte_count) == 0);
    reaper_db_row_free(&row);

    /* A dropped active transaction is rolled back by transaction_destroy. */
    expect_ok(reaper_db_transaction_begin(db, REAPER_DB_TRANSACTION_DEFERRED,
                                          &transaction, &error), &error);
    expect_ok(execute(db, "INSERT INTO records (id, label) VALUES (99, 'temporary')",
                      NULL, 0u, NULL, &error), &error);
    expect_ok(reaper_db_transaction_destroy(&transaction, &error), &error);
    assert(transaction == NULL);

    expect_ok(reaper_db_prepare(db, "SELECT COUNT(*) FROM records", strlen("SELECT COUNT(*) FROM records"),
                                &stmt, &error), &error);
    expect_ok(reaper_db_stmt_step(stmt, &row, &has_row, &error), &error);
    assert(has_row);
    expect_ok(reaper_db_row_get_int64(row, 0u, &integer, &error), &error);
    assert(integer == 1);
    reaper_db_row_free(&row);
    expect_ok(reaper_db_stmt_finalize(&stmt, &error), &error);

    /* An empty BLOB remains BLOB, rather than being coerced to SQL NULL. */
    expect_ok(reaper_db_prepare(db, "SELECT ?1 AS empty_blob", strlen("SELECT ?1 AS empty_blob"),
                                &stmt, &error), &error);
    {
        ReaperDbValue empty = {.type = REAPER_DB_VALUE_BLOB, .as.bytes = {NULL, 0u}};
        expect_ok(reaper_db_stmt_bind(stmt, 0u, &empty, &error), &error);
    }
    expect_ok(reaper_db_stmt_step(stmt, &row, &has_row, &error), &error);
    assert(has_row && reaper_db_row_value_type(row, 0u) == REAPER_DB_VALUE_BLOB);
    expect_ok(reaper_db_row_get_blob(row, 0u, &bytes, &byte_count, &error), &error);
    assert(byte_count == 0u && bytes != NULL);
    reaper_db_row_free(&row);
    expect_ok(reaper_db_stmt_finalize(&stmt, &error), &error);

    /* Multi-statement SQL is rejected instead of silently ignoring its tail. */
    assert(reaper_db_prepare(db, "SELECT 1; SELECT 2", strlen("SELECT 1; SELECT 2"),
                             &stmt, &error) == REAPER_DB_INVALID_SQL);
    assert(stmt == NULL);

    /* SQL failures surface as structured SQLite errors. */
    assert(execute(db, "INSERT INTO missing_table VALUES (1)", NULL, 0u,
                   NULL, &error) == REAPER_DB_SQLITE_ERROR);
    assert(error.sqlite_code != 0 && error.message[0] != '\0');

    expect_ok(reaper_db_close(&db, &error), &error);
    assert(db == NULL);
    puts("reaper database tests passed");
    return 0;
}
