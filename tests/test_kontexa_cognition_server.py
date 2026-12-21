from __future__ import annotations

import json
from http.server import ThreadingHTTPServer
from types import SimpleNamespace
import threading
import unittest
import urllib.request
from unittest.mock import patch

from kontexa.server import Handler, KontexaServer


class CognitiveApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = KontexaServer(("127.0.0.1", 0), Handler)
        cls.server.jobs = SimpleNamespace()
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.base = "http://127.0.0.1:" + str(cls.server.server_port)

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join(timeout=2)

    def post_json(self, path, payload):
        request = urllib.request.Request(
            self.base + path,
            data=json.dumps(payload, ensure_ascii=False).encode("utf-8"),
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        with urllib.request.urlopen(request, timeout=3) as response:
            return json.load(response)

    def test_cognition_endpoint_returns_sync_timeline_and_score(self):
        result = self.post_json("/api/cognition", {
            "text": "# Opening\n\nCold water holds the room.\n\n# Ending\n\nCold water seals the choice."
        })
        self.assertEqual(result["schema"], "kontexa.cognition.v1")
        self.assertIn("meaning_timeline", result)
        self.assertIn("score_layer", result)
        self.assertEqual(len(result["sync_anchor"]), 64)

    def test_branch_endpoint_returns_four_review_only_options(self):
        rows = [
            {"strategy": strategy, "text": "Translation " + strategy,
             "meaning_gain": "gain", "meaning_loss": "loss",
             "adjacent_effect": "neighboring sentence changes emphasis"}
            for strategy in ("literal", "idiomatic", "subtext", "terminological")
        ]
        class FakeProvider:
            model = "test-model"
            def __init__(self, **kwargs):
                pass
            def translate(self, messages):
                return json.dumps({"branches": rows})

        payload = {
            "snippet": "cold water",
            "context": "The cold water marked the character's distance.",
            "source_lang": "English", "target_lang": "Ukrainian",
            "style": "Literary, restrained", "domain": "Literature",
        }
        with patch("kontexa.server.load_config", return_value={
            "base_url": "http://127.0.0.1:11434/v1", "model": "test-model",
            "api_key": "", "timeout": 20,
        }), patch("kontexa.server.VHSChatCompletionsProvider", FakeProvider):
            result = self.post_json("/api/branches", payload)
        self.assertTrue(result["requires_explicit_selection"])
        self.assertEqual([item["strategy"] for item in result["branches"]],
                         ["literal", "idiomatic", "subtext", "terminological"])

if __name__ == "__main__":
    unittest.main()