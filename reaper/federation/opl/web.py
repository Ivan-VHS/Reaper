"""OPL Web v2 preview runtime.

This module implements a deliberately small, capability-checked vertical slice:
HTTP routing, bounded request bodies, JSON/text/file responses and static assets.
It does not evaluate host code, load plugins, execute shell commands or mutate
OPlague's inspected hardware/driver inputs.
"""
from __future__ import annotations

import json
import mimetypes
import os
import re
import stat
import threading
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path, PurePosixPath
from typing import Any
from urllib.parse import parse_qs, unquote, urlsplit

from .diagnostics import OplDiagnostic, SourceSpan

MAX_WEB_SOURCE_CHARS = 1024 * 1024
MAX_WEB_TOKENS = 30_000
MAX_ROUTES = 512
MAX_REQUEST_BYTES = 10 * 1024 * 1024
MAX_RESPONSE_BYTES = 2 * 1024 * 1024
MAX_STATIC_FILE_BYTES = 2 * 1024 * 1024
_ALLOWED_METHODS = {"GET", "HEAD", "POST", "PUT", "PATCH", "DELETE", "OPTIONS"}
_LOOPBACK_HOSTS = {"127.0.0.1", "::1", "localhost"}
_TEMPLATE = re.compile(r"\{\{(request\.(?:method|path)|param\.[A-Za-z_][A-Za-z0-9_]*|query\.[A-Za-z_][A-Za-z0-9_]*)\}\}")
_TOKEN_STRING = re.compile(r'"(?:\\.|[^"\\])*"')
_TOKEN_IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_-]*")
_TOKEN_NUMBER = re.compile(r"[0-9]+")


@dataclass(frozen=True, slots=True)
class WebToken:
    kind: str
    value: object
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class ServerConfig:
    host: str = "127.0.0.1"
    port: int = 8080
    max_request_bytes: int = 1024 * 1024
    public: bool = False


@dataclass(frozen=True, slots=True)
class ResponseSpec:
    kind: str
    value: object = None
    status: int = 200
    content_type: str = "text/plain; charset=utf-8"


@dataclass(frozen=True, slots=True)
class Route:
    method: str
    path: str
    response: ResponseSpec
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class StaticMount:
    prefix: str
    directory: str
    span: SourceSpan


@dataclass(frozen=True, slots=True)
class WebProgram:
    name: str
    server: ServerConfig
    routes: tuple[Route, ...]
    static_mounts: tuple[StaticMount, ...]
    version: int = 2


def _error(code: str, message: str, span: SourceSpan | None = None) -> OplDiagnostic:
    return OplDiagnostic(code, message, span)


def _advance_position(source: str, start: int, end: int, line: int, column: int) -> tuple[int, int]:
    chunk = source[start:end]
    newlines = chunk.count("\n")
    if newlines:
        return line + newlines, len(chunk.rsplit("\n", 1)[-1]) + 1
    return line, column + len(chunk)


def tokenize_web(source: str) -> tuple[WebToken, ...]:
    """Tokenize the bounded OPL v2 web grammar without executing input."""
    if not isinstance(source, str):
        raise TypeError("OPL source must be text")
    if len(source) > MAX_WEB_SOURCE_CHARS:
        raise _error("OPL-W001", f"web source exceeds {MAX_WEB_SOURCE_CHARS} characters")

    tokens: list[WebToken] = []
    offset = 0
    line = 1
    column = 1
    while offset < len(source):
        char = source[offset]
        if char.isspace():
            end = offset + 1
            while end < len(source) and source[end].isspace():
                end += 1
            line, column = _advance_position(source, offset, end, line, column)
            offset = end
            continue
        if source.startswith("//", offset) or char == "#":
            end = source.find("\n", offset)
            if end < 0:
                end = len(source)
            line, column = _advance_position(source, offset, end, line, column)
            offset = end
            continue

        start, start_line, start_column = offset, line, column
        if char == '"':
            match = _TOKEN_STRING.match(source, offset)
            if match is None:
                raise _error("OPL-W002", "invalid or unterminated string literal", SourceSpan(start, 1, line, column))
            raw = match.group(0)
            try:
                value = json.loads(raw)
            except json.JSONDecodeError as error:
                raise _error("OPL-W002", "invalid JSON-style string escape", SourceSpan(start, len(raw), line, column)) from error
            end = match.end()
            tokens.append(WebToken("STRING", value, SourceSpan(start, end - start, line, column)))
        elif char in "{};":
            end = offset + 1
            tokens.append(WebToken(char, char, SourceSpan(start, 1, line, column)))
        elif char.isdigit():
            match = _TOKEN_NUMBER.match(source, offset)
            assert match is not None
            end = match.end()
            tokens.append(WebToken("NUMBER", int(match.group(0)), SourceSpan(start, end - start, line, column)))
        else:
            match = _TOKEN_IDENT.match(source, offset)
            if match is None:
                raise _error("OPL-W003", f"unexpected character {char!r}", SourceSpan(start, 1, line, column))
            end = match.end()
            tokens.append(WebToken("IDENT", match.group(0), SourceSpan(start, end - start, line, column)))

        line, column = _advance_position(source, offset, end, line, column)
        offset = end
        if len(tokens) > MAX_WEB_TOKENS:
            raise _error("OPL-W004", f"web source exceeds {MAX_WEB_TOKENS} tokens", tokens[-1].span)

    eof_span = SourceSpan(len(source), 0, line, column)
    tokens.append(WebToken("EOF", None, eof_span))
    return tuple(tokens)


def _strict_json(raw: str, span: SourceSpan) -> Any:
    def reject_duplicates(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
        result: dict[str, Any] = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate JSON key {key!r}")
            result[key] = value
        return result

    try:
        return json.loads(raw, object_pairs_hook=reject_duplicates, parse_constant=lambda value: (_ for _ in ()).throw(ValueError(f"invalid JSON number {value}")))
    except (json.JSONDecodeError, ValueError) as error:
        raise _error("OPL-W013", f"invalid JSON response literal: {error}", span) from error


def _route_patterns_overlap(left: str, right: str) -> bool:
    left_parts = [] if left == "/" else left.strip("/").split("/")
    right_parts = [] if right == "/" else right.strip("/").split("/")
    if len(left_parts) != len(right_parts):
        return False
    for left_part, right_part in zip(left_parts, right_parts):
        if not left_part.startswith(":") and not right_part.startswith(":") and left_part != right_part:
            return False
    return True


def _validate_route_path(path: str, span: SourceSpan) -> None:
    if not path.startswith("/") or path.startswith("//") or "?" in path or "#" in path:
        raise _error("OPL-W020", "route path must be an absolute URL path without query or fragment", span)
    if "\\" in path or "\x00" in path or any(part in {".", ".."} for part in path.split("/")):
        raise _error("OPL-W020", "route path contains a forbidden path component", span)
    if len(path) > 2048:
        raise _error("OPL-W020", "route path exceeds 2048 characters", span)
    for part in path.split("/"):
        if part.startswith(":") and not re.fullmatch(r":[A-Za-z_][A-Za-z0-9_]*", part):
            raise _error("OPL-W020", "dynamic route segments use :identifier syntax", span)


def _validate_relative_path(path: str, label: str, span: SourceSpan) -> None:
    parsed = PurePosixPath(path)
    if (
        not path
        or "\x00" in path
        or "\\" in path
        or parsed.is_absolute()
        or any(part in {"", ".", ".."} for part in path.split("/"))
        or (len(path) >= 2 and path[1] == ":")
    ):
        raise _error("OPL-W021", f"{label} must be a relative POSIX path without traversal", span)


class WebParser:
    """Strict parser for the OPL v2 application declaration subset."""

    def __init__(self, source: str) -> None:
        self.tokens = tokenize_web(source)
        self.position = 0

    @property
    def current(self) -> WebToken:
        return self.tokens[self.position]

    def _advance(self) -> WebToken:
        token = self.current
        if token.kind != "EOF":
            self.position += 1
        return token

    def _expect(self, kind: str, message: str | None = None) -> WebToken:
        if self.current.kind != kind:
            raise _error("OPL-W101", message or f"expected {kind}, found {self.current.kind}", self.current.span)
        return self._advance()

    def _word(self, value: str) -> WebToken:
        token = self.current
        if token.kind != "IDENT" or str(token.value).casefold() != value.casefold():
            raise _error("OPL-W101", f"expected {value}", token.span)
        return self._advance()

    def _string(self, label: str) -> WebToken:
        return self._expect("STRING", f"{label} must be a quoted string")

    def _number(self, label: str) -> int:
        return int(self._expect("NUMBER", f"{label} must be an integer").value)

    def parse(self) -> WebProgram:
        start = self._word("oplague")
        version = self._number("language version")
        self._expect(";", "expected semicolon after language version")
        if version != 2:
            raise _error("OPL-W102", f"web application source requires OPL version 2, found {version}", start.span)
        self._word("application")
        name_token = self._string("application name")
        name = str(name_token.value)
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}", name):
            raise _error("OPL-W103", "application name must be a 1..64 character identifier", name_token.span)
        self._expect("{")

        server: ServerConfig | None = None
        routes: list[Route] = []
        mounts: list[StaticMount] = []
        while self.current.kind != "}":
            if self.current.kind == "EOF":
                raise _error("OPL-W104", "unterminated application block", self.current.span)
            if self.current.kind != "IDENT":
                raise _error("OPL-W105", "expected server, static or route declaration", self.current.span)
            keyword = str(self.current.value).casefold()
            if keyword == "server":
                if server is not None:
                    raise _error("OPL-W106", "duplicate server declaration", self.current.span)
                server = self._server()
            elif keyword == "static":
                mounts.append(self._static())
            elif keyword == "route":
                routes.append(self._route())
                if len(routes) > MAX_ROUTES:
                    raise _error("OPL-W107", f"application exceeds {MAX_ROUTES} routes", self.current.span)
            else:
                raise _error("OPL-W105", f"unknown application declaration {keyword!r}", self.current.span)

        self._advance()
        self._expect("EOF", "unexpected token after application block")
        if server is None:
            raise _error("OPL-W108", "application requires exactly one server declaration", name_token.span)
        if not routes and not mounts:
            raise _error("OPL-W109", "application must declare at least one route or static mount", name_token.span)

        for index, route in enumerate(routes):
            for previous in routes[:index]:
                if previous.method == route.method and _route_patterns_overlap(previous.path, route.path):
                    raise _error("OPL-W110", f"ambiguous route {route.method} {route.path} overlaps {previous.path}", route.span)
        mount_prefixes: set[str] = set()
        for mount in mounts:
            if mount.prefix in mount_prefixes:
                raise _error("OPL-W111", f"duplicate static mount {mount.prefix}", mount.span)
            mount_prefixes.add(mount.prefix)
        return WebProgram(name, server, tuple(routes), tuple(mounts))

    def _server(self) -> ServerConfig:
        self._word("server")
        self._expect("{")
        values: dict[str, object] = {
            "bind": "127.0.0.1",
            "port": 8080,
            "max_request_bytes": 1024 * 1024,
            "public": False,
        }
        seen: set[str] = set()
        while self.current.kind != "}":
            key_token = self._expect("IDENT", "expected server setting")
            key = str(key_token.value).casefold()
            if key not in values:
                raise _error("OPL-W112", f"unknown server setting {key!r}", key_token.span)
            if key in seen:
                raise _error("OPL-W113", f"duplicate server setting {key!r}", key_token.span)
            seen.add(key)
            if key == "bind":
                values[key] = self._string("bind address").value
            elif key == "public":
                token = self._expect("IDENT", "public must be true or false")
                if str(token.value).casefold() not in {"true", "false"}:
                    raise _error("OPL-W114", "public must be true or false", token.span)
                values[key] = str(token.value).casefold() == "true"
            else:
                values[key] = self._number(key)
            self._expect(";", "expected semicolon after server setting")

        self._advance()
        host = str(values["bind"])
        port = int(values["port"])
        max_request = int(values["max_request_bytes"])
        public = bool(values["public"])
        if host not in _LOOPBACK_HOSTS and not public:
            raise _error("OPL-W115", "non-loopback bind requires explicit public true")
        if not 1 <= port <= 65535:
            raise _error("OPL-W116", "port must be between 1 and 65535")
        if not 1024 <= max_request <= MAX_REQUEST_BYTES:
            raise _error("OPL-W117", f"max_request_bytes must be between 1024 and {MAX_REQUEST_BYTES}")
        return ServerConfig(host, port, max_request, public)

    def _static(self) -> StaticMount:
        start = self._word("static")
        prefix_token = self._string("static URL prefix")
        prefix = str(prefix_token.value)
        _validate_route_path(prefix, prefix_token.span)
        if prefix == "/":
            raise _error("OPL-W118", "static mount prefix cannot be the root path", prefix_token.span)
        if ":" in prefix:
            raise _error("OPL-W118", "static mount prefixes cannot contain dynamic segments", prefix_token.span)
        self._word("from")
        directory_token = self._string("static directory")
        directory = str(directory_token.value)
        _validate_relative_path(directory, "static directory", directory_token.span)
        self._expect(";", "expected semicolon after static mount")
        return StaticMount(prefix.rstrip("/") or "/", directory, start.span)

    def _route(self) -> Route:
        start = self._word("route")
        method_token = self._expect("IDENT", "route requires an HTTP method")
        method = str(method_token.value).upper()
        if method not in _ALLOWED_METHODS:
            raise _error("OPL-W119", f"unsupported HTTP method {method!r}", method_token.span)
        path_token = self._string("route path")
        path = str(path_token.value)
        _validate_route_path(path, path_token.span)
        parameter_names = [part[1:] for part in path.split("/") if part.startswith(":")]
        if len(set(parameter_names)) != len(parameter_names):
            raise _error("OPL-W126", "route parameter names must be unique within a path", path_token.span)
        self._expect("{")
        if self.current.kind == "}":
            raise _error("OPL-W120", "route requires exactly one response action", self.current.span)
        action_token = self._expect("IDENT", "expected text, json, echo, file or redirect response")
        action_name = str(action_token.value).casefold()
        if action_name in {"text", "json"}:
            payload_token = self._string(f"{action_name} response")
            if action_name == "json":
                payload = _strict_json(str(payload_token.value), payload_token.span)
                content_type = "application/json; charset=utf-8"
            else:
                payload = str(payload_token.value)
                content_type = "text/plain; charset=utf-8"
            self._word("status")
            status = self._number("HTTP status")
            action = ResponseSpec(action_name, payload, status, content_type)
            self._expect(";", "expected semicolon after response")
        elif action_name == "echo":
            self._word("json")
            self._word("status")
            status = self._number("HTTP status")
            action = ResponseSpec("echo", None, status, "application/json; charset=utf-8")
            self._expect(";", "expected semicolon after response")
        elif action_name == "file":
            path_value = str(self._string("response file").value)
            _validate_relative_path(path_value, "response file", path_token.span)
            self._word("as")
            content_type_token = self._string("file content type")
            content_type = str(content_type_token.value)
            if len(content_type) > 128 or "\r" in content_type or "\n" in content_type:
                raise _error("OPL-W121", "file content type is invalid", content_type_token.span)
            self._word("status")
            status = self._number("HTTP status")
            action = ResponseSpec("file", path_value, status, content_type)
            self._expect(";", "expected semicolon after response")
        elif action_name == "redirect":
            status = self._number("redirect status")
            destination_token = self._string("redirect destination")
            destination = str(destination_token.value)
            parsed = urlsplit(destination)
            if not destination.startswith("/") or destination.startswith("//") or parsed.scheme or parsed.netloc or any(ord(ch) < 32 for ch in destination) or "\\" in destination:
                raise _error("OPL-W122", "redirect must be a safe same-origin absolute path", destination_token.span)
            action = ResponseSpec("redirect", destination, status, "text/plain; charset=utf-8")
            self._expect(";", "expected semicolon after redirect")
        else:
            raise _error("OPL-W123", f"unknown route response action {action_name!r}", action_token.span)

        if not 200 <= action.status <= 599:
            raise _error("OPL-W124", "response status must be between 200 and 599", action_token.span)
        if action.kind == "redirect" and not 300 <= action.status <= 399:
            raise _error("OPL-W125", "redirect status must be in the 300..399 range", action_token.span)
        self._expect("}", "route must close after its response action")
        return Route(method, path, action, start.span)


def compile_web_source(source: str) -> WebProgram:
    """Parse and validate an OPL v2 web application source unit."""
    return WebParser(source).parse()


def compile_web_file(source_path: str | Path) -> tuple[Path, WebProgram]:
    """Read and compile a regular OPL v2 source file."""
    path = Path(source_path).expanduser()
    try:
        if path.is_symlink() or not path.is_file():
            raise _error("OPL-W301", "web source must be a regular, non-symlink file")
        flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
        descriptor = os.open(path, flags)
        with os.fdopen(descriptor, "r", encoding="utf-8", newline="") as stream:
            metadata = os.fstat(stream.fileno())
            if not stat.S_ISREG(metadata.st_mode):
                raise _error("OPL-W301", "web source must be a regular file")
            source = stream.read(MAX_WEB_SOURCE_CHARS + 1)
        if len(source) > MAX_WEB_SOURCE_CHARS:
            raise _error("OPL-W301", f"web source exceeds {MAX_WEB_SOURCE_CHARS} characters")
        return path.resolve(strict=True), compile_web_source(source)
    except OplDiagnostic:
        raise
    except (OSError, UnicodeError) as error:
        raise _error("OPL-W301", f"cannot read web source: {type(error).__name__}") from error


def _is_loopback(host: str) -> bool:
    return host.casefold() in _LOOPBACK_HOSTS


def _safe_read(root: Path, relative: str, limit: int) -> bytes:
    """Read a regular file beneath root while rejecting symlinks in every component."""
    _validate_relative_path(relative, "file path", SourceSpan(0, 0, 1, 1))
    candidate = root
    for part in PurePosixPath(relative).parts:
        candidate = candidate / part
        try:
            metadata = candidate.lstat()
        except OSError as error:
            raise FileNotFoundError(relative) from error
        if stat.S_ISLNK(metadata.st_mode):
            raise PermissionError("symlink access is not allowed")
    if not candidate.is_file():
        raise FileNotFoundError(relative)
    resolved = candidate.resolve(strict=True)
    if not resolved.is_relative_to(root):
        raise PermissionError("path escaped application root")
    metadata = resolved.stat()
    if metadata.st_size > limit:
        raise ValueError("file exceeds configured response limit")
    with resolved.open("rb") as stream:
        data = stream.read(limit + 1)
    if len(data) > limit:
        raise ValueError("file exceeds configured response limit")
    return data


def _route_match(pattern: str, path: str) -> dict[str, str] | None:
    expected = [] if pattern == "/" else pattern.strip("/").split("/")
    actual = [] if path == "/" else path.strip("/").split("/")
    if len(expected) != len(actual):
        return None
    params: dict[str, str] = {}
    for wanted, found in zip(expected, actual):
        if wanted.startswith(":"):
            params[wanted[1:]] = found
        elif wanted != found:
            return None
    return params


def _template_value(value: str, method: str, path: str, params: dict[str, str], query: dict[str, list[str]]) -> str:
    def replace(match: re.Match[str]) -> str:
        key = match.group(1)
        if key == "request.method":
            return method
        if key == "request.path":
            return path
        if key.startswith("param."):
            return params.get(key[6:], "")
        return query.get(key[6:], [""])[0]
    return _TEMPLATE.sub(replace, value)


def _render_json(value: Any, method: str, path: str, params: dict[str, str], query: dict[str, list[str]]) -> Any:
    if isinstance(value, str):
        return _template_value(value, method, path, params, query)
    if isinstance(value, list):
        return [_render_json(item, method, path, params, query) for item in value]
    if isinstance(value, dict):
        return {key: _render_json(item, method, path, params, query) for key, item in value.items()}
    return value


def create_web_server(
    program: WebProgram,
    workspace: str | Path,
    *,
    host: str | None = None,
    port: int | None = None,
) -> ThreadingHTTPServer:
    """Create a bounded threaded HTTP server; public binding requires source opt-in."""
    root = Path(workspace).resolve(strict=True)
    if not root.is_dir():
        raise _error("OPL-W302", "application workspace must be a directory")
    bind_host = program.server.host if host is None else host
    bind_port = program.server.port if port is None else port
    if not 0 <= bind_port <= 65535:
        raise _error("OPL-W303", "port override must be between 0 and 65535")
    if not _is_loopback(bind_host) and not program.server.public:
        raise _error("OPL-W304", "public bind override requires public true in the source")

    class OPLRequestHandler(BaseHTTPRequestHandler):
        server_version = "OPL"
        sys_version = ""

        def log_message(self, format: str, *args: object) -> None:
            # Avoid logging user-controlled query strings or request bodies.
            print(f"[OPL] {self.command} {urlsplit(self.path).path}")

        def do_GET(self) -> None:
            self._dispatch()

        def do_HEAD(self) -> None:
            self._dispatch()

        def do_POST(self) -> None:
            self._dispatch()

        def do_PUT(self) -> None:
            self._dispatch()

        def do_PATCH(self) -> None:
            self._dispatch()

        def do_DELETE(self) -> None:
            self._dispatch()

        def do_OPTIONS(self) -> None:
            self._dispatch()

        def _send(self, status: int, payload: bytes, content_type: str, headers: dict[str, str] | None = None) -> None:
            if len(payload) > MAX_RESPONSE_BYTES:
                status = 413
                payload = b"response exceeds configured output limit"
                content_type = "text/plain; charset=utf-8"
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("X-Frame-Options", "DENY")
            self.send_header("Referrer-Policy", "strict-origin-when-cross-origin")
            self.send_header("Content-Security-Policy", "default-src 'self'; frame-ancestors 'none'; base-uri 'self'")
            self.send_header("Cache-Control", "no-store")
            if headers:
                for key, value in headers.items():
                    if "\r" not in key and "\n" not in key and "\r" not in value and "\n" not in value:
                        self.send_header(key, value)
            self.end_headers()
            if self.command != "HEAD" and payload:
                try:
                    self.wfile.write(payload)
                except (BrokenPipeError, ConnectionResetError):
                    pass

        def _dispatch(self) -> None:
            try:
                split = urlsplit(self.path)
                decoded_path = unquote(split.path, errors="strict")
                if not decoded_path.startswith("/") or "\\" in decoded_path or "\x00" in decoded_path or any(part in {".", ".."} for part in decoded_path.split("/")):
                    self._send(400, b"invalid request path", "text/plain; charset=utf-8")
                    return
            except (UnicodeError, ValueError):
                self._send(400, b"invalid request path", "text/plain; charset=utf-8")
                return

            request_length = self.headers.get("Content-Length")
            transfer_encoding = self.headers.get("Transfer-Encoding")
            if transfer_encoding:
                self._send(400, b"transfer encoding is not supported", "text/plain; charset=utf-8")
                return
            try:
                length = int(request_length or "0")
            except ValueError:
                self._send(400, b"invalid content length", "text/plain; charset=utf-8")
                return
            if length < 0 or length > program.server.max_request_bytes:
                self._send(413, b"request body exceeds configured limit", "text/plain; charset=utf-8")
                return
            try:
                body = self.rfile.read(length) if length else b""
            except OSError:
                self._send(400, b"cannot read request body", "text/plain; charset=utf-8")
                return
            if len(body) != length:
                self._send(400, b"incomplete request body", "text/plain; charset=utf-8")
                return

            method = self.command.upper()
            try:
                query = parse_qs(split.query, keep_blank_values=True, max_num_fields=128)
            except ValueError:
                self._send(400, b"too many query fields", "text/plain; charset=utf-8")
                return
            matches: list[tuple[Route, dict[str, str]]] = []
            for route in program.routes:
                params = _route_match(route.path, decoded_path)
                if params is not None:
                    matches.append((route, params))
            effective_method = "GET" if method == "HEAD" else method
            selected = next(((route, params) for route, params in matches if route.method == effective_method), None)
            if selected is None and method == "OPTIONS" and matches:
                allowed = sorted({route.method for route, _ in matches} | {"OPTIONS"})
                self._send(204, b"", "text/plain; charset=utf-8", {"Allow": ", ".join(allowed)})
                return
            if selected is None and matches:
                allowed = sorted({route.method for route, _ in matches} | ({"HEAD"} if "GET" in {route.method for route, _ in matches} else set()) | {"OPTIONS"})
                self._send(405, b"method not allowed", "text/plain; charset=utf-8", {"Allow": ", ".join(allowed)})
                return

            if selected is not None:
                route, params = selected
                spec = route.response
                if spec.kind == "text":
                    text_value = _template_value(str(spec.value), method, decoded_path, params, query)
                    self._send(spec.status, text_value.encode("utf-8"), spec.content_type)
                    return
                if spec.kind == "json":
                    rendered = _render_json(spec.value, method, decoded_path, params, query)
                    payload = json.dumps(rendered, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf-8")
                    self._send(spec.status, payload, spec.content_type)
                    return
                if spec.kind == "echo":
                    content_type = self.headers.get("Content-Type", "").split(";", 1)[0].strip().casefold()
                    if content_type != "application/json" and not content_type.endswith("+json"):
                        self._send(415, b"content type must be application/json", "text/plain; charset=utf-8")
                        return
                    try:
                        decoded = body.decode("utf-8")
                        value = _strict_json(decoded, SourceSpan(0, len(decoded), 1, 1))
                        payload = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf-8")
                    except (UnicodeError, OplDiagnostic, ValueError):
                        self._send(400, b"request body must be valid JSON without duplicate keys", "text/plain; charset=utf-8")
                        return
                    self._send(spec.status, payload, spec.content_type)
                    return
                if spec.kind == "file":
                    try:
                        payload = _safe_read(root, str(spec.value), MAX_RESPONSE_BYTES)
                    except FileNotFoundError:
                        self._send(404, b"file not found", "text/plain; charset=utf-8")
                    except (PermissionError, ValueError):
                        self._send(403, b"file access denied", "text/plain; charset=utf-8")
                    else:
                        self._send(spec.status, payload, spec.content_type)
                    return
                if spec.kind == "redirect":
                    self._send(spec.status, b"", spec.content_type, {"Location": str(spec.value)})
                    return

            # Static assets are served only from explicitly mounted, workspace-confined directories.
            for mount in program.static_mounts:
                prefix = mount.prefix.rstrip("/")
                if decoded_path == prefix or decoded_path.startswith(prefix + "/"):
                    if method not in {"GET", "HEAD"}:
                        self._send(405, b"method not allowed", "text/plain; charset=utf-8", {"Allow": "GET, HEAD"})
                        return
                    relative_tail = decoded_path[len(prefix):].lstrip("/")
                    relative = "/".join(part for part in (mount.directory, relative_tail or "index.html") if part)
                    try:
                        payload = _safe_read(root, relative, MAX_STATIC_FILE_BYTES)
                    except FileNotFoundError:
                        self._send(404, b"asset not found", "text/plain; charset=utf-8")
                    except (PermissionError, ValueError, OplDiagnostic):
                        self._send(403, b"asset access denied", "text/plain; charset=utf-8")
                    else:
                        content_type = mimetypes.guess_type(relative)[0] or "application/octet-stream"
                        if content_type.startswith("text/") or content_type in {"application/javascript", "application/json", "image/svg+xml"}:
                            content_type += "; charset=utf-8"
                        self._send(200, payload, content_type)
                    return

            self._send(404, b"not found", "text/plain; charset=utf-8")

    class OPLHTTPServer(ThreadingHTTPServer):
        daemon_threads = True
        allow_reuse_address = True
        request_queue_size = 64

    return OPLHTTPServer((bind_host, bind_port), OPLRequestHandler)


def serve_web_file(
    source_path: str | Path,
    *,
    host: str | None = None,
    port: int | None = None,
) -> None:
    """Compile and run an OPL Web application until interrupted."""
    source, program = compile_web_file(source_path)
    server = create_web_server(program, source.parent, host=host, port=port)
    print(f"OPL Web v{program.version} | {program.name} | http://{server.server_address[0]}:{server.server_address[1]}")
    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        print("\nOPL Web server stopped")
    finally:
        server.shutdown()
        server.server_close()
