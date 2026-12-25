from __future__ import annotations

import unittest
from types import SimpleNamespace

from reaper.rvoid.server import RVoidInferenceService, create_server


class FakeTokenizer:
    def encode(self, text: str) -> list[int]:
        return list(text.encode("utf-8"))


class FakeModel:
    config = SimpleNamespace(context_tokens=256)


class RVoidServiceTests(unittest.TestCase):
    def setUp(self) -> None:
        self.calls = []
        def fake_generate(model, tokenizer, prompt, **kwargs):
            self.calls.append((prompt, kwargs))
            return "generated: " + prompt
        self.service = RVoidInferenceService(
            FakeModel(), FakeTokenizer(), "rvoid-test", "a" * 64,
            generate_fn=fake_generate,
        )

    def payload(self) -> dict[str, object]:
        return {
            "schema": "rvoid.local-inference-request.v1",
            "request_id": "req-001",
            "model_id": "rvoid-test",
            "prompt": "hello Reaper",
            "max_new_tokens": 16,
            "temperature": 0.0,
            "top_k": 0,
            "top_p": 1.0,
            "repetition_penalty": 1.0,
            "seed": 7,
        }

    def test_local_inference_returns_provenance(self) -> None:
        result = self.service.infer(self.payload())
        self.assertEqual(result["schema"], "rvoid.local-inference-result.v1")
        self.assertEqual(result["request_id"], "req-001")
        self.assertEqual(result["model_id"], "rvoid-test")
        self.assertEqual(result["weights_sha256"], "a" * 64)
        self.assertEqual(result["execution"], "local_user_space")
        self.assertEqual(result["safety_state"], "not_evaluated")
        self.assertEqual(result["text"], "generated: hello Reaper")
        self.assertEqual(len(self.calls), 1)

    def test_model_mismatch_is_rejected(self) -> None:
        payload = self.payload()
        payload["model_id"] = "another-model"
        with self.assertRaisesRegex(ValueError, "not bound"):
            self.service.infer(payload)

    def test_unknown_fields_are_rejected(self) -> None:
        payload = self.payload()
        payload["command"] = "run shell"
        with self.assertRaisesRegex(ValueError, "unknown fields"):
            self.service.infer(payload)

    def test_context_overflow_is_rejected(self) -> None:
        payload = self.payload()
        payload["prompt"] = "x" * 250
        payload["max_new_tokens"] = 20
        with self.assertRaisesRegex(ValueError, "context window"):
            self.service.infer(payload)

    def test_invalid_numeric_values_are_rejected(self) -> None:
        payload = self.payload()
        payload["temperature"] = float("nan")
        with self.assertRaisesRegex(ValueError, "temperature"):
            self.service.infer(payload)

    def test_non_loopback_bind_is_rejected(self) -> None:
        with self.assertRaisesRegex(ValueError, "127.0.0.1"):
            create_server(self.service, host="0.0.0.0", port=8766)


if __name__ == "__main__":
    unittest.main()
