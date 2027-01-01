from __future__ import annotations

import json
from http.server import ThreadingHTTPServer
from types import SimpleNamespace
import threading
import unittest
import urllib.error
import urllib.request
from unittest.mock import patch

from kontexa.server import DEFAULT_CONFIG, Handler, KontexaServer, _parse_alternatives
from kontexa.provider import ProviderError


class LocalServerTests(unittest.TestCase):
    def test_alternative_response_schema_is_validated(self):
        payload = json.dumps({"alternatives": [
            {"text": "Bank (financial institution)", "nuance": "A monetary institution", "when_to_use": "When the source refers to money"},
            {"text": "River bank", "nuance": "A river edge", "when_to_use": "When the surrounding topic is geography"},
        ]})
        result = _parse_alternatives(payload)
        self.assertEqual(len(result), 2)
        with self.assertRaises(ProviderError):
            _parse_alternatives('{"alternatives": []}')

    @classmethod
    def setUpClass(cls):
        cls.server = KontexaServer(("127.0.0.1", 0), Handler)
        cls.server.jobs = SimpleNamespace()
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.base = f"http://127.0.0.1:{cls.server.server_port}"

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join(timeout=2)

    def test_health_and_workspace_are_served(self):
        with urllib.request.urlopen(self.base + "/api/health", timeout=2) as response:
            health = json.load(response)
        self.assertEqual(health["app"], "Kontexa")
        self.assertEqual(health["max_chars"], 60_000)
        with urllib.request.urlopen(self.base + "/", timeout=2) as response:
            page = response.read().decode("utf-8")
            self.assertEqual(response.headers.get("X-Frame-Options"), "DENY")
            self.assertIn("default-src 'self'", response.headers.get("Content-Security-Policy", ""))
            self.assertEqual(response.headers.get("X-Content-Type-Options"), "nosniff")
        self.assertIn("Context Translation Workspace", page)

    def test_document_preflight_api(self):
        request = urllib.request.Request(
            self.base + "/api/analyze",
            data=json.dumps({"text": "# Kontexa\n\nA protected `code` value."}).encode("utf-8"),
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        with urllib.request.urlopen(request, timeout=2) as response:
            payload = json.load(response)
        self.assertEqual(payload["source_chars"], len("# Kontexa\n\nA protected `code` value."))
        self.assertGreater(payload["protected_count"], 0)

    def test_ambiguity_alternatives_endpoint_uses_configured_provider(self):
        class FakeProvider:
            def __init__(self, **kwargs):
                self.model = kwargs["model"]

            def translate(self, messages):
                return json.dumps({"alternatives": [
                    {"text": "банк", "nuance": "Финансовое учреждение", "when_to_use": "В финансовом контексте"},
                    {"text": "берег", "nuance": "Край водоёма", "when_to_use": "В географическом контексте"},
                ]}, ensure_ascii=False)

        payload = {
            "term": "bank", "snippet": "The bank was closed.",
            "context": "The character needed to withdraw cash.",
            "source_lang": "English", "target_lang": "Russian",
            "style": "Neutral", "domain": "General",
        }
        request = urllib.request.Request(
            self.base + "/api/alternatives",
            data=json.dumps(payload).encode("utf-8"),
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        with patch("kontexa.server.load_config", return_value={
            "base_url": "http://127.0.0.1:11434/v1", "model": "test-model",
            "api_key": "", "timeout": 15,
        }), patch("kontexa.server.VHSChatCompletionsProvider", FakeProvider):
            with urllib.request.urlopen(request, timeout=2) as response:
                result = json.load(response)
        self.assertEqual(result["model"], "test-model")
        self.assertEqual([item["text"] for item in result["alternatives"]], ["банк", "берег"])

    def test_translation_job_rejects_invalid_language_and_chunk_settings_before_queueing(self):
        invalid_payloads = [
            {"text": "Document", "source_lang": ["English"], "target_lang": "Russian"},
            {"text": "Document", "source_lang": "English", "target_lang": "English"},
            {"text": "Document", "source_lang": "English", "target_lang": "Russian", "chunk_chars": True},
            {"text": "Document", "source_lang": "English", "target_lang": "Russian", "semantic_audit": "yes"},
            {"text": "Document", "source_lang": "English", "target_lang": "Russian", "glossary": [{"source": "API", "target": [], "mode": "hard_lock"}]},
        ]
        for payload in invalid_payloads:
            request = urllib.request.Request(
                self.base + "/api/jobs", data=json.dumps(payload).encode("utf-8"),
                headers={"Content-Type": "application/json"}, method="POST",
            )
            with self.subTest(payload=payload), self.assertRaises(urllib.error.HTTPError) as error:
                urllib.request.urlopen(request, timeout=2)
            self.assertEqual(error.exception.code, 400)

    def test_config_read_api_never_exposes_api_key(self):
        secret = "kontexa-test-secret"
        config = {**DEFAULT_CONFIG, "api_key": secret, "model": "test-model"}
        with patch("kontexa.server.load_config", return_value=config):
            with urllib.request.urlopen(self.base + "/api/config", timeout=2) as response:
                body = response.read()
                payload = json.loads(body.decode("utf-8"))
        self.assertTrue(payload["has_api_key"])
        self.assertNotIn(secret.encode("utf-8"), body)

    def test_process_only_api_key_is_not_written_to_configuration(self):
        persisted = {}
        payload = {
            "base_url": "http://127.0.0.1:11434/v1", "model": "local-model",
            "api_key": "session-secret", "remember_api_key": False,
            "cache_enabled": True, "timeout": 150,
        }
        request = urllib.request.Request(
            self.base + "/api/config", data=json.dumps(payload).encode("utf-8"),
            headers={"Content-Type": "application/json"}, method="POST",
        )
        with patch("kontexa.server.load_config", return_value=dict(DEFAULT_CONFIG)), patch(
            "kontexa.server.save_config", side_effect=lambda value: persisted.update(value)
        ):
            with urllib.request.urlopen(request, timeout=2) as response:
                result = json.load(response)
        self.assertTrue(result["has_api_key"])
        self.assertEqual(self.server.session_api_key, "session-secret")
        self.assertEqual(persisted["api_key"], "")

    def test_provider_settings_reject_invalid_types_and_plain_remote_http(self):
        invalid_settings = [
            {"base_url": "http://example.com/v1", "model": "test", "api_key": ""},
            {"base_url": "http://127.0.0.1:11434/v1", "model": ["test"], "api_key": ""},
            {"base_url": "http://127.0.0.1:11434/v1", "model": "test", "api_key": {"secret": "x"}},
            {"base_url": "http://127.0.0.1:11434/v1", "model": "test", "timeout": True},
        ]
        for payload in invalid_settings:
            request = urllib.request.Request(
                self.base + "/api/config", data=json.dumps(payload).encode("utf-8"),
                headers={"Content-Type": "application/json"}, method="POST",
            )
            with self.subTest(payload=payload), self.assertRaises(urllib.error.HTTPError) as error:
                urllib.request.urlopen(request, timeout=2)
            self.assertEqual(error.exception.code, 400)

    def test_cross_origin_requests_are_rejected(self):
        request = urllib.request.Request(
            self.base + "/api/health", headers={"Origin": "https://evil.example"}
        )
        with self.assertRaises(urllib.error.HTTPError) as error:
            urllib.request.urlopen(request, timeout=2)
        self.assertEqual(error.exception.code, 403)


if __name__ == "__main__":
    unittest.main()
