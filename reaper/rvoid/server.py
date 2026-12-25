"""Loopback-only HTTP host for the local RVoid Transformer runtime.

The Reaper language owns request policy and model contracts. This module is a
narrow user-space execution adapter for the existing local tensor implementation.
It never downloads weights, accepts model paths from requests, executes tools, or
binds to a non-loopback interface.
"""
from __future__ import annotations

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import math
from pathlib import Path
import threading
from typing import Any, Callable


REQUEST_SCHEMA = "rvoid.local-inference-request.v1"
RESULT_SCHEMA = "rvoid.local-inference-result.v1"
MAX_BODY_BYTES = 2 * 1024 * 1024
MAX_PROMPT_CHARS = 1_048_576
MAX_NEW_TOKENS = 4096


def _is_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


class RVoidInferenceService:
    def __init__(
        self,
        model: Any,
        tokenizer: Any,
        model_id: str,
        weights_sha256: str,
        *,
        generate_fn: Callable[..., str],
    ) -> None:
        if not isinstance(model_id, str) or not model_id.strip():
            raise ValueError("model_id must be non-empty")
        if not isinstance(weights_sha256, str) or len(weights_sha256) != 64:
            raise ValueError("weights_sha256 must be a SHA-256 hex digest")
        self.model = model
        self.tokenizer = tokenizer
        self.model_id = model_id
        self.weights_sha256 = weights_sha256.lower()
        self.generate_fn = generate_fn
        self._generation_lock = threading.Lock()

    def health(self) -> dict[str, Any]:
        return {
            "schema": "rvoid.local-inference-health.v1",
            "status": "ready",
            "model_id": self.model_id,
            "runtime": "reaper.rvoid.native.v1",
            "weights_sha256": self.weights_sha256,
            "context_tokens": self.model.config.context_tokens,
            "execution": "local_user_space",
            "network_scope": "loopback_only",
            "tools": False,
        }

    def infer(self, payload: Any) -> dict[str, Any]:
        if not isinstance(payload, dict):
            raise ValueError("request body must be a JSON object")
        allowed = {
            "schema", "request_id", "model_id", "prompt", "max_new_tokens",
            "temperature", "top_k", "top_p", "repetition_penalty", "seed",
        }
        if set(payload) - allowed:
            raise ValueError("request contains unknown fields")
        if payload.get("schema") != REQUEST_SCHEMA:
            raise ValueError("unsupported request schema")
        request_id = payload.get("request_id")
        if not isinstance(request_id, str) or not request_id.strip() or len(request_id) > 96:
            raise ValueError("request_id must be non-empty and at most 96 characters")
        if payload.get("model_id") != self.model_id:
            raise ValueError("requested model is not bound to this service")
        prompt = payload.get("prompt")
        if not isinstance(prompt, str) or not prompt or len(prompt) > MAX_PROMPT_CHARS:
            raise ValueError("prompt is empty or exceeds the input bound")

        max_new_tokens = payload.get("max_new_tokens", 512)
        temperature = payload.get("temperature", 0.2)
        top_k = payload.get("top_k", 50)
        top_p = payload.get("top_p", 0.95)
        repetition_penalty = payload.get("repetition_penalty", 1.05)
        seed = payload.get("seed")

        if not _is_int(max_new_tokens) or not 1 <= max_new_tokens <= MAX_NEW_TOKENS:
            raise ValueError("max_new_tokens must be in 1..4096")
        if isinstance(temperature, bool) or not isinstance(temperature, (int, float)) or not math.isfinite(temperature) or not 0 <= temperature <= 5:
            raise ValueError("temperature must be finite and in 0..5")
        if not _is_int(top_k) or not 0 <= top_k <= 4096:
            raise ValueError("top_k must be in 0..4096")
        if isinstance(top_p, bool) or not isinstance(top_p, (int, float)) or not math.isfinite(top_p) or not 0 < top_p <= 1:
            raise ValueError("top_p must be finite and in (0, 1]")
        if isinstance(repetition_penalty, bool) or not isinstance(repetition_penalty, (int, float)) or not math.isfinite(repetition_penalty) or not 0.5 <= repetition_penalty <= 2:
            raise ValueError("repetition_penalty must be finite and in 0.5..2")
        if seed is not None and (not _is_int(seed) or not 0 <= seed <= 4_294_967_295):
            raise ValueError("seed must be null or an unsigned 32-bit integer")

        input_tokens = self.tokenizer.encode(prompt)
        if not input_tokens:
            raise ValueError("prompt tokenization produced an empty sequence")
        if len(input_tokens) + max_new_tokens > self.model.config.context_tokens:
            raise ValueError("request exceeds the bound model context window")

        if not self._generation_lock.acquire(blocking=False):
            raise RuntimeError("local inference worker is busy; retry with a new request")
        try:
            output = self.generate_fn(
                self.model,
                self.tokenizer,
                prompt,
                max_new_tokens=max_new_tokens,
                temperature=float(temperature),
                top_k=top_k,
                top_p=float(top_p),
                repetition_penalty=float(repetition_penalty),
                seed=seed,
            )
        finally:
            self._generation_lock.release()

        if not isinstance(output, str) or len(output) > MAX_PROMPT_CHARS:
            raise RuntimeError("runtime returned an invalid or oversized output")
        output_tokens = len(self.tokenizer.encode(output))
        return {
            "schema": RESULT_SCHEMA,
            "request_id": request_id,
            "model_id": self.model_id,
            "text": output,
            "finish_reason": "length" if output_tokens >= max_new_tokens else "stop",
            "input_tokens": len(input_tokens),
            "output_tokens": output_tokens,
            "weights_sha256": self.weights_sha256,
            "execution": "local_user_space",
            "safety_state": "not_evaluated",
        }


def create_handler(service: RVoidInferenceService):
    class Handler(BaseHTTPRequestHandler):
        server_version = "RVoidLocal/1"

        def _send(self, status: int, payload: dict[str, Any]) -> None:
            raw = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(raw)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(raw)

        def do_GET(self) -> None:
            if self.path == "/v1/health":
                self._send(200, service.health())
            elif self.path == "/v1/models":
                self._send(200, {
                    "schema": "rvoid.local-model-list.v1",
                    "models": [{
                        "model_id": service.model_id,
                        "runtime": "reaper.rvoid.native.v1",
                        "tasks": ["chat", "reasoning", "coding", "summarization"],
                        "modalities": ["text", "code"],
                        "weights_sha256": service.weights_sha256,
                        "state": "bound",
                    }],
                })
            else:
                self._send(404, {"error": "not_found"})

        def do_POST(self) -> None:
            if self.path != "/v1/generate":
                self._send(404, {"error": "not_found"})
                return
            raw_length = self.headers.get("Content-Length")
            try:
                length = int(raw_length or "")
            except ValueError:
                self._send(411, {"error": "content_length_required"})
                return
            if length < 1 or length > MAX_BODY_BYTES:
                self._send(413, {"error": "request_body_out_of_range"})
                return
            raw = self.rfile.read(length)
            try:
                payload = json.loads(raw.decode("utf-8"))
                result = service.infer(payload)
            except (UnicodeDecodeError, json.JSONDecodeError, ValueError) as exc:
                self._send(400, {"error": "invalid_request", "detail": str(exc)})
                return
            except RuntimeError as exc:
                self._send(503, {"error": "runtime_unavailable", "detail": str(exc)})
                return
            self._send(200, result)

        def log_message(self, format: str, *args: Any) -> None:
            # Do not write prompt text, request payloads or model output to logs.
            return

    return Handler


def create_server(
    service: RVoidInferenceService,
    *,
    host: str = "127.0.0.1",
    port: int = 8766,
) -> ThreadingHTTPServer:
    if host != "127.0.0.1":
        raise ValueError("RVoid local host must bind to 127.0.0.1 only")
    if not _is_int(port) or not 1 <= port <= 65535:
        raise ValueError("port must be in 1..65535")
    return ThreadingHTTPServer((host, port), create_handler(service))


def main() -> int:
    import argparse
    import hashlib
    from .checkpoint import load_checkpoint
    from .generation import generate

    parser = argparse.ArgumentParser(prog="python -m reaper.rvoid.server")
    parser.add_argument("--model", required=True, help="trusted local checkpoint directory")
    parser.add_argument("--model-id", default=None, help="stable model id; defaults to the directory name")
    parser.add_argument("--port", type=int, default=8766)
    parser.add_argument("--device", default="cpu")
    args = parser.parse_args()

    model_dir = Path(args.model).expanduser().resolve(strict=True)
    if not model_dir.is_dir():
        raise SystemExit("--model must be an existing checkpoint directory")
    weights_path = model_dir / "weights.npz"
    if not weights_path.is_file():
        raise SystemExit("checkpoint weights.npz is missing")
    digest = hashlib.sha256(weights_path.read_bytes()).hexdigest()
    model, tokenizer, _ = load_checkpoint(model_dir, device=args.device)
    model_id = args.model_id or model_dir.name
    service = RVoidInferenceService(
        model, tokenizer, model_id, digest, generate_fn=generate
    )
    server = create_server(service, port=args.port)
    print(f"RVoid local inference ready at http://127.0.0.1:{args.port}")
    try:
        server.serve_forever(poll_interval=0.5)
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
