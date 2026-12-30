"""Optional, bounded Triton Generate API client for Reaper.

This adapter is deliberately separate from Reaper's offline reference neural
engine. It performs no network activity until a caller explicitly invokes a
client method, downloads no model and never changes device or driver state.
"""
from __future__ import annotations

import ipaddress
import json
import math
import re
import urllib.error
import urllib.parse
import urllib.request
import uuid
from dataclasses import dataclass
from typing import Any, Callable, Mapping
from urllib.parse import urlsplit

MODEL_NAME_PATTERN = re.compile(r"^[A-Za-z0-9_.-]{1,128}$")
MODEL_VERSION_PATTERN = re.compile(r"^[0-9]{1,12}$")
ALLOWED_PARAMETERS = frozenset(
    {"temperature", "top_p", "top_k", "max_tokens", "seed"}
)
DEFAULT_TIMEOUT_SECONDS = 30.0
DEFAULT_MAX_PROMPT_CHARS = 32_768
DEFAULT_MAX_RESPONSE_BYTES = 1_048_576


class _NoRedirectHandler(urllib.request.HTTPRedirectHandler):
    """Keep explicit bearer credentials and prompts on the configured origin."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


class TritonInferenceError(RuntimeError):
    """A stable, sanitized failure from the optional Triton adapter."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code
        self.message = message


@dataclass(frozen=True)
class TritonConfig:
    """Explicit connection settings; construction never opens a connection."""

    server_url: str
    model_name: str
    model_version: str | None = None
    timeout_seconds: float = DEFAULT_TIMEOUT_SECONDS
    max_prompt_chars: int = DEFAULT_MAX_PROMPT_CHARS
    max_response_bytes: int = DEFAULT_MAX_RESPONSE_BYTES
    bearer_token: str | None = None

    def __post_init__(self) -> None:
        _validate_server_url(self.server_url, self.bearer_token)
        if not isinstance(self.model_name, str) or not MODEL_NAME_PATTERN.fullmatch(self.model_name):
            raise ValueError("model_name must contain 1..128 safe model identifier characters")
        if self.model_version is not None and (
            not isinstance(self.model_version, str)
            or not MODEL_VERSION_PATTERN.fullmatch(self.model_version)
        ):
            raise ValueError("model_version must contain 1..12 decimal digits")
        if (
            isinstance(self.timeout_seconds, bool)
            or not isinstance(self.timeout_seconds, (int, float))
            or not math.isfinite(float(self.timeout_seconds))
            or not 0.1 <= float(self.timeout_seconds) <= 300.0
        ):
            raise ValueError("timeout_seconds must be finite and within [0.1, 300]")
        if (
            isinstance(self.max_prompt_chars, bool)
            or not isinstance(self.max_prompt_chars, int)
            or not 1 <= self.max_prompt_chars <= 1_000_000
        ):
            raise ValueError("max_prompt_chars must be within [1, 1000000]")
        if (
            isinstance(self.max_response_bytes, bool)
            or not isinstance(self.max_response_bytes, int)
            or not 1 <= self.max_response_bytes <= 16_777_216
        ):
            raise ValueError("max_response_bytes must be within [1, 16777216]")
        if self.bearer_token is not None and (
            not isinstance(self.bearer_token, str)
            or not self.bearer_token.strip()
            or "\r" in self.bearer_token
            or "\n" in self.bearer_token
        ):
            raise ValueError("bearer_token must be a non-empty single-line string")


@dataclass(frozen=True)
class TritonGenerateResult:
    """Validated text completion returned by a Triton Generate endpoint."""

    request_id: str
    model_name: str
    model_version: str
    text: str
    provider: str = "nvidia-triton"


def _validate_server_url(server_url: str, bearer_token: str | None) -> None:
    if not isinstance(server_url, str) or not server_url:
        raise ValueError("server_url must be a non-empty absolute URL")
    parsed = urlsplit(server_url)
    if parsed.scheme not in {"http", "https"} or not parsed.hostname:
        raise ValueError("server_url must use http or https and include a host")
    if parsed.username is not None or parsed.password is not None:
        raise ValueError("server_url must not contain embedded credentials")
    if parsed.query or parsed.fragment:
        raise ValueError("server_url must not contain a query string or fragment")
    try:
        _ = parsed.port
    except ValueError as error:
        raise ValueError("server_url contains an invalid port") from error
    if parsed.scheme == "http":
        host = parsed.hostname.lower()
        try:
            loopback = ipaddress.ip_address(host).is_loopback
        except ValueError:
            loopback = host == "localhost"
        if not loopback:
            raise ValueError("non-loopback Triton endpoints require https")


def _endpoint(config: TritonConfig, suffix: str) -> str:
    return config.server_url.rstrip("/") + "/" + suffix.lstrip("/")


def _json_object(data: bytes, label: str) -> dict[str, Any]:
    try:
        decoded = json.loads(data.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise TritonInferenceError("INVALID_JSON", f"Triton returned invalid {label} JSON") from error
    if not isinstance(decoded, dict):
        raise TritonInferenceError("INVALID_RESPONSE", f"Triton {label} response must be a JSON object")
    return decoded


def _validate_parameters(parameters: Mapping[str, Any] | None) -> dict[str, Any]:
    if parameters is None:
        return {}
    if not isinstance(parameters, Mapping):
        raise TypeError("parameters must be a mapping of approved scalar values")
    unknown = set(parameters) - ALLOWED_PARAMETERS
    if unknown:
        raise ValueError("unsupported Triton generation parameter: " + ", ".join(sorted(unknown)))

    checked: dict[str, Any] = {}
    for name, value in parameters.items():
        if name in {"temperature", "top_p"}:
            if isinstance(value, bool) or not isinstance(value, (int, float)):
                raise TypeError(f"{name} must be a finite number")
            number = float(value)
            if not math.isfinite(number):
                raise ValueError(f"{name} must be finite")
            maximum = 2.0 if name == "temperature" else 1.0
            minimum = 0.0 if name == "temperature" else 0.000001
            if not minimum <= number <= maximum:
                raise ValueError(f"{name} must be within [{minimum}, {maximum}]")
            checked[name] = number
        elif name in {"top_k", "max_tokens", "seed"}:
            if isinstance(value, bool) or not isinstance(value, int):
                raise TypeError(f"{name} must be an integer")
            if name == "top_k" and not 0 <= value <= 1000:
                raise ValueError("top_k must be within [0, 1000]")
            if name == "max_tokens" and not 1 <= value <= 8192:
                raise ValueError("max_tokens must be within [1, 8192]")
            if name == "seed" and not -(2**31) <= value < 2**31:
                raise ValueError("seed must fit a signed 32-bit integer")
            checked[name] = value
    return checked


class TritonGenerateClient:
    """Synchronous client for Triton's provisional HTTP Generate API.

    The client accepts a callable opener for deterministic tests. Production
    callers may use the default urllib transport. Streaming is not implemented:
    SSE must be handled by a separately bounded reader that checks every event.
    """

    def __init__(
        self,
        config: TritonConfig,
        opener: Callable[..., Any] | None = None,
    ) -> None:
        self.config = config
        self._opener = opener or urllib.request.build_opener(_NoRedirectHandler()).open

    def _request(
        self,
        method: str,
        suffix: str,
        payload: Mapping[str, Any] | None = None,
        *,
        response_limit: int | None = None,
    ) -> bytes:
        headers = {"Accept": "application/json"}
        body = None
        if payload is not None:
            try:
                body = json.dumps(
                    payload, ensure_ascii=False, separators=(",", ":"), allow_nan=False
                ).encode("utf-8")
            except (TypeError, ValueError) as error:
                raise TritonInferenceError("INVALID_REQUEST", "request cannot be encoded as finite JSON") from error
            headers["Content-Type"] = "application/json"
        if self.config.bearer_token:
            headers["Authorization"] = "Bearer " + self.config.bearer_token

        request = urllib.request.Request(
            _endpoint(self.config, suffix), data=body, headers=headers, method=method
        )
        maximum = response_limit or self.config.max_response_bytes
        try:
            with self._opener(request, timeout=float(self.config.timeout_seconds)) as response:
                status = getattr(response, "status", 200)
                if status < 200 or status >= 300:
                    raise TritonInferenceError("HTTP_ERROR", f"Triton returned HTTP status {status}")
                response_headers = getattr(response, "headers", None)
                content_type = response_headers.get("Content-Type", "") if response_headers else ""
                if content_type and "application/json" not in content_type and method == "POST":
                    raise TritonInferenceError("INVALID_CONTENT_TYPE", "Triton generate response is not JSON")
                content = response.read(maximum + 1)
        except urllib.error.HTTPError as error:
            # Never include the URL or server-supplied body in a raised message.
            raise TritonInferenceError("HTTP_ERROR", f"Triton returned HTTP status {error.code}") from error
        except TritonInferenceError:
            raise
        except (urllib.error.URLError, TimeoutError, OSError) as error:
            raise TritonInferenceError("CONNECTION_FAILED", "could not reach the configured Triton endpoint") from error

        if len(content) > maximum:
            raise TritonInferenceError("RESPONSE_TOO_LARGE", "Triton response exceeded the configured byte limit")
        return content

    def server_ready(self) -> bool:
        try:
            self._request("GET", "v2/health/ready", response_limit=4096)
        except TritonInferenceError as error:
            if error.code == "HTTP_ERROR":
                return False
            raise
        return True

    def model_ready(self) -> bool:
        model = urllib.parse.quote(self.config.model_name, safe="")
        suffix = f"v2/models/{model}"
        if self.config.model_version is not None:
            suffix += "/versions/" + self.config.model_version
        try:
            self._request("GET", suffix + "/ready", response_limit=4096)
        except TritonInferenceError as error:
            if error.code == "HTTP_ERROR":
                return False
            raise
        return True

    def generate(
        self,
        text_input: str,
        *,
        parameters: Mapping[str, Any] | None = None,
        request_id: str | None = None,
    ) -> TritonGenerateResult:
        if not isinstance(text_input, str) or not text_input.strip():
            raise ValueError("text_input must be non-empty text")
        if len(text_input) > self.config.max_prompt_chars:
            raise ValueError("text_input exceeds the configured character limit")
        if "\x00" in text_input:
            raise ValueError("text_input must not contain NUL characters")

        identifier = str(uuid.uuid4()) if request_id is None else request_id
        if not isinstance(identifier, str) or not identifier or len(identifier) > 128:
            raise ValueError("request_id must contain 1..128 characters")

        request = {
            "id": identifier,
            "text_input": text_input,
            "parameters": _validate_parameters(parameters),
        }
        model = urllib.parse.quote(self.config.model_name, safe="")
        suffix = f"v2/models/{model}"
        if self.config.model_version is not None:
            suffix += "/versions/" + self.config.model_version
        raw = self._request("POST", suffix + "/generate", request)
        result = _json_object(raw, "generate")

        expected = {"id", "model_name", "model_version", "text_output"}
        if not expected.issubset(result):
            raise TritonInferenceError("INVALID_RESPONSE", "Triton generate response is missing required fields")
        if result["id"] != identifier:
            raise TritonInferenceError("REQUEST_ID_MISMATCH", "Triton response request id does not match")
        if result["model_name"] != self.config.model_name:
            raise TritonInferenceError("MODEL_MISMATCH", "Triton response names a different model")
        if not isinstance(result["model_version"], str):
            raise TritonInferenceError("INVALID_RESPONSE", "Triton model_version must be text")
        if not isinstance(result["text_output"], str):
            raise TritonInferenceError("INVALID_RESPONSE", "Triton text_output must be text")
        if self.config.model_version is not None and result["model_version"] != self.config.model_version:
            raise TritonInferenceError("MODEL_VERSION_MISMATCH", "Triton response returned a different model version")
        if len(result["text_output"]) > self.config.max_response_bytes:
            raise TritonInferenceError("RESPONSE_TOO_LARGE", "Triton text output exceeded the configured limit")

        return TritonGenerateResult(
            request_id=identifier,
            model_name=result["model_name"],
            model_version=result["model_version"],
            text=result["text_output"],
        )
