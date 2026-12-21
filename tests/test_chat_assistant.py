from __future__ import annotations

import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import os
from unittest.mock import patch
import tempfile
import threading
import unittest

from reaper.chat_assistant import (
    AssistantSettings,
    ReaperChatAssistant,
    load_assistant_settings,
    parse_assistant_response,
    save_assistant_settings,
)
from kontexa.provider import ProviderError


class ReaperChatAssistantTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Handler(BaseHTTPRequestHandler):
            requests = []

            def do_POST(self):
                length = int(self.headers.get("Content-Length", "0"))
                request = json.loads(self.rfile.read(length).decode("utf-8"))
                type(self).requests.append((self.headers, request))
                content = json.dumps({
                    "reply": "Готово: подготовил функцию.",
                    "code": "craft greet(name) {\n    yield name\n}\n",
                    "filename": "greeting.rpr",
                    "language": "reaper",
                }, ensure_ascii=False)
                body = json.dumps({
                    "choices": [{"message": {"content": content}}],
                }, ensure_ascii=False).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

            def log_message(self, *_args):
                return

        cls.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.base_url = f"http://127.0.0.1:{cls.server.server_port}/v1"
        cls.handler = Handler

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join(timeout=2)

    def setUp(self):
        self.handler.requests.clear()

    def test_chat_request_returns_reviewable_code_and_sends_optional_context(self):
        assistant = ReaperChatAssistant(
            AssistantSettings(self.base_url, "test-model", 30),
            api_key="session-only-secret",
        )
        reply = assistant.ask(
            "Напиши функцию приветствия",
            source_context="make current := 1",
            source_name="main.rpr",
        )
        self.assertEqual(reply.filename, "greeting.rpr")
        self.assertEqual(reply.language, "reaper")
        self.assertIn("craft greet", reply.code)
        self.assertEqual(reply.reply, "Готово: подготовил функцию.")

        headers, payload = self.handler.requests[-1]
        self.assertEqual(payload["model"], "test-model")
        self.assertIn("BEGIN SOURCE: main.rpr", payload["messages"][-1]["content"])
        self.assertEqual(headers.get("Authorization"), "Bearer session-only-secret")

    def test_plain_markdown_fence_is_accepted_as_fallback(self):
        fence = chr(96) * 3
        reply = parse_assistant_response("Вот код:\n\n" + fence + "python\nprint('hello')\n" + fence)
        self.assertEqual(reply.code, "print('hello')")
        self.assertEqual(reply.language, "python")
        self.assertIn("Вот код", reply.reply)

    def test_response_rejects_unexpected_types(self):
        with self.assertRaises(ProviderError):
            parse_assistant_response('{"reply": 42, "code": []}')

    def test_settings_persist_endpoint_but_never_credentials(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "assistant.json"
            save_assistant_settings(AssistantSettings(self.base_url, "local-model", 45), path)
            stored = path.read_text(encoding="utf-8")
            self.assertNotIn("api_key", stored)
            self.assertNotIn("session-only-secret", stored)
            self.assertEqual(load_assistant_settings(path).model, "local-model")

    def test_invalid_saved_provider_url_falls_back_to_safe_defaults(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "assistant.json"
            path.write_text(json.dumps({
                "base_url": "http://example.com/v1",
                "model": "broken-model",
            }), encoding="utf-8")
            with patch.dict(os.environ, {}, clear=True):
                settings = load_assistant_settings(path)
        self.assertEqual(settings.base_url, "https://api.openai.com/v1")
        self.assertEqual(settings.model, "")

    def test_remote_plain_http_is_rejected(self):
        with self.assertRaises(ValueError):
            AssistantSettings("http://example.com/v1", "m").validated()

    def test_blank_prompt_is_rejected_before_network_access(self):
        assistant = ReaperChatAssistant(AssistantSettings(self.base_url, "test-model"))
        with self.assertRaises(ValueError):
            assistant.ask("   ")
        self.assertEqual(self.handler.requests, [])


if __name__ == "__main__":
    unittest.main()
