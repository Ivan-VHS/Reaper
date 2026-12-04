"""Typed, resource-safe SQLite C ABI adapter for Reaper.

The adapter uses an explicit libsqlite3 ABI binding. It intentionally keeps
sqlite3 pointers private and exposes opaque Connection/Statement objects.
All public database operations return Reaper ResultValue instances.
"""
from __future__ import annotations

import ctypes
import ctypes.util
import math
import os
import sys
import threading
import weakref
from dataclasses import dataclass
from enum import Enum
from pathlib import Path
from typing import Any, Callable, Iterable

from .result import ResultValue, err, ok


SQLITE_OK = 0
SQLITE_ERROR = 1
SQLITE_BUSY = 5
SQLITE_LOCKED = 6
SQLITE_ROW = 100
SQLITE_DONE = 101

SQLITE_INTEGER = 1
SQLITE_FLOAT = 2
SQLITE_TEXT = 3
SQLITE_BLOB = 4
SQLITE_NULL = 5

SQLITE_OPEN_READONLY = 0x00000001
SQLITE_OPEN_READWRITE = 0x00000002
SQLITE_OPEN_CREATE = 0x00000004
SQLITE_OPEN_URI = 0x00000040
SQLITE_OPEN_FULLMUTEX = 0x00010000

# C's (sqlite3_destructor_type)-1: SQLite copies transient strings/blobs
# before the bind function returns, so Python-owned buffers may be released.
SQLITE_TRANSIENT_PTR = ctypes.c_void_p(-1)

MAX_SQL_BYTES = 1024 * 1024
MAX_BIND_VALUE_BYTES = 16 * 1024 * 1024
MAX_COLUMN_BYTES = 16 * 1024 * 1024
MAX_RESULT_ROWS = 100_000
MAX_RESULT_BYTES = 64 * 1024 * 1024
MAX_COLUMNS = 4096
DEFAULT_BUSY_TIMEOUT_MS = 5_000


class DbErrorKind(str, Enum):
    CONNECTION = "Connection"
    QUERY = "Query"
    BIND = "Bind"
    TRANSACTION = "Transaction"
    DECODE = "Decode"
    CLOSED = "Closed"


@dataclass(frozen=True, slots=True)
class DbError:
    kind: DbErrorKind
    code: int
    message: str
    sql: str | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "kind": self.kind.value,
            "code": int(self.code),
            "message": self.message,
            "sql": self.sql,
        }


class SqlValueKind(str, Enum):
    NULL = "Null"
    INT = "Int"
    FLOAT = "Float"
    TEXT = "Text"
    BLOB = "Blob"


@dataclass(frozen=True, slots=True)
class SqlValue:
    kind: SqlValueKind
    value: None | int | float | str | bytes = None

    @classmethod
    def null(cls) -> "SqlValue":
        return cls(SqlValueKind.NULL, None)

    @classmethod
    def int(cls, value: int) -> "SqlValue":
        if isinstance(value, bool) or not isinstance(value, int):
            raise TypeError("SqlValue.Int requires an integer (not bool)")
        if not -(1 << 63) <= value <= (1 << 63) - 1:
            raise ValueError("SqlValue.Int must fit signed Int64")
        return cls(SqlValueKind.INT, value)

    @classmethod
    def float(cls, value: int | float) -> "SqlValue":
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise TypeError("SqlValue.Float requires a real number")
        number = float(value)
        if not math.isfinite(number):
            raise ValueError("SqlValue.Float must be finite")
        return cls(SqlValueKind.FLOAT, number)

    @classmethod
    def text(cls, value: str) -> "SqlValue":
        if not isinstance(value, str):
            raise TypeError("SqlValue.Text requires text")
        encoded = value.encode("utf-8")
        if len(encoded) > MAX_BIND_VALUE_BYTES:
            raise ValueError(f"SQL text value exceeds {MAX_BIND_VALUE_BYTES} bytes")
        return cls(SqlValueKind.TEXT, value)

    @classmethod
    def blob(cls, value: bytes | bytearray | memoryview | list[int] | tuple[int, ...]) -> "SqlValue":
        if isinstance(value, (list, tuple)):
            if len(value) > MAX_BIND_VALUE_BYTES:
                raise ValueError(f"SQL blob value exceeds {MAX_BIND_VALUE_BYTES} bytes")
            if any(isinstance(item, bool) or not isinstance(item, int) or item < 0 or item > 255 for item in value):
                raise TypeError("SqlValue.Blob byte arrays must contain only UInt8 integers")
            payload = bytes(value)
        elif isinstance(value, (bytes, bytearray, memoryview)):
            payload = bytes(value)
        else:
            raise TypeError("SqlValue.Blob requires bytes-like data or an Array<UInt8>")
        if len(payload) > MAX_BIND_VALUE_BYTES:
            raise ValueError(f"SQL blob value exceeds {MAX_BIND_VALUE_BYTES} bytes")
        return cls(SqlValueKind.BLOB, payload)

    def type_name(self) -> str:
        return self.kind.value

    @classmethod
    def coerce(cls, value: Any) -> "SqlValue":
        if isinstance(value, cls):
            return value
        if value is None:
            return cls.null()
        if isinstance(value, bool):
            raise TypeError("SQL parameters do not implicitly convert bool; use SqlValue.Int(0 or 1)")
        if isinstance(value, int):
            return cls.int(value)
        if isinstance(value, float):
            return cls.float(value)
        if isinstance(value, str):
            return cls.text(value)
        if isinstance(value, (bytes, bytearray, memoryview)):
            return cls.blob(value)
        raise TypeError(f"unsupported SQL parameter type: {type(value).__name__}")

    def as_int(self) -> ResultValue:
        if self.kind is SqlValueKind.INT:
            return ok(self.value)
        return _decode_error("SQL value is not an integer")

    def as_float(self) -> ResultValue:
        if self.kind is SqlValueKind.FLOAT:
            return ok(self.value)
        return _decode_error("SQL value is not a floating-point number")

    def as_text(self) -> ResultValue:
        if self.kind is SqlValueKind.TEXT:
            return ok(self.value)
        return _decode_error("SQL value is not text")

    def as_blob(self) -> ResultValue:
        if self.kind is SqlValueKind.BLOB:
            return ok(self.value)
        return _decode_error("SQL value is not a blob")

    def is_null(self) -> bool:
        return self.kind is SqlValueKind.NULL


@dataclass(frozen=True, slots=True)
class Row:
    columns: tuple[str, ...]
    values: tuple[SqlValue, ...]

    def get(self, index: int) -> ResultValue:
        if isinstance(index, bool) or not isinstance(index, int):
            return _decode_error("column index must be an integer")
        if index < 0 or index >= len(self.values):
            return _decode_error(f"column index {index} is outside 0..{len(self.values) - 1}")
        return ok(self.values[index])

    def get_by_name(self, name: str) -> ResultValue:
        if not isinstance(name, str):
            return _decode_error("column name must be text")
        try:
            return ok(self.values[self.columns.index(name)])
        except ValueError:
            return _decode_error(f"column not found: {name}")

    def get_text(self, name: str) -> ResultValue:
        value = self.get_by_name(name)
        if not value.succeeded:
            return value
        return value.value.as_text()

    def get_int64(self, name: str) -> ResultValue:
        value = self.get_by_name(name)
        if not value.succeeded:
            return value
        return value.value.as_int()

    def get_opt_text(self, name: str) -> ResultValue:
        value = self.get_by_name(name)
        if not value.succeeded:
            return value
        sql_value: SqlValue = value.value
        if sql_value.is_null():
            return ok(None)
        return sql_value.as_text()

    def as_dict(self) -> dict[str, SqlValue]:
        result: dict[str, SqlValue] = {}
        for name, value in zip(self.columns, self.values):
            if name not in result:
                result[name] = value
        return result


def _decode_error(message: str) -> ResultValue:
    return err("DB-DECODE", message, {"kind": DbErrorKind.DECODE.value})


def _failure(error: DbError) -> ResultValue:
    code = "DB-" + error.kind.value.upper()
    return err(code, error.message, error.as_dict())


class _DbFailure(Exception):
    def __init__(self, error: DbError):
        super().__init__(error.message)
        self.error = error


def _integer(value: Any, label: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise _DbFailure(DbError(DbErrorKind.BIND, 0, f"{label} must be an integer"))
    if value < minimum or value > maximum:
        raise _DbFailure(DbError(DbErrorKind.BIND, 0, f"{label} is outside [{minimum}, {maximum}]"))
    return value


class _SQLiteApi:
    """One loaded libsqlite3 handle with fixed, checked C prototypes."""

    def __init__(self, library_path: str | os.PathLike[str] | None = None):
        candidates: list[str] = []
        if library_path is not None:
            if not isinstance(library_path, (str, os.PathLike)):
                raise TypeError("SQLite library path must be text or path-like")
            candidates.append(os.fspath(library_path))
        else:
            located = ctypes.util.find_library("sqlite3")
            if located:
                candidates.append(located)
            candidates.extend(
                ["sqlite3.dll", "winsqlite3.dll"] if os.name == "nt"
                else ["libsqlite3.so.0", "libsqlite3.so", "libsqlite3.dylib", "sqlite3"]
            )

        last_error: OSError | None = None
        self.handle = None
        self.path = ""
        attempted: set[str] = set()
        for candidate in candidates:
            if candidate in attempted:
                continue
            attempted.add(candidate)
            try:
                self.handle = ctypes.CDLL(candidate)
                self.path = candidate
                break
            except OSError as error:
                last_error = error
        if self.handle is None:
            message = "libsqlite3 could not be loaded"
            if last_error is not None:
                message += f": {last_error}"
            raise OSError(message)

        void_p = ctypes.c_void_p
        int32 = ctypes.c_int
        int64 = ctypes.c_int64
        double = ctypes.c_double
        cchar_p = ctypes.c_char_p
        self.open_v2 = self._bind("sqlite3_open_v2", int32, [cchar_p, ctypes.POINTER(void_p), int32, cchar_p])
        self.close_v2 = self._bind("sqlite3_close_v2", int32, [void_p])
        self.prepare_v2 = self._bind(
            "sqlite3_prepare_v2",
            int32,
            [void_p, cchar_p, int32, ctypes.POINTER(void_p), ctypes.POINTER(void_p)],
        )
        self.finalize = self._bind("sqlite3_finalize", int32, [void_p])
        self.reset = self._bind("sqlite3_reset", int32, [void_p])
        self.clear_bindings = self._bind("sqlite3_clear_bindings", int32, [void_p])
        self.step = self._bind("sqlite3_step", int32, [void_p])
        self.changes = self._bind("sqlite3_changes", int32, [void_p])
        self.errmsg = self._bind("sqlite3_errmsg", cchar_p, [void_p])
        self.errstr = self._bind("sqlite3_errstr", cchar_p, [int32])
        self.extended_result_codes = self._bind("sqlite3_extended_result_codes", int32, [void_p, int32])
        self.busy_timeout = self._bind("sqlite3_busy_timeout", int32, [void_p, int32])
        self.bind_parameter_count = self._bind("sqlite3_bind_parameter_count", int32, [void_p])
        self.bind_int64 = self._bind("sqlite3_bind_int64", int32, [void_p, int32, int64])
        self.bind_double = self._bind("sqlite3_bind_double", int32, [void_p, int32, double])
        self.bind_null = self._bind("sqlite3_bind_null", int32, [void_p, int32])
        self.bind_text = self._bind("sqlite3_bind_text", int32, [void_p, int32, void_p, int32, void_p])
        self.bind_blob = self._bind("sqlite3_bind_blob", int32, [void_p, int32, void_p, int32, void_p])
        self.column_count = self._bind("sqlite3_column_count", int32, [void_p])
        self.column_name = self._bind("sqlite3_column_name", cchar_p, [void_p, int32])
        self.column_type = self._bind("sqlite3_column_type", int32, [void_p, int32])
        self.column_int64 = self._bind("sqlite3_column_int64", int64, [void_p, int32])
        self.column_double = self._bind("sqlite3_column_double", double, [void_p, int32])
        self.column_text = self._bind("sqlite3_column_text", void_p, [void_p, int32])
        self.column_bytes = self._bind("sqlite3_column_bytes", int32, [void_p, int32])
        self.column_blob = self._bind("sqlite3_column_blob", void_p, [void_p, int32])

    def _bind(self, name: str, result_type: Any, argument_types: list[Any]) -> Any:
        try:
            function = getattr(self.handle, name)
        except AttributeError as error:
            raise OSError(f"SQLite library is missing required symbol {name}") from error
        function.restype = result_type
        function.argtypes = argument_types
        return function


_DEFAULT_API: _SQLiteApi | None = None
_DEFAULT_API_LOCK = threading.Lock()


def _load_api(library_path: str | os.PathLike[str] | None = None) -> _SQLiteApi:
    global _DEFAULT_API
    if library_path is not None:
        return _SQLiteApi(library_path)
    with _DEFAULT_API_LOCK:
        if _DEFAULT_API is None:
            _DEFAULT_API = _SQLiteApi()
        return _DEFAULT_API


class Connection:
    """Opaque SQLite connection; every operation checks lifetime and owns statements."""

    def __init__(self, api: _SQLiteApi, raw: ctypes.c_void_p, path: str):
        self._api = api
        self._raw = raw
        self.path = path
        self.closed = False
        self._lock = threading.RLock()
        self._statements: weakref.WeakSet[Statement] = weakref.WeakSet()
        self._active_transaction: Transaction | None = None

    def _error(self, kind: DbErrorKind, code: int, sql: str | None = None, message: str | None = None) -> DbError:
        if message is None:
            raw_message = self._api.errmsg(self._raw) if self._raw else self._api.errstr(code)
            message = raw_message.decode("utf-8", errors="replace") if raw_message else f"SQLite error {code}"
        return DbError(kind, int(code), message, sql)

    def _ensure_open(self) -> None:
        if self.closed or not self._raw:
            raise _DbFailure(DbError(DbErrorKind.CLOSED, 0, "database connection is closed"))

    def _check_transaction(self, transaction: "Transaction | None") -> None:
        if self._active_transaction is not None:
            if transaction is not self._active_transaction or transaction.finished:
                raise _DbFailure(DbError(
                    DbErrorKind.TRANSACTION, 0,
                    "an explicit transaction is active; use its Transaction handle",
                ))
        elif transaction is not None:
            raise _DbFailure(DbError(DbErrorKind.TRANSACTION, 0, "transaction is no longer active"))

    def _prepare_raw(self, sql: str) -> ctypes.c_void_p:
        self._ensure_open()
        if not isinstance(sql, str) or not sql.strip():
            raise _DbFailure(DbError(DbErrorKind.QUERY, 0, "SQL must be non-empty text", sql if isinstance(sql, str) else None))
        try:
            encoded = sql.encode("utf-8")
        except UnicodeEncodeError as error:
            raise _DbFailure(DbError(DbErrorKind.QUERY, 0, f"SQL is not valid UTF-8: {error}", sql)) from error
        if b"\0" in encoded:
            raise _DbFailure(DbError(DbErrorKind.QUERY, 0, "SQL must not contain NUL bytes", sql))
        if len(encoded) > MAX_SQL_BYTES:
            raise _DbFailure(DbError(DbErrorKind.QUERY, 0, f"SQL exceeds {MAX_SQL_BYTES} bytes", sql))

        sql_buffer = ctypes.create_string_buffer(encoded + b"\0")
        raw_stmt = ctypes.c_void_p()
        tail = ctypes.c_void_p()
        code = self._api.prepare_v2(
            self._raw,
            ctypes.cast(sql_buffer, ctypes.c_char_p),
            len(encoded),
            ctypes.byref(raw_stmt),
            ctypes.byref(tail),
        )
        if code != SQLITE_OK:
            if raw_stmt:
                self._api.finalize(raw_stmt)
            raise _DbFailure(self._error(DbErrorKind.QUERY, code, sql))
        if not raw_stmt:
            raise _DbFailure(DbError(DbErrorKind.QUERY, SQLITE_ERROR, "SQL contains no executable statement", sql))

        if tail.value:
            consumed = tail.value - ctypes.addressof(sql_buffer)
            remainder = encoded[max(0, consumed):]
            if remainder.strip():
                self._api.finalize(raw_stmt)
                raise _DbFailure(DbError(
                    DbErrorKind.QUERY, SQLITE_ERROR,
                    "multiple SQL statements are not accepted by prepare(); execute them separately",
                    sql,
                ))
        return raw_stmt

    def _prepare(self, sql: str, transaction: "Transaction | None" = None) -> ResultValue:
        try:
            with self._lock:
                self._ensure_open()
                self._check_transaction(transaction)
                raw_stmt = self._prepare_raw(sql)
                return ok(Statement(self, raw_stmt, sql, transaction))
        except _DbFailure as failure:
            return _failure(failure.error)

    def prepare(self, sql: str) -> ResultValue:
        return self._prepare(sql)

    def _execute(self, sql: str, parameters: Iterable[Any] = (), transaction: "Transaction | None" = None) -> ResultValue:
        statement_result = self._prepare(sql, transaction)
        if not statement_result.succeeded:
            return statement_result
        statement: Statement = statement_result.value
        try:
            bound = statement.bind_all(parameters)
            if not bound.succeeded:
                return bound
            return statement.exec()
        finally:
            statement.close()

    def exec(self, sql: str, parameters: Iterable[Any] = ()) -> ResultValue:
        with self._lock:
            try:
                self._check_transaction(None)
            except _DbFailure as failure:
                return _failure(failure.error)
        return self._execute(sql, parameters)

    def query(self, sql: str, parameters: Iterable[Any] = ()) -> ResultValue:
        statement_result = self._prepare(sql)
        if not statement_result.succeeded:
            return statement_result
        statement: Statement = statement_result.value
        try:
            bound = statement.bind_all(parameters)
            if not bound.succeeded:
                return bound
            return statement.query()
        finally:
            statement.close()

    def _execute_control(self, sql: str, kind: DbErrorKind = DbErrorKind.TRANSACTION) -> None:
        raw_stmt = self._prepare_raw(sql)
        try:
            code = self._api.step(raw_stmt)
            if code != SQLITE_DONE:
                raise _DbFailure(self._error(kind, code, sql))
        finally:
            self._api.finalize(raw_stmt)

    def changes(self) -> ResultValue:
        try:
            with self._lock:
                self._ensure_open()
                return ok(int(self._api.changes(self._raw)))
        except _DbFailure as failure:
            return _failure(failure.error)

    def errmsg(self) -> ResultValue:
        try:
            with self._lock:
                self._ensure_open()
                message = self._api.errmsg(self._raw) or b""
                return ok(message.decode("utf-8", errors="replace"))
        except _DbFailure as failure:
            return _failure(failure.error)

    def begin_transaction(self, immediate: bool = False, *, managed: bool = False) -> ResultValue:
        if not isinstance(immediate, bool):
            return _failure(DbError(DbErrorKind.TRANSACTION, 0, "immediate must be boolean"))
        try:
            with self._lock:
                self._ensure_open()
                if self._active_transaction is not None:
                    raise _DbFailure(DbError(DbErrorKind.TRANSACTION, 0, "nested transactions are not supported"))
                sql = "BEGIN IMMEDIATE" if immediate else "BEGIN DEFERRED"
                self._execute_control(sql)
                transaction = Transaction(self, managed=managed)
                self._active_transaction = transaction
                return ok(transaction)
        except _DbFailure as failure:
            return _failure(failure.error)

    def transaction(self, body: Callable[["Transaction"], Any], immediate: bool = False) -> ResultValue:
        if not callable(body):
            return _failure(DbError(DbErrorKind.TRANSACTION, 0, "transaction body must be callable"))
        opened = self.begin_transaction(immediate, managed=True)
        if not opened.succeeded:
            return opened
        transaction: Transaction = opened.value
        try:
            value = body(transaction)
        except Exception as error:
            rollback = transaction._rollback(allow_managed=True)
            message = f"transaction callback failed ({type(error).__name__}: {error}); changes were rolled back"
            if not rollback.succeeded:
                message += "; ROLLBACK also failed"
            return _failure(DbError(DbErrorKind.TRANSACTION, 0, message))
        if isinstance(value, ResultValue) and not value.succeeded:
            rollback = transaction._rollback(allow_managed=True)
            if rollback.succeeded:
                return value
            return _failure(DbError(
                DbErrorKind.TRANSACTION, 0,
                "transaction callback returned Err and ROLLBACK also failed",
            ))
        committed = transaction._commit(allow_managed=True)
        if not committed.succeeded:
            rollback = transaction._rollback(allow_managed=True)
            if not rollback.succeeded:
                return _failure(DbError(
                    DbErrorKind.TRANSACTION,
                    committed.error.details.get("code", 0) if committed.error else 0,
                    "COMMIT failed and ROLLBACK also failed",
                    None,
                ))
            return committed
        return value if isinstance(value, ResultValue) else ok(value)

    def close(self) -> ResultValue:
        with self._lock:
            if self.closed:
                return ok(None)
            first_error: DbError | None = None
            active = self._active_transaction
            if active is not None and not active.finished:
                rolled_back = active._rollback(allow_managed=True)
                if not rolled_back.succeeded and rolled_back.error is not None:
                    first_error = DbError(DbErrorKind.TRANSACTION, 0, "failed to roll back active transaction during connection close")

            for statement in list(self._statements):
                closed = statement.close()
                if not closed.succeeded and first_error is None and closed.error is not None:
                    details = closed.error.details
                    first_error = DbError(
                        DbErrorKind.QUERY,
                        int(details.get("code", 0)),
                        "failed to finalize a statement during connection close",
                    )

            code = self._api.close_v2(self._raw)
            self.closed = True
            self._raw = ctypes.c_void_p()
            self._active_transaction = None
            if code != SQLITE_OK and first_error is None:
                first_error = DbError(DbErrorKind.CONNECTION, code, f"sqlite3_close_v2 failed with code {code}")
            return _failure(first_error) if first_error else ok(None)

    def __enter__(self) -> "Connection":
        self._ensure_open()
        return self

    def __exit__(self, exc_type: Any, exc: Any, traceback: Any) -> bool:
        self.close()
        return False

    def __del__(self) -> None:
        try:
            self.close()
        except Exception:
            pass


class Statement:
    """Opaque prepared statement. Public bind indexes are zero-based."""

    def __init__(
        self,
        connection: Connection,
        raw: ctypes.c_void_p,
        sql: str,
        transaction: "Transaction | None" = None,
    ):
        self.connection = connection
        self._raw = raw
        self.sql = sql
        self.closed = False
        self._transaction = transaction
        self.connection._statements.add(self)

    def _ensure_open(self) -> None:
        self.connection._ensure_open()
        if self.closed or not self._raw:
            raise _DbFailure(DbError(DbErrorKind.CLOSED, 0, "prepared statement is closed", self.sql))
        self.connection._check_transaction(self._transaction)

    def _bind(self, sqlite_index: int, value: Any) -> None:
        api = self.connection._api
        self._ensure_open()
        count = api.bind_parameter_count(self._raw)
        if sqlite_index < 1 or sqlite_index > count:
            raise _DbFailure(DbError(
                DbErrorKind.BIND, 0,
                f"SQLite bind index {sqlite_index} is outside 1..{count}",
                self.sql,
            ))
        try:
            parameter = SqlValue.coerce(value)
        except (TypeError, ValueError, UnicodeError) as error:
            raise _DbFailure(DbError(DbErrorKind.BIND, 0, str(error), self.sql)) from error

        if parameter.kind is SqlValueKind.NULL:
            code = api.bind_null(self._raw, sqlite_index)
        elif parameter.kind is SqlValueKind.INT:
            code = api.bind_int64(self._raw, sqlite_index, int(parameter.value))
        elif parameter.kind is SqlValueKind.FLOAT:
            code = api.bind_double(self._raw, sqlite_index, float(parameter.value))
        elif parameter.kind is SqlValueKind.TEXT:
            payload = str(parameter.value).encode("utf-8")
            if len(payload) > MAX_BIND_VALUE_BYTES:
                raise _DbFailure(DbError(DbErrorKind.BIND, 0, "text parameter exceeds the configured byte limit", self.sql))
            buffer = ctypes.create_string_buffer(payload, len(payload) + 1)
            code = api.bind_text(
                self._raw, sqlite_index, ctypes.cast(buffer, ctypes.c_void_p),
                len(payload), SQLITE_TRANSIENT_PTR,
            )
        elif parameter.kind is SqlValueKind.BLOB:
            payload = bytes(parameter.value)
            if len(payload) > MAX_BIND_VALUE_BYTES:
                raise _DbFailure(DbError(DbErrorKind.BIND, 0, "blob parameter exceeds the configured byte limit", self.sql))
            buffer = ctypes.create_string_buffer(payload, max(1, len(payload)))
            code = api.bind_blob(
                self._raw, sqlite_index, ctypes.cast(buffer, ctypes.c_void_p),
                len(payload), SQLITE_TRANSIENT_PTR,
            )
        else:
            raise _DbFailure(DbError(DbErrorKind.BIND, 0, "unsupported SqlValue variant", self.sql))

        if code != SQLITE_OK:
            raise _DbFailure(self.connection._error(DbErrorKind.BIND, code, self.sql))

    def bind(self, index: int, value: Any) -> ResultValue:
        try:
            public_index = _integer(index, "parameter index", 0, 2_147_483_646)
            with self.connection._lock:
                self._bind(public_index + 1, value)
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def bind_sqlite(self, index: int, value: Any) -> ResultValue:
        """Low-level FFI form: sqlite3_bind_* indexes are one-based."""
        try:
            sqlite_index = _integer(index, "SQLite parameter index", 1, 2_147_483_647)
            with self.connection._lock:
                self._bind(sqlite_index, value)
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def bind_all(self, parameters: Iterable[Any]) -> ResultValue:
        if isinstance(parameters, (str, bytes, bytearray)) or not isinstance(parameters, (list, tuple)):
            return _failure(DbError(DbErrorKind.BIND, 0, "bind_all expects a list or tuple", self.sql))
        try:
            with self.connection._lock:
                self._ensure_open()
                count = int(self.connection._api.bind_parameter_count(self._raw))
                if len(parameters) != count:
                    raise _DbFailure(DbError(
                        DbErrorKind.BIND, 0,
                        f"expected {count} parameter(s), received {len(parameters)}",
                        self.sql,
                    ))
                clear_code = self.connection._api.clear_bindings(self._raw)
                if clear_code != SQLITE_OK:
                    raise _DbFailure(self.connection._error(DbErrorKind.BIND, clear_code, self.sql))
                try:
                    for index, value in enumerate(parameters, start=1):
                        self._bind(index, value)
                except _DbFailure:
                    self.connection._api.clear_bindings(self._raw)
                    raise
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def _row(self) -> Row:
        api = self.connection._api
        count = int(api.column_count(self._raw))
        if count < 0 or count > MAX_COLUMNS:
            raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"result column count exceeds {MAX_COLUMNS}", self.sql))
        names: list[str] = []
        values: list[SqlValue] = []
        total_bytes = 0
        for index in range(count):
            name_bytes = api.column_name(self._raw, index) or b""
            try:
                names.append(name_bytes.decode("utf-8"))
            except UnicodeDecodeError as error:
                raise _DbFailure(DbError(DbErrorKind.DECODE, 0, "column name is not valid UTF-8", self.sql)) from error

            column_type = int(api.column_type(self._raw, index))
            if column_type == SQLITE_INTEGER:
                value = SqlValue.int(int(api.column_int64(self._raw, index)))
            elif column_type == SQLITE_FLOAT:
                number = float(api.column_double(self._raw, index))
                if not math.isfinite(number):
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column {index} contains a non-finite number", self.sql))
                value = SqlValue.float(number)
            elif column_type in (SQLITE_TEXT, SQLITE_BLOB):
                size = int(api.column_bytes(self._raw, index))
                if size < 0 or size > MAX_COLUMN_BYTES:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column {index} exceeds {MAX_COLUMN_BYTES} bytes", self.sql))
                total_bytes += size
                if total_bytes > MAX_RESULT_BYTES:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, "row exceeds the configured decoded byte limit", self.sql))
                pointer = api.column_text(self._raw, index) if column_type == SQLITE_TEXT else api.column_blob(self._raw, index)
                payload = ctypes.string_at(pointer, size) if size and pointer else b""
                if column_type == SQLITE_TEXT:
                    try:
                        value = SqlValue.text(payload.decode("utf-8"))
                    except UnicodeDecodeError as error:
                        raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column {index} is not valid UTF-8", self.sql)) from error
                else:
                    value = SqlValue.blob(payload)
            elif column_type == SQLITE_NULL:
                value = SqlValue.null()
            else:
                raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column {index} has unknown SQLite type {column_type}", self.sql))
            values.append(value)
        return Row(tuple(names), tuple(values))

    def step(self) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                code = int(self.connection._api.step(self._raw))
                if code == SQLITE_ROW:
                    return ok(self._row())
                if code == SQLITE_DONE:
                    return ok(None)
                raise _DbFailure(self.connection._error(DbErrorKind.QUERY, code, self.sql))
        except _DbFailure as failure:
            return _failure(failure.error)

    def column_count(self) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                count = int(self.connection._api.column_count(self._raw))
                if count < 0 or count > MAX_COLUMNS:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, "column count exceeds configured limit", self.sql))
                return ok(count)
        except _DbFailure as failure:
            return _failure(failure.error)

    def column_name(self, index: int) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                index = _integer(index, "column index", 0, MAX_COLUMNS - 1)
                count = int(self.connection._api.column_count(self._raw))
                if index >= count:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column index {index} is out of range", self.sql))
                raw_name = self.connection._api.column_name(self._raw, index) or b""
                try:
                    return ok(raw_name.decode("utf-8"))
                except UnicodeDecodeError as error:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, "column name is not valid UTF-8", self.sql)) from error
        except _DbFailure as failure:
            return _failure(failure.error)

    def column_type(self, index: int) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                index = _integer(index, "column index", 0, MAX_COLUMNS - 1)
                count = int(self.connection._api.column_count(self._raw))
                if index >= count:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column index {index} is out of range", self.sql))
                return ok(int(self.connection._api.column_type(self._raw, index)))
        except _DbFailure as failure:
            return _failure(failure.error)

    def column_bytes(self, index: int) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                index = _integer(index, "column index", 0, MAX_COLUMNS - 1)
                count = int(self.connection._api.column_count(self._raw))
                if index >= count:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, f"column index {index} is out of range", self.sql))
                size = int(self.connection._api.column_bytes(self._raw, index))
                if size < 0 or size > MAX_COLUMN_BYTES:
                    raise _DbFailure(DbError(DbErrorKind.DECODE, 0, "column byte count exceeds configured limit", self.sql))
                return ok(size)
        except _DbFailure as failure:
            return _failure(failure.error)

    def column_value(self, index: int) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                row = self._row()
                return row.get(index)
        except _DbFailure as failure:
            return _failure(failure.error)


    def exec(self) -> ResultValue:
        stepped = self.step()
        if not stepped.succeeded:
            return stepped
        if stepped.value is not None:
            return _failure(DbError(
                DbErrorKind.QUERY, SQLITE_ERROR,
                "statement returned rows; use query() or step()",
                self.sql,
            ))
        return self.connection.changes()

    def query(self) -> ResultValue:
        rows: list[Row] = []
        total_bytes = 0
        while True:
            stepped = self.step()
            if not stepped.succeeded:
                return stepped
            row = stepped.value
            if row is None:
                return ok(rows)
            if len(rows) >= MAX_RESULT_ROWS:
                return _failure(DbError(DbErrorKind.DECODE, 0, f"query exceeds {MAX_RESULT_ROWS} rows", self.sql))
            total_bytes += sum(
                len(value.value.encode("utf-8")) if value.kind is SqlValueKind.TEXT
                else len(value.value) if value.kind is SqlValueKind.BLOB
                else 8
                for value in row.values
            )
            if total_bytes > MAX_RESULT_BYTES:
                return _failure(DbError(DbErrorKind.DECODE, 0, f"query exceeds {MAX_RESULT_BYTES} decoded bytes", self.sql))
            rows.append(row)

    def reset(self) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                reset_code = int(self.connection._api.reset(self._raw))
                if reset_code != SQLITE_OK:
                    raise _DbFailure(self.connection._error(DbErrorKind.QUERY, reset_code, self.sql))
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def clear_bindings(self) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_open()
                code = int(self.connection._api.clear_bindings(self._raw))
                if code != SQLITE_OK:
                    raise _DbFailure(self.connection._error(DbErrorKind.BIND, code, self.sql))
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def close(self) -> ResultValue:
        with self.connection._lock:
            if self.closed:
                return ok(None)
            code = int(self.connection._api.finalize(self._raw))
            self.closed = True
            self._raw = ctypes.c_void_p()
            if code != SQLITE_OK:
                return _failure(self.connection._error(DbErrorKind.QUERY, code, self.sql))
            return ok(None)

    def __enter__(self) -> "Statement":
        self._ensure_open()
        return self

    def __exit__(self, exc_type: Any, exc: Any, traceback: Any) -> bool:
        self.close()
        return False

    def __del__(self) -> None:
        try:
            if not self.closed and self._raw:
                self.connection._api.finalize(self._raw)
                self.closed = True
                self._raw = ctypes.c_void_p()
        except Exception:
            pass


class Transaction:
    """Explicit SQLite transaction handle; unmanaged handles support commit/rollback."""

    def __init__(self, connection: Connection, *, managed: bool):
        self.connection = connection
        self.managed = managed
        self.finished = False
        self.committed = False

    def _ensure_active(self) -> None:
        self.connection._ensure_open()
        if self.finished or self.connection._active_transaction is not self:
            raise _DbFailure(DbError(DbErrorKind.TRANSACTION, 0, "transaction is no longer active"))

    def prepare(self, sql: str) -> ResultValue:
        try:
            self._ensure_active()
            return self.connection._prepare(sql, self)
        except _DbFailure as failure:
            return _failure(failure.error)

    def exec(self, sql: str, parameters: Iterable[Any] = ()) -> ResultValue:
        try:
            self._ensure_active()
            return self.connection._execute(sql, parameters, self)
        except _DbFailure as failure:
            return _failure(failure.error)

    def query(self, sql: str, parameters: Iterable[Any] = ()) -> ResultValue:
        prepared = self.prepare(sql)
        if not prepared.succeeded:
            return prepared
        statement: Statement = prepared.value
        try:
            bound = statement.bind_all(parameters)
            if not bound.succeeded:
                return bound
            return statement.query()
        finally:
            statement.close()

    def _commit(self, *, allow_managed: bool = False) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_active()
                if self.managed and not allow_managed:
                    raise _DbFailure(DbError(DbErrorKind.TRANSACTION, 0, "callback-managed transactions commit automatically"))
                self.connection._execute_control("COMMIT")
                self.finished = True
                self.committed = True
                self.connection._active_transaction = None
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def _rollback(self, *, allow_managed: bool = False) -> ResultValue:
        try:
            with self.connection._lock:
                self._ensure_active()
                if self.managed and not allow_managed:
                    raise _DbFailure(DbError(DbErrorKind.TRANSACTION, 0, "callback-managed transactions roll back automatically"))
                self.connection._execute_control("ROLLBACK")
                self.finished = True
                self.connection._active_transaction = None
            return ok(None)
        except _DbFailure as failure:
            return _failure(failure.error)

    def commit(self) -> ResultValue:
        return self._commit()

    def rollback(self) -> ResultValue:
        return self._rollback()

    def __enter__(self) -> "Transaction":
        self._ensure_active()
        return self

    def __exit__(self, exc_type: Any, exc: Any, traceback: Any) -> bool:
        if not self.finished:
            self._rollback()
        return False


def open_database(
    path: str,
    *,
    read_only: bool = False,
    create: bool = True,
    busy_timeout_ms: int = DEFAULT_BUSY_TIMEOUT_MS,
    library_path: str | os.PathLike[str] | None = None,
    flags: int | None = None,
) -> ResultValue:
    if not isinstance(path, str) or not path or "\0" in path:
        return _failure(DbError(DbErrorKind.CONNECTION, 0, "database path must be non-empty text without NUL"))
    if not isinstance(read_only, bool) or not isinstance(create, bool):
        return _failure(DbError(DbErrorKind.CONNECTION, 0, "read_only and create flags must be boolean"))
    if read_only and create and flags is None:
        return _failure(DbError(DbErrorKind.CONNECTION, 0, "a read-only connection cannot use CREATE"))
    try:
        timeout = _integer(busy_timeout_ms, "busy_timeout_ms", 0, 2_147_483_647)
        api = _load_api(library_path)
        filename = path.encode("utf-8")
        if len(filename) > 4096:
            raise _DbFailure(DbError(DbErrorKind.CONNECTION, 0, "database path exceeds 4096 UTF-8 bytes"))
        if flags is None:
            open_flags = SQLITE_OPEN_FULLMUTEX | (SQLITE_OPEN_READONLY if read_only else SQLITE_OPEN_READWRITE)
            if create:
                open_flags |= SQLITE_OPEN_CREATE
        else:
            open_flags = _integer(flags, "open flags", 0, 2_147_483_647)
            allowed = SQLITE_OPEN_READONLY | SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI | SQLITE_OPEN_FULLMUTEX
            access = open_flags & (SQLITE_OPEN_READONLY | SQLITE_OPEN_READWRITE)
            if open_flags & ~allowed or access not in (SQLITE_OPEN_READONLY, SQLITE_OPEN_READWRITE):
                raise _DbFailure(DbError(DbErrorKind.CONNECTION, 0, "unsupported or contradictory SQLite open flags"))
            if access == SQLITE_OPEN_READONLY and open_flags & SQLITE_OPEN_CREATE:
                raise _DbFailure(DbError(DbErrorKind.CONNECTION, 0, "SQLITE_OPEN_CREATE cannot be combined with READONLY"))
            open_flags |= SQLITE_OPEN_FULLMUTEX
        filename_buffer = ctypes.create_string_buffer(filename + b"\0")
        raw = ctypes.c_void_p()
        code = int(api.open_v2(
            ctypes.cast(filename_buffer, ctypes.c_char_p),
            ctypes.byref(raw),
            open_flags,
            None,
        ))
        if code != SQLITE_OK:
            message_bytes = api.errmsg(raw) if raw else api.errstr(code)
            message = message_bytes.decode("utf-8", errors="replace") if message_bytes else f"SQLite error {code}"
            if raw:
                api.close_v2(raw)
            raise _DbFailure(DbError(DbErrorKind.CONNECTION, code, message))
        connection = Connection(api, raw, path)
        extended_code = int(api.extended_result_codes(raw, 1))
        timeout_code = int(api.busy_timeout(raw, timeout))
        if extended_code != SQLITE_OK or timeout_code != SQLITE_OK:
            failed_code = extended_code if extended_code != SQLITE_OK else timeout_code
            failed_error = connection._error(DbErrorKind.CONNECTION, failed_code)
            connection.close()
            raise _DbFailure(failed_error)
        return ok(connection)
    except _DbFailure as failure:
        return _failure(failure.error)
    except (OSError, TypeError, ValueError) as error:
        return _failure(DbError(DbErrorKind.CONNECTION, 0, f"cannot open libsqlite3/database: {error}"))


def database_info() -> dict[str, Any]:
    """Return adapter identity and ABI constants without opening a database."""
    return {
        "abi": "libsqlite3",
        "transient_pointer": ctypes.c_void_p(-1).value,
        "public_parameter_index_base": 0,
        "sqlite_parameter_index_base": 1,
        "public_column_index_base": 0,
        "sqlite_column_index_base": 0,
        "max_sql_bytes": MAX_SQL_BYTES,
        "max_bind_value_bytes": MAX_BIND_VALUE_BYTES,
        "max_result_rows": MAX_RESULT_ROWS,
        "max_result_bytes": MAX_RESULT_BYTES,
    }


def database_symbols() -> list[str]:
    return [
        "sqlite3_open_v2", "sqlite3_close_v2", "sqlite3_prepare_v2",
        "sqlite3_bind_int64", "sqlite3_bind_double", "sqlite3_bind_null",
        "sqlite3_bind_text", "sqlite3_bind_blob", "sqlite3_step",
        "sqlite3_column_count", "sqlite3_column_name", "sqlite3_column_type",
        "sqlite3_column_int64", "sqlite3_column_double", "sqlite3_column_text",
        "sqlite3_column_bytes", "sqlite3_column_blob", "sqlite3_finalize",
        "sqlite3_reset", "sqlite3_clear_bindings", "sqlite3_errmsg",
        "sqlite3_changes",
    ]


def is_database_value(value: Any) -> bool:
    return isinstance(value, (Connection, Statement, Transaction, Row, SqlValue))
