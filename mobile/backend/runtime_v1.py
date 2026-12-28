"""Versioned, bounded transport helpers for local mobile backends."""
from __future__ import annotations

import json
import os
import re
import secrets
import socket
import tempfile
import threading
from http.server import ThreadingHTTPServer
from pathlib import Path


class RequestError(ValueError):
    def __init__(self, code: str, status: int = 400) -> None:
        super().__init__(code)
        self.code = code
        self.status = status


def validate_content_length(value: str | None, limit: int) -> int:
    if not isinstance(value, str) or not value.isascii() or not value.isdecimal():
        raise RequestError("content_length_invalid")
    length = int(value)
    if length < 2:
        raise RequestError("body_too_small")
    if length > limit:
        raise RequestError("body_too_large", 413)
    return length


def strict_json_loads(raw: bytes) -> dict:
    def reject_duplicate_keys(items):
        result = {}
        for key, value in items:
            if key in result:
                raise RequestError("duplicate_json_key")
            result[key] = value
        return result

    def reject_non_finite(value):
        raise RequestError("non_finite_json")

    try:
        payload = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=reject_duplicate_keys,
            parse_constant=reject_non_finite,
        )
    except UnicodeDecodeError as error:
        raise RequestError("json_not_utf8") from error
    except json.JSONDecodeError as error:
        raise RequestError("json_malformed") from error

    if not isinstance(payload, dict) or not isinstance(payload.get("operation"), str):
        raise RequestError("operation_required")
    return payload


def read_json_request(handler, limit: int) -> dict:
    if handler.headers.get("Transfer-Encoding"):
        raise RequestError("transfer_encoding_unsupported")
    content_type = handler.headers.get("Content-Type", "").split(";", 1)[0].strip().lower()
    if content_type != "application/json":
        raise RequestError("json_content_type_required", 415)

    length = validate_content_length(handler.headers.get("Content-Length"), limit)
    raw = handler.rfile.read(length)
    if len(raw) != length:
        raise RequestError("body_truncated")
    return strict_json_loads(raw)


def make_request_id(value: str | None = None) -> str:
    if isinstance(value, str) and len(value) <= 64 and re.fullmatch(r"[A-Za-z0-9._-]+", value):
        return value
    return secrets.token_hex(12)


def json_encode(data: dict) -> bytes:
    return json.dumps(
        data,
        ensure_ascii=False,
        separators=(",", ":"),
        allow_nan=False,
    ).encode("utf-8")


def send_json(handler, status: int, data: dict) -> None:
    if not isinstance(data, dict):
        raise TypeError("json_response_must_be_object")

    request_id = make_request_id(handler.headers.get("X-Request-ID"))
    payload = dict(data)
    payload["request_id"] = request_id
    raw = json_encode(payload)

    handler.send_response(status)
    handler.send_header("Content-Type", "application/json; charset=utf-8")
    handler.send_header("Content-Length", str(len(raw)))
    handler.send_header("Cache-Control", "no-store")
    handler.send_header("X-Content-Type-Options", "nosniff")
    handler.send_header("X-Request-ID", request_id)
    handler.end_headers()
    handler.wfile.write(raw)


def error_payload(exc: Exception) -> tuple[int, dict]:
    if isinstance(exc, RequestError):
        return exc.status, {"error": exc.code}
    if isinstance(
        exc,
        (ValueError, TypeError, KeyError, SyntaxError, ArithmeticError, RecursionError),
    ):
        return 400, {"error": "invalid_request", "detail": str(exc)[:180]}
    return 500, {"error": "backend_failure"}


def resolve_workspace_path(root: str | Path, relative: str, must_exist: bool = True) -> Path:
    if not isinstance(relative, str) or not relative or "\\0" in relative:
        raise ValueError("relative_path_invalid")
    base = Path(root).resolve(strict=True)
    path = (base / relative).resolve(strict=must_exist)
    if not path.is_relative_to(base):
        raise ValueError("path_outside_workspace")
    return path


def bounded_read(path: str | Path, limit: int) -> bytes:
    if type(limit) is not int or limit < 0:
        raise ValueError("file_read_limit_invalid")
    with open(path, "rb") as stream:
        data = stream.read(limit + 1)
    if len(data) > limit:
        raise ValueError("file_read_limit_exceeded")
    return data


def atomic_write_bytes(path: str | Path, data: bytes, max_bytes: int) -> None:
    if not isinstance(data, bytes) or type(max_bytes) is not int or max_bytes < 0:
        raise ValueError("file_write_arguments_invalid")
    if len(data) > max_bytes:
        raise ValueError("file_write_limit_exceeded")

    destination = Path(path)
    destination.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_path = tempfile.mkstemp(
        prefix=".ivh-tmp-",
        dir=destination.parent,
    )
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, destination)
    except BaseException:
        try:
            os.unlink(temporary_path)
        except OSError:
            pass
        raise


def validate_loopback(host: str) -> str:
    if not isinstance(host, str) or host not in ("127.0.0.1", "localhost", "::1"):
        raise ValueError("non_loopback_bind_denied")
    return host


class _BoundedThreadingHTTPServer(ThreadingHTTPServer):
    """Loopback HTTP server with bounded request workers and socket reads."""

    request_queue_size = 32
    daemon_threads = True

    def __init__(self, server_address, request_handler, max_workers: int = 16) -> None:
        if type(max_workers) is not int or not 1 <= max_workers <= 128:
            raise ValueError("server_worker_limit_invalid")
        self.max_workers = max_workers
        self._worker_slots = threading.BoundedSemaphore(max_workers)
        super().__init__(server_address, request_handler)

    def get_request(self):
        request, client_address = super().get_request()
        request.settimeout(10.0)
        return request, client_address

    def process_request(self, request, client_address) -> None:
        if not self._worker_slots.acquire(blocking=False):
            self.shutdown_request(request)
            return
        try:
            super().process_request(request, client_address)
        except BaseException:
            self._worker_slots.release()
            raise

    def process_request_thread(self, request, client_address) -> None:
        try:
            super().process_request_thread(request, client_address)
        finally:
            self._worker_slots.release()


class _BoundedIPv6HTTPServer(_BoundedThreadingHTTPServer):
    address_family = socket.AF_INET6


def create_loopback_server(
    request_handler,
    host: str,
    port: int,
    max_workers: int = 16,
) -> ThreadingHTTPServer:
    """Create a bounded server on an explicitly allowed loopback address."""
    host = validate_loopback(host)
    if type(port) is not int or not 0 <= port <= 65535:
        raise ValueError("server_port_invalid")

    address = "127.0.0.1" if host == "localhost" else host
    server_type = _BoundedIPv6HTTPServer if address == "::1" else _BoundedThreadingHTTPServer
    return server_type((address, port), request_handler, max_workers=max_workers)
