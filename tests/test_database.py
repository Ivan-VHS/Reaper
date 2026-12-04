from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.database import (
    DbErrorKind,
    SqlValue,
    open_database,
)
from reaper.result import err, is_err, is_ok, ok


class SQLiteDatabaseTests(unittest.TestCase):
    def setUp(self) -> None:
        opened = open_database(":memory:")
        self.assertTrue(opened.succeeded, opened.error)
        self.connection = opened.value

    def tearDown(self) -> None:
        self.connection.close()

    def test_parameterized_round_trip_preserves_sqlite_value_kinds(self) -> None:
        result = self.connection.query(
            "SELECT ?1 AS id, ?2 AS rating, ?3 AS title, ?4 AS payload, ?5 AS absent",
            [
                SqlValue.int(-42),
                SqlValue.float(1.25),
                SqlValue.text("first\x00second"),
                SqlValue.blob([0, 1, 2, 127, 255]),
                SqlValue.null(),
            ],
        )
        self.assertTrue(result.succeeded, result.error)
        rows = result.value
        self.assertEqual(len(rows), 1)
        row = rows[0]

        self.assertEqual(row.get_int64("id").value, -42)
        self.assertEqual(row.get_by_name("rating").value, SqlValue.float(1.25))
        self.assertEqual(row.get_text("title").value, "first\x00second")
        self.assertEqual(row.get_by_name("payload").value, SqlValue.blob(b"\x00\x01\x02\x7f\xff"))
        self.assertTrue(row.get_by_name("absent").value.is_null())
        self.assertIsNone(row.get_opt_text("absent").value)

    def test_zero_based_public_bind_and_one_based_sqlite_bind(self) -> None:
        prepared = self.connection.prepare("SELECT ?1 AS left_value, ?2 AS right_value")
        self.assertTrue(prepared.succeeded, prepared.error)
        statement = prepared.value
        self.addCleanup(statement.close)

        self.assertTrue(statement.bind(0, "alpha").succeeded)
        self.assertTrue(statement.bind(1, 27).succeeded)
        stepped = statement.step()
        self.assertTrue(stepped.succeeded, stepped.error)
        self.assertEqual(stepped.value.get_text("left_value").value, "alpha")
        self.assertEqual(stepped.value.get_int64("right_value").value, 27)

        self.assertTrue(statement.reset().succeeded)
        self.assertTrue(statement.clear_bindings().succeeded)
        stepped_again = statement.step()
        self.assertTrue(stepped_again.succeeded, stepped_again.error)
        self.assertTrue(stepped_again.value.get(0).value.is_null())

    def test_bind_all_requires_exact_count_and_rejects_unsupported_values(self) -> None:
        prepared = self.connection.prepare("SELECT ?1, ?2")
        statement = prepared.value
        self.addCleanup(statement.close)

        missing = statement.bind_all([1])
        self.assertTrue(missing.succeeded is False)
        self.assertEqual(missing.error.details["kind"], DbErrorKind.BIND.value)

        unsupported = statement.bind(0, {"not": "a SQL value"})
        self.assertFalse(unsupported.succeeded)

        self.assertTrue(statement.bind_sqlite(1, 10).succeeded)
        self.assertTrue(statement.bind_sqlite(2, 20).succeeded)
        result = statement.step()
        self.assertTrue(result.succeeded)
        self.assertEqual(result.value.get(0).value, SqlValue.int(10))
        self.assertEqual(result.value.get(1).value, SqlValue.int(20))

    def test_prepare_rejects_multiple_statements(self) -> None:
        result = self.connection.prepare("SELECT 1; DROP TABLE snapshots")
        self.assertFalse(result.succeeded)
        self.assertEqual(result.error.details["kind"], DbErrorKind.QUERY.value)

    def test_row_accessors_return_decode_errors_instead_of_coercing(self) -> None:
        rows = self.connection.query("SELECT 'text' AS value", [])
        row = rows.value[0]
        self.assertFalse(row.get_int64("value").succeeded)
        self.assertFalse(row.get(2).succeeded)
        self.assertFalse(row.get_by_name("missing").succeeded)

    def test_statement_reset_and_rebind(self) -> None:
        statement = self.connection.prepare("SELECT ?1 AS value").value
        self.addCleanup(statement.close)

        self.assertTrue(statement.bind(0, "first").succeeded)
        first = statement.step()
        self.assertEqual(first.value.get_text("value").value, "first")
        self.assertTrue(statement.reset().succeeded)

        # sqlite3_reset does not clear bindings; the original value remains.
        same = statement.step()
        self.assertEqual(same.value.get_text("value").value, "first")
        self.assertTrue(statement.reset().succeeded)
        self.assertTrue(statement.clear_bindings().succeeded)
        null_value = statement.step()
        self.assertTrue(null_value.value.get(0).value.is_null())

    def test_transaction_commits_ok_and_rolls_back_err(self) -> None:
        self.assertTrue(self.connection.exec(
            "CREATE TABLE items (id INTEGER PRIMARY KEY, name TEXT NOT NULL)", []
        ).succeeded)

        def commit_body(tx):
            inserted = tx.exec("INSERT INTO items (name) VALUES (?1)", ["persisted"])
            self.assertTrue(inserted.succeeded, inserted.error)
            return ok("committed")

        committed = self.connection.transaction(commit_body, immediate=True)
        self.assertTrue(committed.succeeded, committed.error)
        self.assertEqual(committed.value, "committed")

        def rollback_body(tx):
            inserted = tx.exec("INSERT INTO items (name) VALUES (?1)", ["discarded"])
            self.assertTrue(inserted.succeeded, inserted.error)
            return err("APP-ROLLBACK", "intentional failure")

        rolled_back = self.connection.transaction(rollback_body)
        self.assertTrue(is_err(rolled_back))
        rows = self.connection.query("SELECT name FROM items ORDER BY id", []).value
        self.assertEqual([row.get_text("name").value for row in rows], ["persisted"])

    def test_transaction_rolls_back_when_callback_raises(self) -> None:
        self.connection.exec("CREATE TABLE entries (value INTEGER)", [])

        def failing(tx):
            tx.exec("INSERT INTO entries (value) VALUES (1)", [])
            raise RuntimeError("simulated callback failure")

        result = self.connection.transaction(failing)
        self.assertFalse(result.succeeded)
        count = self.connection.query("SELECT COUNT(*) AS count FROM entries", []).value[0]
        self.assertEqual(count.get_int64("count").value, 0)

    def test_manual_transaction_commit_and_nested_transaction_rejection(self) -> None:
        self.connection.exec("CREATE TABLE manual (value TEXT)", [])
        opened = self.connection.begin_transaction(immediate=True)
        self.assertTrue(opened.succeeded, opened.error)
        transaction = opened.value
        self.assertFalse(self.connection.begin_transaction().succeeded)
        self.assertTrue(transaction.exec("INSERT INTO manual VALUES (?1)", ["manual-commit"]).succeeded)
        self.assertTrue(transaction.commit().succeeded)
        self.assertEqual(
            self.connection.query("SELECT value FROM manual", []).value[0].get_text("value").value,
            "manual-commit",
        )

    def test_connection_close_finalizes_live_statements_and_is_idempotent(self) -> None:
        statement = self.connection.prepare("SELECT 1").value
        closed = self.connection.close()
        self.assertTrue(closed.succeeded, closed.error)
        self.assertTrue(statement.closed)
        self.assertTrue(self.connection.close().succeeded)
        self.assertFalse(statement.step().succeeded)

    def test_read_only_open_rejects_writes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = str(Path(directory) / "readonly.sqlite")
            created = open_database(path)
            self.assertTrue(created.succeeded, created.error)
            created.value.exec("CREATE TABLE records (value TEXT)", [])
            created.value.close()

            readonly = open_database(path, read_only=True, create=False)
            self.assertTrue(readonly.succeeded, readonly.error)
            try:
                self.assertTrue(readonly.value.query("SELECT name FROM sqlite_master", []).succeeded)
                self.assertFalse(readonly.value.exec("INSERT INTO records VALUES ('no')", []).succeeded)
            finally:
                readonly.value.close()

    def test_open_flags_reject_contradictory_modes(self) -> None:
        result = open_database(":memory:", flags=2 | 1 | 4)
        self.assertFalse(result.succeeded)

    def test_sqlite_metadata_lists_the_bound_c_abi_symbols(self) -> None:
        from reaper.database import database_info, database_symbols

        info = database_info()
        self.assertEqual(info["abi"], "libsqlite3")
        self.assertEqual(info["public_parameter_index_base"], 0)
        self.assertEqual(info["sqlite_parameter_index_base"], 1)
        for symbol in (
            "sqlite3_open_v2", "sqlite3_close_v2", "sqlite3_prepare_v2",
            "sqlite3_bind_text", "sqlite3_bind_blob", "sqlite3_step",
            "sqlite3_column_text", "sqlite3_finalize", "sqlite3_changes",
        ):
            self.assertIn(symbol, database_symbols())


if __name__ == "__main__":
    unittest.main()
