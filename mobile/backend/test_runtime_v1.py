import io
import json
import tempfile
import unittest
from http.server import BaseHTTPRequestHandler
from pathlib import Path

from runtime_v1 import (
    RequestError,
    atomic_write_bytes,
    bounded_read,
    create_loopback_server,
    error_payload,
    json_encode,
    make_request_id,
    resolve_workspace_path,
    send_json,
    strict_json_loads,
    validate_content_length,
    validate_loopback,
)


class _FakeResponseHandler:
    def __init__(self):
        self.headers = {"X-Request-ID": "client-request-42"}
        self.response_headers = {}
        self.wfile = io.BytesIO()
        self.status = None

    def send_response(self, status):
        self.status = status

    def send_header(self, name, value):
        self.response_headers[name] = value

    def end_headers(self):
        pass


class RuntimeV1Tests(unittest.TestCase):
    def test_length(self):
        self.assertEqual(validate_content_length("4", 8), 4)
        for value in ("-1", "x", None, "9"):
            with self.assertRaises(RequestError):
                validate_content_length(value, 8)

    def test_json_rejects_ambiguous_payloads(self):
        invalid_payloads = (
            b'{"operation":"a","operation":"b"}',
            b'{"operation":"a","v":NaN}',
            b"[]",
            b"\\xff",
        )
        for payload in invalid_payloads:
            with self.assertRaises((RequestError, ValueError)):
                strict_json_loads(payload)

    def test_id_and_json_output(self):
        self.assertEqual(make_request_id("abc-1"), "abc-1")
        self.assertEqual(len(make_request_id("bad id")), 24)
        self.assertEqual(len(make_request_id(42)), 24)
        with self.assertRaises(ValueError):
            json_encode({"x": float("nan")})

    def test_response_header_and_body_share_request_id(self):
        handler = _FakeResponseHandler()
        send_json(handler, 200, {"ok": True, "request_id": "stale-value"})

        body = json.loads(handler.wfile.getvalue().decode("utf-8"))
        self.assertEqual(handler.response_headers["X-Request-ID"], "client-request-42")
        self.assertEqual(body["request_id"], handler.response_headers["X-Request-ID"])

    def test_invalid_expression_errors_are_client_errors(self):
        for error in (
            SyntaxError("invalid expression"),
            ZeroDivisionError("division by zero"),
            OverflowError("numeric result out of range"),
            RecursionError("expression nesting limit"),
        ):
            status, payload = error_payload(error)
            self.assertEqual(status, 400)
            self.assertEqual(payload["error"], "invalid_request")

    def test_confined_atomic_io(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "file.bin"
            atomic_write_bytes(path, b"ok", 8)
            self.assertEqual(bounded_read(path, 8), b"ok")
            self.assertEqual(resolve_workspace_path(root, "file.bin"), path)
            with self.assertRaises(ValueError):
                resolve_workspace_path(root, "../escape", False)
            with self.assertRaises(ValueError):
                atomic_write_bytes(path, b"oversized", 2)

    def test_loopback_server_is_bounded(self):
        server = create_loopback_server(BaseHTTPRequestHandler, "127.0.0.1", 0, max_workers=2)
        try:
            self.assertGreater(server.server_address[1], 0)
            self.assertEqual(server.max_workers, 2)
        finally:
            server.server_close()

    def test_bind_and_error(self):
        self.assertEqual(validate_loopback("127.0.0.1"), "127.0.0.1")
        with self.assertRaises(ValueError):
            validate_loopback("0.0.0.0")
        with self.assertRaises(ValueError):
            create_loopback_server(BaseHTTPRequestHandler, "0.0.0.0", 8765)
        with self.assertRaises(ValueError):
            create_loopback_server(BaseHTTPRequestHandler, "127.0.0.1", True)
        with self.assertRaises(ValueError):
            create_loopback_server(BaseHTTPRequestHandler, "127.0.0.1", 65536)
        with self.assertRaises(ValueError):
            create_loopback_server(BaseHTTPRequestHandler, "127.0.0.1", 8765, max_workers=0)
        self.assertEqual(error_payload(RequestError("denied")), (400, {"error": "denied"}))


if __name__ == "__main__":
    unittest.main()
