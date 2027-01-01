from __future__ import annotations

import json
import unittest
import urllib.error

from reaper.triton_inference import (
    TritonConfig,
    TritonGenerateClient,
    TritonInferenceError,
)


class FakeResponse:
    def __init__(self, body: bytes = b"", status: int = 200, content_type: str = "application/json") -> None:
        self.body = body
        self.status = status
        self.headers = {"Content-Type": content_type}

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc, traceback):
        return False

    def read(self, limit: int = -1) -> bytes:
        return self.body[:limit]


class FakeOpener:
    def __init__(self, responses):
        self.responses = list(responses)
        self.requests = []

    def __call__(self, request, timeout):
        self.requests.append((request, timeout))
        return self.responses.pop(0)


class TritonConfigTests(unittest.TestCase):
    def test_requires_http_or_https_absolute_url_and_safe_model_name(self):
        with self.assertRaises(ValueError):
            TritonConfig("file:///tmp/triton", "planner")
        with self.assertRaises(ValueError):
            TritonConfig("http://user:pass@localhost:8000", "planner")
        with self.assertRaises(ValueError):
            TritonConfig("http://localhost:8000?token=x", "planner")
        with self.assertRaises(ValueError):
            TritonConfig("http://localhost:8000", "../planner")
        with self.assertRaises(ValueError):
            TritonConfig("http://example.com:8000", "planner", bearer_token="secret")
        with self.assertRaises(ValueError):
            TritonConfig("http://example.com:8000", "planner")
        self.assertEqual(TritonConfig("http://127.0.0.1:8000", "planner").model_name, "planner")

    def test_validates_bounds_and_model_version(self):
        with self.assertRaises(ValueError):
            TritonConfig("http://localhost:8000", "planner", model_version="../1")
        with self.assertRaises(ValueError):
            TritonConfig("http://localhost:8000", "planner", timeout_seconds=0)
        with self.assertRaises(ValueError):
            TritonConfig("http://localhost:8000", "planner", max_response_bytes=20_000_000)


class TritonGenerateTests(unittest.TestCase):
    def setUp(self):
        self.config = TritonConfig(
            "http://127.0.0.1:8000", "planner", model_version="1", timeout_seconds=4
        )

    def test_generate_sends_generate_extension_payload_and_validates_response(self):
        body = json.dumps({
            "id": "req-1",
            "model_name": "planner",
            "model_version": "1",
            "text_output": "done",
        }).encode()
        opener = FakeOpener([FakeResponse(body)])
        client = TritonGenerateClient(self.config, opener=opener)

        result = client.generate(
            "summarize",
            parameters={"temperature": 0.2, "top_p": 0.9, "max_tokens": 128},
            request_id="req-1",
        )

        request, timeout = opener.requests[0]
        self.assertEqual(request.full_url, "http://127.0.0.1:8000/v2/models/planner/versions/1/generate")
        self.assertEqual(request.get_method(), "POST")
        self.assertEqual(json.loads(request.data), {
            "id": "req-1",
            "text_input": "summarize",
            "parameters": {"temperature": 0.2, "top_p": 0.9, "max_tokens": 128},
        })
        self.assertEqual(timeout, 4.0)
        self.assertEqual(result.text, "done")
        self.assertEqual(result.provider, "nvidia-triton")

    def test_model_and_server_ready_use_bounded_get_requests(self):
        opener = FakeOpener([FakeResponse(), FakeResponse()])
        client = TritonGenerateClient(self.config, opener=opener)
        self.assertTrue(client.server_ready())
        self.assertTrue(client.model_ready())
        self.assertEqual(opener.requests[0][0].full_url, "http://127.0.0.1:8000/v2/health/ready")
        self.assertEqual(opener.requests[1][0].full_url, "http://127.0.0.1:8000/v2/models/planner/versions/1/ready")
        self.assertEqual(opener.requests[0][0].get_method(), "GET")

    def test_auth_header_is_sent_only_for_explicit_https_configuration(self):
        config = TritonConfig("https://triton.example.test", "planner", bearer_token="secret")
        opener = FakeOpener([FakeResponse(json.dumps({
            "id": "req-2", "model_name": "planner", "model_version": "1", "text_output": "ok"
        }).encode())])
        TritonGenerateClient(config, opener=opener).generate("hi", request_id="req-2")
        self.assertEqual(opener.requests[0][0].get_header("Authorization"), "Bearer secret")

    def test_rejects_empty_prompt_oversized_prompt_nul_and_request_id(self):
        client = TritonGenerateClient(self.config, opener=FakeOpener([]))
        for prompt in ("", "   ", "hello\x00world"):
            with self.subTest(prompt=prompt):
                with self.assertRaises(ValueError):
                    client.generate(prompt)
        for request_id in ("", "x" * 129):
            with self.subTest(request_id=request_id):
                with self.assertRaises(ValueError):
                    client.generate("hello", request_id=request_id)
        bounded = TritonGenerateClient(
            TritonConfig("http://localhost:8000", "planner", max_prompt_chars=3),
            opener=FakeOpener([]),
        )
        with self.assertRaisesRegex(ValueError, "character limit"):
            bounded.generate("long")

    def test_rejects_unknown_or_invalid_generation_parameters(self):
        client = TritonGenerateClient(self.config, opener=FakeOpener([]))
        with self.assertRaisesRegex(ValueError, "unsupported"):
            client.generate("hello", parameters={"arbitrary_model_hook": True})
        with self.assertRaisesRegex(ValueError, "temperature"):
            client.generate("hello", parameters={"temperature": float("nan")})
        with self.assertRaisesRegex(ValueError, "max_tokens"):
            client.generate("hello", parameters={"max_tokens": 0})

    def test_rejects_malformed_and_mismatched_server_responses(self):
        client = TritonGenerateClient(self.config, opener=FakeOpener([FakeResponse(b"not-json")]))
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello", request_id="req-3")
        self.assertEqual(caught.exception.code, "INVALID_JSON")

        wrong_id = json.dumps({
            "id": "other", "model_name": "planner", "model_version": "1", "text_output": "x"
        }).encode()
        client = TritonGenerateClient(self.config, opener=FakeOpener([FakeResponse(wrong_id)]))
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello", request_id="req-3")
        self.assertEqual(caught.exception.code, "REQUEST_ID_MISMATCH")

        wrong_model = json.dumps({
            "id": "req-3", "model_name": "other", "model_version": "1", "text_output": "x"
        }).encode()
        client = TritonGenerateClient(self.config, opener=FakeOpener([FakeResponse(wrong_model)]))
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello", request_id="req-3")
        self.assertEqual(caught.exception.code, "MODEL_MISMATCH")

    def test_rejects_unrequested_model_version(self):
        body = json.dumps({
            "id": "req-version", "model_name": "planner", "model_version": "2", "text_output": "x"
        }).encode()
        client = TritonGenerateClient(self.config, opener=FakeOpener([FakeResponse(body)]))
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello", request_id="req-version")
        self.assertEqual(caught.exception.code, "MODEL_VERSION_MISMATCH")

    def test_rejects_oversized_responses_and_wrong_content_type(self):
        config = TritonConfig("http://localhost:8000", "planner", max_response_bytes=128)
        client = TritonGenerateClient(config, opener=FakeOpener([FakeResponse(b"x" * 129)]))
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello")
        self.assertEqual(caught.exception.code, "RESPONSE_TOO_LARGE")

        client = TritonGenerateClient(
            self.config, opener=FakeOpener([FakeResponse(b"{}", content_type="text/plain")])
        )
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello")
        self.assertEqual(caught.exception.code, "INVALID_CONTENT_TYPE")

    def test_http_errors_are_sanitized_and_readiness_returns_false(self):
        client = TritonGenerateClient(
            self.config,
            opener=FakeOpener([FakeResponse(status=503), FakeResponse(status=503)]),
        )
        self.assertFalse(client.server_ready())
        self.assertFalse(client.model_ready())

    def test_connection_errors_are_reported_without_echoing_endpoint_or_token(self):
        def fail(request, timeout):
            raise urllib.error.URLError("private endpoint secret details")

        client = TritonGenerateClient(self.config, opener=fail)
        with self.assertRaises(TritonInferenceError) as caught:
            client.generate("hello")
        self.assertEqual(caught.exception.code, "CONNECTION_FAILED")
        self.assertNotIn("private endpoint", str(caught.exception))


if __name__ == "__main__":
    unittest.main()
