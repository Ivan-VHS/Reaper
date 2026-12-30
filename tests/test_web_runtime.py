from __future__ import annotations

import json
import tempfile
import threading
import unittest
import urllib.request
from pathlib import Path

from reaper.web_runtime import (
    ReaperWebApplication,
    WebRuntimeError,
    create_server,
)


ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = ROOT / "examples" / "reaper_web" / "app.rpr"


class ReaperWebRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = ReaperWebApplication(EXAMPLE)

    def request(self, method: str, target: str, *, body: bytes = b"", headers=None):
        request_headers = {"Host": "127.0.0.1"}
        if headers:
            request_headers.update(headers)
        return self.application.dispatch(method, target, headers=request_headers, body=body)

    def test_home_route_renders_a_reaper_template(self) -> None:
        response = self.request("GET", "/")
        self.assertEqual(response.status, 200)
        self.assertIn(b"Reaper Web Runtime", response.body)
        self.assertIn(b"rendered by a Reaper handler", response.body)

    def test_parameterized_route_html_escapes_untrusted_values(self) -> None:
        response = self.request("GET", "/hello/%3Cscript%3E")
        self.assertEqual(response.status, 200)
        self.assertIn(b"&lt;script&gt;", response.body)
        self.assertNotIn(b"<script>", response.body)

    def test_json_request_and_query_are_available_to_reaper(self) -> None:
        body = b'{"message":"hello","count":3}'
        response = self.request(
            "POST",
            "/echo?source=unit&source=second",
            body=body,
            headers={
                "Content-Type": "application/json",
                "Content-Length": str(len(body)),
            },
        )
        self.assertEqual(response.status, 200)
        payload = json.loads(response.body)
        self.assertEqual(payload["echo"]["message"], "hello")
        self.assertEqual(payload["query"]["source"], ["unit", "second"])

    def test_bad_json_is_rejected_before_handler_dispatch(self) -> None:
        body = b'{"broken":'
        response = self.request(
            "POST", "/echo", body=body,
            headers={"Content-Type": "application/json", "Content-Length": str(len(body))},
        )
        self.assertEqual(response.status, 400)
        self.assertEqual(json.loads(response.body)["error"], "invalid_request")

    def test_wrong_method_returns_allow_header(self) -> None:
        response = self.request("PUT", "/hello/Reaper")
        self.assertEqual(response.status, 405)
        self.assertIn(("Allow", "GET, HEAD"), response.headers)

    def test_static_assets_are_served_from_public_directory(self) -> None:
        response = self.request("GET", "/static/site.css")
        self.assertEqual(response.status, 200)
        self.assertIn(b"color-scheme", response.body)
        self.assertTrue(any(name.casefold() == "content-type" for name, _ in response.headers))

    def test_encoded_path_traversal_is_rejected(self) -> None:
        response = self.request("GET", "/static/%2e%2e/README.md")
        self.assertEqual(response.status, 400)

    def test_template_path_traversal_is_rejected(self) -> None:
        with self.assertRaises(WebRuntimeError):
            self.application.render_template("../README.md", [])

    def test_route_bearer_and_host_capability_are_both_required(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            entry = root / "app.rpr"
            entry.write_text(
                'import "stdlib/web.rpr" as web\n'
                'craft private(request) { yield web["text"]("private", 200) }\n'
                'craft web_routes() { yield [["GET", "/private", "private", "bearer", "backend.inspect", 0]] }\n',
                encoding="utf-8",
            )
            no_capability = ReaperWebApplication(
                entry, bearer_token="secret", capabilities=(),
            )
            denied = no_capability.dispatch(
                "GET", "/private",
                headers={"Host": "127.0.0.1", "Authorization": "Bearer secret"},
            )
            self.assertEqual(denied.status, 403)

            permitted = ReaperWebApplication(
                entry, bearer_token="secret", capabilities=("backend.inspect",),
            )
            unauthenticated = permitted.dispatch("GET", "/private")
            self.assertEqual(unauthenticated.status, 401)
            authenticated = permitted.dispatch(
                "GET", "/private",
                headers={"Host": "127.0.0.1", "Authorization": "Bearer secret"},
            )
            self.assertEqual(authenticated.status, 200)
            self.assertEqual(authenticated.body, b"private")

    def test_imports_cannot_escape_the_application_workspace(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            parent = Path(directory)
            app_root = parent / "app"
            app_root.mkdir()
            outside = parent / "outside.rpr"
            outside.write_text('make outside := true\n', encoding="utf-8")
            entry = app_root / "app.rpr"
            entry.write_text(
                'import "../outside.rpr" as outside\n'
                'craft web_routes() { yield [] }\n',
                encoding="utf-8",
            )
            with self.assertRaises(WebRuntimeError):
                ReaperWebApplication(entry)

    def test_server_refuses_non_loopback_bind_addresses(self) -> None:
        with self.assertRaises(WebRuntimeError):
            create_server(self.application, "0.0.0.0", 0)

    def test_http_server_serves_a_real_loopback_request(self) -> None:
        server = create_server(self.application, "127.0.0.1", 0, max_workers=2)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            url = f"http://127.0.0.1:{server.server_address[1]}/hello/HTTP"
            with urllib.request.urlopen(url, timeout=5) as response:
                self.assertEqual(response.status, 200)
                self.assertIn(b"Hello, HTTP", response.read())
        finally:
            server.shutdown()
            server.server_close()
            worker.join(timeout=5)

    def test_url_encoded_form_data_is_available_to_reaper(self) -> None:
        body = b"name=Reaper&tag=web&tag=language"
        response = self.request(
            "POST", "/form", body=body,
            headers={
                "Content-Type": "application/x-www-form-urlencoded",
                "Content-Length": str(len(body)),
            },
        )
        self.assertEqual(response.status, 200)
        self.assertEqual(
            json.loads(response.body),
            {"form": {"name": "Reaper", "tag": ["web", "language"]}},
        )

    def test_duplicate_json_object_keys_are_rejected(self) -> None:
        body = b'{"role":"user","role":"admin"}'
        response = self.request(
            "POST", "/echo", body=body,
            headers={"Content-Type": "application/json", "Content-Length": str(len(body))},
        )
        self.assertEqual(response.status, 400)
        self.assertEqual(json.loads(response.body)["error"], "invalid_request")

    def test_compressed_request_body_is_rejected_explicitly(self) -> None:
        response = self.request(
            "POST", "/echo", body=b"opaque",
            headers={"Content-Type": "application/json", "Content-Encoding": "gzip"},
        )
        self.assertEqual(response.status, 400)

    def test_duplicate_content_length_is_rejected(self) -> None:
        response = self.application.dispatch(
            "POST", "/echo",
            headers=[
                ("Host", "127.0.0.1"),
                ("Content-Type", "application/json"),
                ("Content-Length", "2"),
                ("content-length", "2"),
            ],
            body=b"{}",
        )
        self.assertEqual(response.status, 400)


if __name__ == "__main__":
    unittest.main()
