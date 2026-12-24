"""Loopback HTTP host for trusted Reaper web applications.

Application behavior is authored in .rpr. This module is the bounded host
adapter for sockets, HTTP framing, request decoding and response delivery.
It is not a PHP interpreter and does not execute source supplied by clients.
"""
from __future__ import annotations

import argparse
import hmac
import html
import ipaddress
import json
import mimetypes
import os
import re
import socket
import sys
import threading
from dataclasses import dataclass
from http.cookies import SimpleCookie
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any, Iterable, Mapping
from urllib.parse import parse_qs, unquote_to_bytes, urlsplit


SCHEMA = "reaper.web.response/v1"
MAX_ROUTES = 256
MAX_HEADERS = 64
MAX_HEADER_BYTES = 32 * 1024
MAX_HEADER_VALUE = 8 * 1024
MAX_TEMPLATE_BYTES = 1024 * 1024
MAX_STATIC_BYTES = 8 * 1024 * 1024
MAX_OUTPUT_BYTES = 4 * 1024 * 1024
MAX_PATH_BYTES = 4096
METHODS = frozenset({"GET", "HEAD", "POST", "PUT", "PATCH", "DELETE", "OPTIONS"})
_IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
_HEADER_NAME = re.compile(r"^[!#$%&'*+.^_`|~0-9A-Za-z-]+$")
_TEMPLATE_SLOT = re.compile(r"{{\s*([A-Za-z_][A-Za-z0-9_]*)\s*}}")
_BAD_PERCENT = re.compile(r"%(?![0-9A-Fa-f]{2})")
_HOP_BY_HOP = frozenset({
    "connection", "content-length", "keep-alive", "proxy-authenticate",
    "proxy-authorization", "te", "trailer", "transfer-encoding", "upgrade",
})


class WebRuntimeError(ValueError):
    """Invalid Reaper web application or unsupported HTTP operation."""


@dataclass(frozen=True, slots=True)
class Route:
    method: str
    path: str
    segments: tuple[str, ...]
    handler: str
    authentication: str
    capability: str | None
    max_body_bytes: int


@dataclass(frozen=True, slots=True)
class WebResponse:
    status: int
    headers: tuple[tuple[str, str], ...]
    body: bytes


def _inside(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
        return True
    except ValueError:
        return False


def _require_loopback(host: str) -> ipaddress.IPv4Address | ipaddress.IPv6Address:
    try:
        address = ipaddress.ip_address(host)
    except ValueError as error:
        raise WebRuntimeError("host must be a numeric IPv4 or IPv6 loopback address") from error
    if not address.is_loopback:
        raise WebRuntimeError("Reaper Web Runtime listens on loopback addresses only")
    return address


def _decode_path(raw_path: str) -> tuple[str, ...]:
    if not isinstance(raw_path, str) or not raw_path.startswith("/"):
        raise WebRuntimeError("request target must use origin-form path syntax")
    if len(raw_path.encode("utf-8")) > MAX_PATH_BYTES:
        raise WebRuntimeError("request path exceeds the configured limit")
    if "?" in raw_path or "#" in raw_path or "\\" in raw_path:
        raise WebRuntimeError("path contains a forbidden delimiter")
    if raw_path == "/":
        return ()
    trimmed = raw_path[:-1] if raw_path.endswith("/") else raw_path
    raw_segments = trimmed[1:].split("/")
    if not raw_segments or any(not part for part in raw_segments):
        raise WebRuntimeError("empty path segments are not accepted")
    decoded: list[str] = []
    for part in raw_segments:
        if _BAD_PERCENT.search(part):
            raise WebRuntimeError("path contains an invalid percent escape")
        try:
            value = unquote_to_bytes(part).decode("utf-8", errors="strict")
        except UnicodeError as error:
            raise WebRuntimeError("path is not valid UTF-8") from error
        if value in {".", ".."} or "/" in value or "\\" in value:
            raise WebRuntimeError("path traversal and encoded separators are not accepted")
        if any(ord(character) < 32 or ord(character) == 127 for character in value):
            raise WebRuntimeError("path contains a control character")
        decoded.append(value)
    return tuple(decoded)


def _route_segments(path: str) -> tuple[str, ...]:
    if not isinstance(path, str) or not path.startswith("/") or len(path) > 2048:
        raise WebRuntimeError("route path must be an absolute path of at most 2048 characters")
    if "?" in path or "#" in path or "\\" in path or "//" in path:
        raise WebRuntimeError("route path contains a forbidden delimiter")
    if path == "/":
        return ()
    normal = path[:-1] if path.endswith("/") else path
    segments = tuple(normal[1:].split("/"))
    parameters: set[str] = set()
    for segment in segments:
        match = re.fullmatch(r"\{([A-Za-z_][A-Za-z0-9_]*)\}", segment)
        if match:
            name = match.group(1)
            if name in parameters:
                raise WebRuntimeError("route parameter names must be unique")
            parameters.add(name)
            continue
        if segment in {"", ".", ".."} or not re.fullmatch(r"[A-Za-z0-9._~-]+", segment):
            raise WebRuntimeError("route path contains an invalid static segment")
    return segments


def _json_encode(value: Any) -> str:
    try:
        encoded = json.dumps(
            value, ensure_ascii=False, allow_nan=False,
            separators=(",", ":"), sort_keys=True,
        )
    except (TypeError, ValueError, RecursionError) as error:
        raise WebRuntimeError(f"value cannot be encoded as JSON: {error}") from error
    if len(encoded.encode("utf-8")) > MAX_OUTPUT_BYTES:
        raise WebRuntimeError("JSON response exceeds the output budget")
    return encoded


def _pairs_to_mapping(value: Any) -> dict[str, Any]:
    if isinstance(value, dict):
        pairs = value.items()
    elif isinstance(value, list):
        pairs = value
    else:
        raise WebRuntimeError("template values must be a map or a list of key/value pairs")
    result: dict[str, Any] = {}
    for pair in pairs:
        if isinstance(value, dict):
            key, item = pair
        else:
            if not isinstance(pair, (list, tuple)) or len(pair) != 2:
                raise WebRuntimeError("template values must contain two-item pairs")
            key, item = pair
        if not isinstance(key, str) or not _IDENTIFIER.fullmatch(key):
            raise WebRuntimeError("template keys must be Reaper identifiers")
        if key in result:
            raise WebRuntimeError(f"duplicate template value: {key}")
        result[key] = item
    return result


def _normalise_headers(headers: Any) -> tuple[tuple[str, str], ...]:
    if isinstance(headers, dict):
        source: Iterable[tuple[Any, Any]] = headers.items()
    elif isinstance(headers, (list, tuple)):
        source = headers
    else:
        raise WebRuntimeError("response headers must be a map or a list of pairs")

    result: list[tuple[str, str]] = []
    seen: set[str] = set()
    for pair in source:
        if not isinstance(pair, (list, tuple)) or len(pair) != 2:
            raise WebRuntimeError("each response header must be a name/value pair")
        name, value = pair
        if not isinstance(name, str) or not _HEADER_NAME.fullmatch(name):
            raise WebRuntimeError("response header name is invalid")
        if not isinstance(value, str) or any(ord(character) < 32 or ord(character) == 127 for character in value):
            raise WebRuntimeError("response header value must not contain control characters")
        lower = name.casefold()
        if lower in _HOP_BY_HOP:
            raise WebRuntimeError(f"response header is controlled by the HTTP host: {name}")
        if lower in seen and lower != "set-cookie":
            raise WebRuntimeError(f"duplicate response header: {name}")
        if len(value.encode("utf-8")) > MAX_HEADER_VALUE:
            raise WebRuntimeError(f"response header value exceeds its limit: {name}")
        seen.add(lower)
        result.append((name, value))
        if len(result) > MAX_HEADERS:
            raise WebRuntimeError("response contains too many headers")
    return tuple(result)


class ReaperWebApplication:
    """Load a trusted .rpr application and dispatch requests through Reaper."""

    def __init__(
        self,
        entry: str | Path,
        *,
        max_steps: int = 250_000,
        max_call_depth: int = 128,
        max_collection_items: int = 20_000,
        max_text_length: int = 1_000_000,
        max_body_bytes: int = 1_048_576,
        max_output_bytes: int = MAX_OUTPUT_BYTES,
        bearer_token: str | None = None,
        capabilities: Iterable[str] = (),
    ) -> None:
        original = Path(entry).expanduser()
        if original.is_symlink():
            raise WebRuntimeError("application entry point must not be a symbolic link")
        try:
            self.entry = original.resolve(strict=True)
        except OSError as error:
            raise WebRuntimeError(f"application entry point is unavailable: {error}") from error
        if not self.entry.is_file() or self.entry.suffix.casefold() != ".rpr":
            raise WebRuntimeError("web application entry point must be a .rpr file")
        self.root = self.entry.parent
        for name, value in (
            ("max_steps", max_steps),
            ("max_call_depth", max_call_depth),
            ("max_collection_items", max_collection_items),
            ("max_text_length", max_text_length),
            ("max_body_bytes", max_body_bytes),
            ("max_output_bytes", max_output_bytes),
        ):
            if isinstance(value, bool) or not isinstance(value, int) or value < 1:
                raise WebRuntimeError(f"{name} must be a positive integer")
        if max_body_bytes > 16 * 1024 * 1024 or max_output_bytes > MAX_OUTPUT_BYTES:
            raise WebRuntimeError("configured HTTP body/output budget exceeds the hard limit")
        self.max_steps = max_steps
        self.max_call_depth = max_call_depth
        self.max_collection_items = max_collection_items
        self.max_text_length = max_text_length
        self.max_body_bytes = max_body_bytes
        self.max_output_bytes = max_output_bytes
        self.bearer_token = bearer_token
        if isinstance(capabilities, (str, bytes)):
            raise WebRuntimeError("capabilities must be an iterable of individual names")
        try:
            self.capabilities = frozenset(capabilities)
        except TypeError as error:
            raise WebRuntimeError("capabilities must be an iterable of names") from error
        if any(not isinstance(item, str) or not item or len(item) > 128 for item in self.capabilities):
            raise WebRuntimeError("capability names must be non-empty text of at most 128 characters")

        try:
            self.source = self.entry.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            raise WebRuntimeError(f"cannot read application source: {error}") from error
        if len(self.source.encode("utf-8")) > 2_000_000:
            raise WebRuntimeError("application source exceeds the two-megabyte limit")
        self._verify_import_graph()
        self.routes = self._load_routes()
        self._route_shapes = {
            (route.method, tuple("{}" if segment.startswith("{") else segment for segment in route.segments))
            for route in self.routes
        }

    @property
    def _stdlib_root(self) -> Path:
        return (Path(__file__).resolve().parent / "stdlib").resolve()

    def _verify_import_graph(self) -> None:
        from .runtime import Interpreter

        probe = Interpreter(
            output=lambda _line: None,
            max_steps=min(self.max_steps, 100_000),
            max_call_depth=self.max_call_depth,
            max_collection_items=self.max_collection_items,
            max_text_length=self.max_text_length,
            allow_native_ffi=False,
            max_heap_bytes=16 * 1024 * 1024,
            max_open_resources=4,
        )
        try:
            graph = probe.module_loader.scan(str(self.entry))
        except Exception as error:
            raise WebRuntimeError(f"cannot verify application import graph: {error}") from error
        allowed_roots = (self.root.resolve(), self._stdlib_root)
        for filename in graph:
            dependency = Path(filename).resolve()
            if not dependency.is_file() or not any(_inside(dependency, root) for root in allowed_roots):
                raise WebRuntimeError(f"application import escapes its workspace: {dependency}")

    def _new_interpreter(self, request: dict[str, Any] | None = None):
        from .runtime import Interpreter

        interpreter = Interpreter(
            output=lambda _line: None,
            max_steps=self.max_steps,
            max_call_depth=self.max_call_depth,
            max_collection_items=self.max_collection_items,
            max_text_length=self.max_text_length,
            allow_native_ffi=False,
            max_heap_bytes=16 * 1024 * 1024,
            max_open_resources=4,
        )
        interpreter.globals.define("__reaper_web_json_encode", _json_encode)
        interpreter.globals.define(
            "__reaper_web_escape_html",
            lambda value: html.escape(str(value), quote=True),
        )
        interpreter.globals.define(
            "__reaper_web_render_template",
            lambda name, values: self.render_template(name, values),
        )
        if request is not None:
            interpreter.globals.define("web_request", request)
        return interpreter

    def _evaluate(self, expression: str, request: dict[str, Any] | None = None) -> Any:
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*\(\)", expression) and not re.fullmatch(
            r"[A-Za-z_][A-Za-z0-9_]*\(web_request\)", expression
        ):
            raise WebRuntimeError("internal handler expression is not a Reaper symbol call")
        interpreter = self._new_interpreter(request)
        source = (
            self.source.rstrip()
            + "\n\nmake __reaper_web_result := "
            + expression
            + "\n"
        )
        try:
            interpreter.run(source, filename=str(self.entry), engine="treewalk")
            return interpreter.globals.get("__reaper_web_result")
        except Exception as error:
            raise WebRuntimeError(f"Reaper application execution failed: {error}") from error

    def _load_routes(self) -> tuple[Route, ...]:
        raw_routes = self._evaluate("web_routes()")
        if not isinstance(raw_routes, list) or len(raw_routes) > MAX_ROUTES:
            raise WebRuntimeError("web_routes() must return a list of at most 256 route definitions")
        routes: list[Route] = []
        seen: set[tuple[str, tuple[str, ...]]] = set()
        for index, raw in enumerate(raw_routes):
            if not isinstance(raw, (list, tuple)) or not 3 <= len(raw) <= 6:
                raise WebRuntimeError(f"route {index} must contain 3 to 6 fields")
            method, path, handler = raw[:3]
            if not isinstance(method, str) or method.upper() not in METHODS:
                raise WebRuntimeError(f"route {index} has an unsupported HTTP method")
            method = method.upper()
            if not isinstance(handler, str) or not _IDENTIFIER.fullmatch(handler):
                raise WebRuntimeError(f"route {index} handler must be a Reaper function name")
            segments = _route_segments(path)
            shape = (method, tuple("{}" if re.fullmatch(r"\{[A-Za-z_][A-Za-z0-9_]*\}", item) else item for item in segments))
            if shape in seen:
                raise WebRuntimeError(f"route {index} duplicates an earlier route pattern")
            seen.add(shape)
            authentication = raw[3] if len(raw) >= 4 else "none"
            capability = raw[4] if len(raw) >= 5 else None
            body_limit = raw[5] if len(raw) >= 6 else self.max_body_bytes
            if not isinstance(authentication, str) or authentication not in {"none", "bearer"}:
                raise WebRuntimeError(f"route {index} authentication must be 'none' or 'bearer'")
            if capability is not None and (
                not isinstance(capability, str) or not capability or len(capability) > 128
            ):
                raise WebRuntimeError(f"route {index} capability must be non-empty text")
            if isinstance(body_limit, bool) or not isinstance(body_limit, int) or not 0 <= body_limit <= self.max_body_bytes:
                raise WebRuntimeError(f"route {index} body limit is outside the application budget")
            routes.append(Route(method, path, segments, handler, authentication, capability, body_limit))
        return tuple(routes)

    def render_template(self, name: str, values: Any) -> str:
        if not isinstance(name, str) or not name or len(name) > 128:
            raise WebRuntimeError("template name must be non-empty text")
        relative = Path(name)
        if "\\" in name or relative.is_absolute() or relative.suffix.casefold() not in {".html", ".txt"}:
            raise WebRuntimeError("templates must be relative .html or .txt files")
        if any(part in {"", ".", ".."} for part in relative.parts):
            raise WebRuntimeError("template path traversal is not allowed")
        template_root = self.root / "templates"
        if template_root.is_symlink():
            raise WebRuntimeError("template directory must not be a symbolic link")
        target = template_root / relative
        current = template_root
        for part in relative.parts:
            current = current / part
            if current.is_symlink():
                raise WebRuntimeError("template symlink traversal is not allowed")
        try:
            resolved = target.resolve(strict=True)
        except OSError as error:
            raise WebRuntimeError(f"template not found: {name}") from error
        if target.is_symlink() or not _inside(resolved, template_root.resolve()) or not resolved.is_file():
            raise WebRuntimeError("template path escapes the application template directory")
        if resolved.stat().st_size > MAX_TEMPLATE_BYTES:
            raise WebRuntimeError("template exceeds the one-megabyte limit")
        try:
            template = resolved.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            raise WebRuntimeError(f"cannot read template: {error}") from error
        replacements = _pairs_to_mapping(values)

        def substitute(match: re.Match[str]) -> str:
            key = match.group(1)
            if key not in replacements:
                raise WebRuntimeError(f"template value is missing: {key}")
            return html.escape(str(replacements[key]), quote=True)

        rendered = _TEMPLATE_SLOT.sub(substitute, template)
        if len(rendered.encode("utf-8")) > self.max_output_bytes:
            raise WebRuntimeError("rendered template exceeds the output budget")
        return rendered

    def _read_static(self, path: str) -> WebResponse | None:
        if not path.startswith("/static/"):
            return None
        relative = path[len("/static/"):]
        if not relative:
            return None
        parts = relative.split("/")
        if any(part in {"", ".", ".."} or "\\" in part for part in parts):
            raise WebRuntimeError("static asset path is invalid")
        root = self.root / "public"
        if root.is_symlink() or not root.is_dir():
            return None
        target = root.joinpath(*parts)
        if any((root.joinpath(*parts[:index])).is_symlink() for index in range(1, len(parts) + 1)):
            raise WebRuntimeError("static asset symlink traversal is not allowed")
        try:
            resolved = target.resolve(strict=True)
        except OSError:
            return None
        if not _inside(resolved, root.resolve()) or not resolved.is_file():
            raise WebRuntimeError("static asset path escapes the public directory")
        if resolved.stat().st_size > MAX_STATIC_BYTES:
            raise WebRuntimeError("static asset exceeds the eight-megabyte limit")
        body = resolved.read_bytes()
        content_type = mimetypes.guess_type(resolved.name)[0] or "application/octet-stream"
        return WebResponse(200, (("Content-Type", content_type), ("Cache-Control", "public, max-age=300")), body)

    @staticmethod
    def _match_route(route: Route, path_segments: tuple[str, ...]) -> dict[str, str] | None:
        if len(route.segments) != len(path_segments):
            return None
        params: dict[str, str] = {}
        for pattern, actual in zip(route.segments, path_segments):
            match = re.fullmatch(r"\{([A-Za-z_][A-Za-z0-9_]*)\}", pattern)
            if match:
                params[match.group(1)] = actual
            elif pattern != actual:
                return None
        return params

    @staticmethod
    def _parse_body(
        body: bytes,
        headers: Mapping[str, str],
    ) -> tuple[str, Any, Any]:
        try:
            text = body.decode("utf-8", errors="strict")
        except UnicodeError as error:
            raise WebRuntimeError("request body must be UTF-8 text") from error
        media_type = headers.get("content-type", "").split(";", 1)[0].strip().casefold()
        content_encoding = headers.get("content-encoding", "").strip().casefold()
        if content_encoding not in {"", "identity"}:
            raise WebRuntimeError("compressed request bodies are not supported")
        if not body:
            return "", None, None
        if media_type == "application/json":
            def reject_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
                result: dict[str, Any] = {}
                for key, value in pairs:
                    if key in result:
                        raise ValueError(f"duplicate JSON object key: {key}")
                    result[key] = value
                return result

            try:
                value = json.loads(
                    text,
                    parse_constant=lambda item: (_ for _ in ()).throw(ValueError(item)),
                    object_pairs_hook=reject_duplicate_keys,
                )
            except (json.JSONDecodeError, ValueError, RecursionError) as error:
                raise WebRuntimeError(f"request body contains invalid JSON: {error}") from error
            return text, value, None
        if media_type == "application/x-www-form-urlencoded":
            try:
                fields = parse_qs(text, keep_blank_values=True, max_num_fields=128, strict_parsing=False)
            except ValueError as error:
                raise WebRuntimeError(f"form body is invalid: {error}") from error
            form = {key: values[0] if len(values) == 1 else values for key, values in fields.items()}
            return text, None, form
        if media_type and media_type not in {"text/plain", "text/html"}:
            raise WebRuntimeError(f"unsupported request content type: {media_type}")
        return text, None, None

    def _normalise_request_headers(self, headers: Any) -> dict[str, str]:
        if headers is None:
            return {"host": "127.0.0.1"}
        entries = headers.items() if isinstance(headers, Mapping) else headers
        result: dict[str, str] = {}
        total = 0
        for name, value in entries:
            if not isinstance(name, str) or not _HEADER_NAME.fullmatch(name):
                raise WebRuntimeError("request contains an invalid header name")
            if not isinstance(value, str) or any(
                (ord(character) < 32 and character != "\\t") or ord(character) == 127
                for character in value
            ):
                raise WebRuntimeError("request contains an invalid header value")
            lower = name.casefold()
            total += len(name) + len(value) + 4
            if total > MAX_HEADER_BYTES or len(value.encode("utf-8")) > MAX_HEADER_VALUE:
                raise WebRuntimeError("request headers exceed the configured limit")
            if lower in {"host", "content-length", "transfer-encoding", "authorization", "cookie", "content-type"} and lower in result:
                raise WebRuntimeError(f"duplicate request header is rejected: {name}")
            if lower == "transfer-encoding":
                raise WebRuntimeError("Transfer-Encoding is disabled until a bounded decoder is available")
            if lower == "content-encoding" and value.strip().casefold() not in {"", "identity"}:
                raise WebRuntimeError("compressed request bodies are not supported")
            if lower in result and lower not in {"accept", "accept-encoding"}:
                raise WebRuntimeError(f"duplicate request header is rejected: {name}")
            result[lower] = value.strip()
        if len(result) > MAX_HEADERS:
            raise WebRuntimeError("request contains too many headers")
        if "host" not in result or not result["host"]:
            raise WebRuntimeError("HTTP/1.1 Host header is required")
        return result

    def dispatch(
        self,
        method: str,
        target: str,
        *,
        headers: Any = None,
        body: bytes = b"",
        remote_address: str = "127.0.0.1",
    ) -> WebResponse:
        try:
            if not isinstance(method, str) or method.upper() not in METHODS:
                return self._error_response(501, "method_not_supported")
            method = method.upper()
            if not isinstance(body, bytes):
                return self._error_response(400, "body_must_be_bytes")
            request_headers = self._normalise_request_headers(headers)
            length_text = request_headers.get("content-length")
            if length_text is not None:
                if not re.fullmatch(r"[0-9]+", length_text):
                    return self._error_response(400, "invalid_content_length")
                if int(length_text) != len(body):
                    return self._error_response(400, "content_length_mismatch")
            if len(body) > self.max_body_bytes:
                return self._error_response(413, "request_body_too_large")
            split = urlsplit(target)
            if split.scheme or split.netloc or split.fragment or not split.path:
                return self._error_response(400, "origin_form_target_required")
            segments = _decode_path(split.path)
            path = "/" + "/".join(segments)
            if not segments:
                path = "/"

            matched_route: Route | None = None
            route_params: dict[str, str] = {}
            allowed_methods: set[str] = set()
            for route in self.routes:
                params = self._match_route(route, segments)
                if params is None:
                    continue
                allowed_methods.add(route.method)
                if route.method == method:
                    matched_route = route
                    route_params = params
                    break
            if matched_route is None and method == "HEAD":
                for route in self.routes:
                    params = self._match_route(route, segments)
                    if params is not None and route.method == "GET":
                        matched_route = route
                        route_params = params
                        allowed_methods.add("HEAD")
                        break
            if matched_route is None and method == "OPTIONS" and allowed_methods:
                allowed = sorted(allowed_methods | {"OPTIONS"} | ({"HEAD"} if "GET" in allowed_methods else set()))
                return WebResponse(204, (("Allow", ", ".join(allowed)),), b"")
            if matched_route is None and path.startswith("/static/") and method in {"GET", "HEAD"}:
                static_response = self._read_static(path)
                if static_response is not None:
                    return static_response
            if matched_route is None:
                if allowed_methods:
                    allowed = sorted(allowed_methods | ({"HEAD"} if "GET" in allowed_methods else set()))
                    return WebResponse(
                        405, (("Content-Type", "application/json; charset=utf-8"),
                              ("Allow", ", ".join(allowed))),
                        _json_encode({"error": "method_not_allowed"}).encode("utf-8"),
                    )
                return self._error_response(404, "route_not_found")

            if len(body) > matched_route.max_body_bytes:
                return self._error_response(413, "route_body_limit_exceeded")
            if matched_route.authentication == "bearer":
                if not self.bearer_token:
                    return self._error_response(503, "bearer_auth_not_configured")
                authorization = request_headers.get("authorization", "")
                supplied = authorization[7:] if authorization[:7].casefold() == "bearer " else ""
                if not supplied or not hmac.compare_digest(supplied, self.bearer_token):
                    return WebResponse(
                        401,
                        (("Content-Type", "application/json; charset=utf-8"),
                         ("WWW-Authenticate", "Bearer")),
                        b'{"error":"authentication_required"}',
                    )
            if matched_route.capability and matched_route.capability not in self.capabilities:
                return self._error_response(403, "capability_not_granted")

            body_text, json_body, form_body = self._parse_body(body, request_headers)
            query = parse_qs(split.query, keep_blank_values=True, max_num_fields=128)
            query_values = {
                key: values[0] if len(values) == 1 else values for key, values in query.items()
            }
            cookies = SimpleCookie()
            try:
                cookies.load(request_headers.get("cookie", ""))
            except Exception as error:
                raise WebRuntimeError("request cookie header is malformed") from error
            cookie_values = {name: morsel.value for name, morsel in cookies.items()}
            request_value = {
                "method": method,
                "path": path,
                "params": route_params,
                "query": query_values,
                "headers": request_headers,
                "cookies": cookie_values,
                "body": body_text,
                "json": json_body,
                "form": form_body,
                "remote_address": remote_address,
            }
            try:
                value = self._evaluate(f"{matched_route.handler}(web_request)", request_value)
                return self._normalise_response(value)
            except Exception:
                return self._error_response(500, "application_handler_failed")
        except WebRuntimeError as error:
            message = str(error)
            status = 413 if "limit" in message or "exceeds" in message else 400
            return self._error_response(status, "invalid_request", message)
        except (ValueError, TypeError, UnicodeError):
            return self._error_response(400, "invalid_request")

    def _normalise_response(self, value: Any) -> WebResponse:
        if not isinstance(value, (list, tuple)) or len(value) != 4 or value[0] != SCHEMA:
            raise WebRuntimeError("Reaper handler must return a reaper.web.response/v1 value")
        status = value[1]
        if isinstance(status, bool) or not isinstance(status, int) or not 200 <= status <= 599:
            raise WebRuntimeError("response status must be an integer from 200 to 599")
        headers = _normalise_headers(value[2])
        content_type_set = any(name.casefold() == "content-type" for name, _value in headers)
        if not content_type_set:
            headers += (("Content-Type", "text/plain; charset=utf-8"),)
        body = value[3]
        if isinstance(body, str):
            encoded = body.encode("utf-8")
        elif isinstance(body, bytes):
            encoded = body
        else:
            raise WebRuntimeError("response body must be UTF-8 text or bytes")
        if len(encoded) > self.max_output_bytes:
            raise WebRuntimeError("response body exceeds the output budget")
        if status in {204, 304}:
            encoded = b""
        return WebResponse(status, headers, encoded)

    @staticmethod
    def _error_response(status: int, code: str, message: str | None = None) -> WebResponse:
        payload: dict[str, str] = {"error": code}
        if message:
            payload["message"] = message[:512]
        return WebResponse(
            status,
            (("Content-Type", "application/json; charset=utf-8"), ("Cache-Control", "no-store")),
            _json_encode(payload).encode("utf-8"),
        )


class _BoundedThreadingHTTPServer(ThreadingHTTPServer):
    allow_reuse_address = True
    daemon_threads = True
    request_queue_size = 64

    def __init__(self, server_address, request_handler, *, max_workers: int):
        self._worker_slots = threading.BoundedSemaphore(max_workers)
        super().__init__(server_address, request_handler)

    def process_request(self, request, client_address) -> None:
        if not self._worker_slots.acquire(blocking=False):
            try:
                request.sendall(
                    b"HTTP/1.1 503 Service Unavailable\r\n"
                    b"Connection: close\r\nContent-Length: 0\r\n\r\n"
                )
            except OSError:
                pass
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


def create_server(
    application: ReaperWebApplication,
    host: str = "127.0.0.1",
    port: int = 8080,
    *,
    max_workers: int = 8,
) -> ThreadingHTTPServer:
    address = _require_loopback(host)
    if isinstance(port, bool) or not isinstance(port, int) or not 0 <= port <= 65535:
        raise WebRuntimeError("port must be an integer from 0 to 65535")
    if isinstance(max_workers, bool) or not isinstance(max_workers, int) or not 1 <= max_workers <= 256:
        raise WebRuntimeError("worker count must be from 1 to 256")

    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        server_version = "ReaperWeb/1"
        sys_version = ""

        def setup(self) -> None:
            super().setup()
            self.connection.settimeout(10.0)

        def log_message(self, _format: str, *_args: Any) -> None:
            return

        def send_error(self, code: int, message: str | None = None, explain: str | None = None) -> None:
            payload = {"error": "http_protocol_error", "message": (message or "invalid request")[:256]}
            response = ReaperWebApplication._error_response(code, payload["error"], payload["message"])
            self._send_response(response, head_only=self.command == "HEAD")

        def _collect_headers(self) -> dict[str, str]:
            raw_headers = list(self.headers.items())
            if len(raw_headers) > MAX_HEADERS:
                raise WebRuntimeError("request contains too many headers")
            values: dict[str, str] = {}
            for name, value in raw_headers:
                lower = name.casefold()
                if lower in {"host", "content-length", "transfer-encoding", "authorization", "cookie", "content-type"} and lower in values:
                    raise WebRuntimeError(f"duplicate request header is rejected: {name}")
                if lower == "transfer-encoding":
                    raise WebRuntimeError("Transfer-Encoding is unsupported")
                if lower in values:
                    values[lower] += ", " + value.strip()
                else:
                    values[lower] = value.strip()
            total = sum(len(key) + len(value) + 4 for key, value in values.items())
            if total > MAX_HEADER_BYTES:
                raise WebRuntimeError("request headers exceed the configured limit")
            if self.request_version == "HTTP/1.1" and not values.get("host"):
                raise WebRuntimeError("HTTP/1.1 Host header is required")
            return values

        def _send_response(self, response: WebResponse, *, head_only: bool = False) -> None:
            self.close_connection = True
            self.send_response(response.status)
            sent_content_type = False
            for name, value in response.headers:
                if name.casefold() == "content-type":
                    sent_content_type = True
                self.send_header(name, value)
            if not sent_content_type:
                self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(len(response.body)))
            self.send_header("Connection", "close")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            if not head_only and response.body:
                try:
                    self.wfile.write(response.body)
                except OSError:
                    self.close_connection = True

        def _serve(self) -> None:
            self.close_connection = True
            try:
                if self.request_version != "HTTP/1.1":
                    raise WebRuntimeError("only HTTP/1.1 requests are supported")
                headers = self._collect_headers()
                if self.command is None or self.path is None:
                    raise WebRuntimeError("request line is incomplete")
                if headers.get("content-length") is None:
                    length = 0
                else:
                    text_length = headers["content-length"]
                    if not re.fullmatch(r"[0-9]+", text_length):
                        raise WebRuntimeError("Content-Length must be unsigned decimal text")
                    length = int(text_length)
                if length > application.max_body_bytes:
                    self._send_response(application._error_response(413, "request_body_too_large"),
                                        head_only=self.command == "HEAD")
                    return
                body = self.rfile.read(length) if length else b""
                if len(body) != length:
                    raise WebRuntimeError("request body ended before Content-Length bytes arrived")
                remote = self.client_address[0] if self.client_address else "unknown"
                response = application.dispatch(
                    self.command, self.path, headers=headers, body=body, remote_address=remote,
                )
                self._send_response(response, head_only=self.command == "HEAD")
            except (OSError, WebRuntimeError, ValueError) as error:
                response = application._error_response(400, "invalid_http_request", str(error))
                self._send_response(response, head_only=self.command == "HEAD")

        def do_GET(self) -> None:
            self._serve()

        def do_HEAD(self) -> None:
            self._serve()

        def do_POST(self) -> None:
            self._serve()

        def do_PUT(self) -> None:
            self._serve()

        def do_PATCH(self) -> None:
            self._serve()

        def do_DELETE(self) -> None:
            self._serve()

        def do_OPTIONS(self) -> None:
            self._serve()

    if address.version == 6:
        class IPv6Server(_BoundedThreadingHTTPServer):
            address_family = socket.AF_INET6
        return IPv6Server((host, port), Handler, max_workers=max_workers)
    return _BoundedThreadingHTTPServer((host, port), Handler, max_workers=max_workers)


def serve(
    entry: str | Path,
    *,
    host: str = "127.0.0.1",
    port: int = 8080,
    max_workers: int = 8,
    max_body_bytes: int = 1_048_576,
    bearer_token: str | None = None,
    capabilities: Iterable[str] = (),
) -> None:
    application = ReaperWebApplication(
        entry,
        max_body_bytes=max_body_bytes,
        bearer_token=bearer_token,
        capabilities=capabilities,
    )
    server = create_server(application, host, port, max_workers=max_workers)
    print(f"Reaper Web Runtime: http://{host}:{server.server_address[1]}/")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-web",
        description="Serve a trusted Reaper .rpr web application on loopback.",
    )
    subparsers = parser.add_subparsers(dest="command", required=True)
    serve_parser = subparsers.add_parser("serve", help="start a loopback Reaper web application")
    serve_parser.add_argument("entry", help="application entry point (.rpr)")
    serve_parser.add_argument("--host", default="127.0.0.1", help="numeric loopback address (default: 127.0.0.1)")
    serve_parser.add_argument("--port", type=int, default=8080, help="TCP port (default: 8080)")
    serve_parser.add_argument("--workers", type=int, default=8, help="maximum concurrent request handlers (1..256)")
    serve_parser.add_argument("--max-body-bytes", type=int, default=1_048_576, help="maximum request body size")
    serve_parser.add_argument("--token-env", default="REAPER_WEB_BEARER_TOKEN", help="environment variable containing the bearer token")
    serve_parser.add_argument(
        "--grant-capability", action="append", default=[],
        help="host-issued capability available to routes; may be repeated",
    )
    args = parser.parse_args(argv)
    try:
        token = os.environ.get(args.token_env) if args.token_env else None
        serve(
            args.entry, host=args.host, port=args.port, max_workers=args.workers,
            max_body_bytes=args.max_body_bytes, bearer_token=token,
            capabilities=args.grant_capability,
        )
        return 0
    except (OSError, WebRuntimeError, ValueError) as error:
        print(f"reaper-web: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
