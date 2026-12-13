"""Protocol and analysis engines for VHS Polyglot Studio.

The engines are transport adapters, not language implementations. They launch
configured native tools and preserve each server's own protocol semantics.
"""
from __future__ import annotations

import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import threading
import time
try:
    import tomllib
except ModuleNotFoundError:  # Python 3.10 compatibility without an extra dependency.
    tomllib = None
import xml.etree.ElementTree as ET
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable, Iterable, Sequence
from urllib.parse import quote


class EngineError(RuntimeError):
    """Raised when a protocol engine or workspace analysis cannot proceed."""


@dataclass(frozen=True)
class Diagnostic:
    path: str
    line: int
    column: int
    severity: str
    message: str
    source: str = "build"


@dataclass(frozen=True)
class Dependency:
    repository: str
    manager: str
    name: str
    version: str
    manifest: str


@dataclass(frozen=True)
class EngineStatus:
    name: str
    state: str
    detail: str = ""


def _bounded_manifest(path: Path, limit: int = 2_000_000) -> str:
    try:
        if path.stat().st_size > limit:
            raise EngineError(f"manifest exceeds size limit: {path.name}")
        return path.read_text(encoding="utf-8")
    except OSError as error:
        raise EngineError(f"cannot read {path}: {error}") from error


def _parse_toml(path: Path) -> dict[str, Any]:
    text = _bounded_manifest(path)
    if tomllib is not None:
        try:
            return tomllib.loads(text)
        except tomllib.TOMLDecodeError as error:
            raise EngineError(f"invalid TOML in {path.name}: {error}") from error
    # Small dependency-manifest reader for Python 3.10. It intentionally reads
    # only tables, scalar values, arrays and inline tables used by package files.
    result: dict[str, Any] = {}
    current: dict[str, Any] = result
    lines = text.splitlines()
    index = 0
    while index < len(lines):
        line = lines[index].strip()
        index += 1
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            keys = [part.strip().strip('"').strip("'") for part in line.strip("[]").split(".")]
            current = result
            for key in keys:
                child = current.setdefault(key, {})
                if not isinstance(child, dict):
                    raise EngineError(f"invalid TOML table in {path.name}")
                current = child
            continue
        if "=" not in line:
            continue
        key, raw = (part.strip() for part in line.split("=", 1))
        while raw.count("[") > raw.count("]") and index < len(lines):
            raw += " " + lines[index].strip()
            index += 1
        raw = raw.split(" #", 1)[0].strip()
        if raw.startswith("[") and raw.endswith("]"):
            value = [
                match.group(1) or match.group(2)
                for match in re.finditer(r'"([^"]*)"|\'([^\']*)\'', raw[1:-1])
            ]
        elif raw.startswith("{") and raw.endswith("}"):
            value = {}
            for item in raw[1:-1].split(","):
                if "=" in item:
                    item_key, item_value = (part.strip() for part in item.split("=", 1))
                    value[item_key.strip('"').strip("'")] = item_value.strip('"').strip("'")
        elif raw.casefold() in {"true", "false"}:
            value = raw.casefold() == "true"
        else:
            value = raw.strip('"').strip("'")
        current[key.strip('"').strip("'")] = value
    return result


def _load_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(_bounded_manifest(path))
    except (json.JSONDecodeError, UnicodeError) as error:
        raise EngineError(f"invalid JSON in {path.name}: {error}") from error
    if not isinstance(value, dict):
        raise EngineError(f"{path.name} must contain a JSON object")
    return value


def read_ide_manifest(root: Path) -> dict[str, Any]:
    path = root / ".vhs-ide.json"
    if not path.is_file():
        return {}
    data = _load_json(path)
    if data.get("schema") != "vhs.polyglot-workspace.v1":
        raise EngineError("unsupported .vhs-ide.json schema")
    return data


def resolve_debug_launch(root: Path | str, language: str, source: Path | str) -> dict[str, Any]:
    """Read an optional per-language DAP launch object from the workspace manifest."""
    project = Path(root).expanduser().resolve()
    program = Path(source).expanduser().resolve()
    manifest = read_ide_manifest(project)
    configurations = manifest.get("debugLaunch", {})
    if configurations is None:
        return {}
    if not isinstance(configurations, dict):
        raise EngineError("debugLaunch must be an object")
    raw = configurations.get(language) or configurations.get(language.casefold()) or {}
    if not isinstance(raw, dict):
        raise EngineError(f"debugLaunch.{language} must be an object")
    def expand(value: Any) -> Any:
        if isinstance(value, str):
            return value.replace("{workspace}", str(project)).replace("{file}", str(program))
        if isinstance(value, list):
            return [expand(item) for item in value]
        if isinstance(value, dict):
            return {str(key): expand(item) for key, item in value.items()}
        return value
    return expand(raw)


def resolve_protocol_command(
    root: Path | str,
    language: str,
    protocol: str,
    *,
    lookup: Callable[[str], str | None] = shutil.which,
) -> tuple[str, ...]:
    """Resolve an LSP or DAP argv from the local workspace manifest or known defaults."""
    project = Path(root).expanduser().resolve()
    if protocol not in {"lsp", "dap"}:
        raise EngineError("protocol must be lsp or dap")
    manifest = read_ide_manifest(project)
    section_name = "languageServers" if protocol == "lsp" else "debugAdapters"
    section = manifest.get(section_name, {})
    if section is not None and not isinstance(section, dict):
        raise EngineError(f"{section_name} must be an object")
    configured = section.get(language) or section.get(language.casefold()) if isinstance(section, dict) else None
    if configured is not None:
        if not isinstance(configured, list) or not configured or any(not isinstance(x, str) or not x for x in configured):
            raise EngineError(f"{section_name}.{language} must be a non-empty argv array")
        resolved = lookup(configured[0])
        if not resolved:
            raise EngineError(f"configured command not found: {configured[0]}")
        return (resolved, *configured[1:])

    defaults: dict[str, tuple[str, ...]] = {}
    if protocol == "lsp":
        alternatives = {
            "Reaper": (("reaper-lsp",),),
            "Python": (("pyright-langserver", "--stdio"), ("pylsp",)),
            "C": (("clangd",),),
            "C++": (("clangd",),),
            "C#": (("OmniSharp", "-lsp"),),
            "Rust": (("rust-analyzer",),),
            "Go": (("gopls",),),
            "TypeScript": (("typescript-language-server", "--stdio"),),
            "JavaScript": (("typescript-language-server", "--stdio"),),
            "Java": (("jdtls",),),
            "Kotlin": (("kotlin-language-server",),),
            "Swift": (("sourcekit-lsp",),),
            "PHP": (("phpactor", "language-server"),),
            "Ruby": (("solargraph", "stdio"),),
            "Lua": (("lua-language-server",),),
            "Zig": (("zls",),),
            "Haskell": (("haskell-language-server-wrapper", "--lsp"),),
            "Erlang": (("erlang_ls",),),
            "Elixir": (("elixir-ls",),),
            "SQL": (("sql-language-server", "up", "--method", "stdio"),),
            "Markdown": (("marksman", "server"),),
            "YAML": (("yaml-language-server", "--stdio"),),
            "JSON": (("vscode-json-language-server", "--stdio"),),
            "HTML": (("vscode-html-language-server", "--stdio"),),
            "CSS": (("vscode-css-language-server", "--stdio"),),
        }
    else:
        alternatives = {"Reaper": (("reaper-dap",),)}
    candidates = alternatives.get(language)
    if not candidates:
        raise EngineError(f"no default {protocol.upper()} command for {language}; configure it in .vhs-ide.json")
    for candidate in candidates:
        resolved = lookup(candidate[0])
        if resolved:
            return (resolved, *candidate[1:])
    searched = ", ".join(candidate[0] for candidate in candidates)
    raise EngineError(f"no {protocol.upper()} adapter found for {language}; checked: {searched}")


class FramedProcess:
    """Thread-safe Content-Length JSON process channel shared by LSP and DAP."""

    def __init__(self, command: Sequence[str], cwd: Path | str, *, env: dict[str, str] | None = None):
        if not command or any(not isinstance(part, str) or not part for part in command):
            raise EngineError("protocol command must be a non-empty argv")
        self.command = tuple(command)
        self.cwd = Path(cwd).expanduser().resolve()
        if not self.cwd.is_dir():
            raise EngineError("protocol working directory does not exist")
        self.process: subprocess.Popen[bytes] | None = None
        self._write_lock = threading.Lock()
        self._handlers: list[Callable[[dict[str, Any]], None]] = []
        self._closed = threading.Event()
        self._stderr_lines: list[str] = []
        self._reader: threading.Thread | None = None
        self._stderr_reader: threading.Thread | None = None

    @property
    def running(self) -> bool:
        return self.process is not None and self.process.poll() is None

    @property
    def stderr_tail(self) -> str:
        return "\n".join(self._stderr_lines[-30:])

    def add_handler(self, callback: Callable[[dict[str, Any]], None]) -> None:
        self._handlers.append(callback)

    def start(self) -> None:
        if self.process is not None:
            raise EngineError("protocol process has already been started")
        try:
            self.process = subprocess.Popen(
                list(self.command),
                cwd=self.cwd,
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                shell=False,
                bufsize=0,
            )
        except OSError as error:
            raise EngineError(f"cannot start {self.command[0]}: {error}") from error
        self._reader = threading.Thread(target=self._read_loop, name="polyglot-protocol-reader", daemon=True)
        self._stderr_reader = threading.Thread(target=self._stderr_loop, name="polyglot-protocol-stderr", daemon=True)
        self._reader.start()
        self._stderr_reader.start()

    def send(self, payload: dict[str, Any]) -> None:
        if not self.running or self.process is None or self.process.stdin is None:
            raise EngineError("protocol process is not running")
        body = json.dumps(payload, ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode("utf-8")
        header = f"Content-Length: {len(body)}\r\n\r\n".encode("ascii")
        with self._write_lock:
            try:
                payload_bytes = memoryview(header + body)
                while payload_bytes:
                    written = self.process.stdin.write(payload_bytes)
                    if written is None or written <= 0:
                        raise BrokenPipeError("protocol pipe accepted no bytes")
                    payload_bytes = payload_bytes[written:]
                self.process.stdin.flush()
            except (BrokenPipeError, OSError) as error:
                raise EngineError(f"protocol write failed: {error}") from error

    def _read_message(self) -> dict[str, Any] | None:
        if self.process is None or self.process.stdout is None:
            return None
        headers: dict[str, str] = {}
        while True:
            line = self.process.stdout.readline()
            if not line:
                return None
            if line in (b"\r\n", b"\n"):
                break
            try:
                key, value = line.decode("ascii").split(":", 1)
            except (UnicodeDecodeError, ValueError):
                raise EngineError("invalid protocol header")
            headers[key.strip().casefold()] = value.strip()
        try:
            length = int(headers.get("content-length", ""))
        except ValueError as error:
            raise EngineError("protocol frame has no valid Content-Length") from error
        if length < 0 or length > 16_000_000:
            raise EngineError("protocol frame exceeds the 16 MB limit")
        body_parts = []
        remaining = length
        while remaining > 0:
            chunk = self.process.stdout.read(remaining)
            if not chunk:
                break
            body_parts.append(chunk)
            remaining -= len(chunk)
        body = b"".join(body_parts)
        if len(body) != length:
            raise EngineError("protocol frame ended before Content-Length bytes were read")
        try:
            message = json.loads(body.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as error:
            raise EngineError(f"invalid protocol JSON: {error}") from error
        if not isinstance(message, dict):
            raise EngineError("protocol message must be a JSON object")
        return message

    def _read_loop(self) -> None:
        try:
            while not self._closed.is_set():
                message = self._read_message()
                if message is None:
                    break
                for handler in tuple(self._handlers):
                    try:
                        handler(message)
                    except Exception:
                        continue
        except (OSError, EngineError):
            pass
        finally:
            self._closed.set()

    def _stderr_loop(self) -> None:
        if self.process is None or self.process.stderr is None:
            return
        try:
            for raw in iter(self.process.stderr.readline, b""):
                line = raw.decode("utf-8", errors="replace").rstrip()
                if line:
                    self._stderr_lines.append(line[:1000])
                    del self._stderr_lines[:-100]
        except OSError:
            return

    def stop(self, *, graceful_seconds: float = 1.0) -> None:
        self._closed.set()
        process = self.process
        if process is None:
            return
        try:
            if process.stdin:
                process.stdin.close()
        except OSError:
            pass
        if process.poll() is None:
            try:
                process.terminate()
                process.wait(timeout=graceful_seconds)
            except (OSError, subprocess.TimeoutExpired):
                try:
                    process.kill()
                    process.wait(timeout=1.0)
                except OSError:
                    pass


class LspSession:
    """Minimal general-purpose LSP client with diagnostics, completion and navigation."""

    def __init__(self, command: Sequence[str], root: Path | str, *, timeout: float = 8.0):
        self.root = Path(root).expanduser().resolve()
        self.channel = FramedProcess(command, self.root)
        self.timeout = timeout
        self._next_id = 1
        self._pending: dict[int, concurrent.futures.Future] = {}
        self._pending_lock = threading.Lock()
        self._diagnostics: dict[str, list[dict[str, Any]]] = {}
        self._diagnostic_versions: dict[str, int] = {}
        self._diagnostics_lock = threading.Lock()
        self._notifications: list[dict[str, Any]] = []
        self._notification_lock = threading.Lock()
        self.capabilities: dict[str, Any] = {}
        self.channel.add_handler(self._on_message)

    def _on_message(self, message: dict[str, Any]) -> None:
        if "id" in message and ("result" in message or "error" in message):
            with self._pending_lock:
                future = self._pending.pop(message["id"], None)
            if future is not None and not future.done():
                if "error" in message:
                    future.set_exception(EngineError(str(message["error"])))
                else:
                    future.set_result(message.get("result"))
            return
        method = message.get("method")
        params = message.get("params") or {}
        if method == "textDocument/publishDiagnostics":
            uri = params.get("uri", "")
            with self._diagnostics_lock:
                self._diagnostics[uri] = params.get("diagnostics", [])
                self._diagnostic_versions[uri] = self._diagnostic_versions.get(uri, 0) + 1
        with self._notification_lock:
            self._notifications.append(message)
            del self._notifications[:-500]

    def start(self) -> dict[str, Any]:
        self.channel.start()
        result = self.request("initialize", {
            "processId": os.getpid(),
            "clientInfo": {"name": "VHS Polyglot Studio", "version": "0.2.0"},
            "rootUri": self.root.as_uri(),
            "rootPath": str(self.root),
            "capabilities": {
                "textDocument": {
                    "completion": {"completionItem": {"snippetSupport": False}},
                    "hover": {"contentFormat": ["markdown", "plaintext"]},
                    "publishDiagnostics": {"relatedInformation": True},
                    "documentSymbol": {"hierarchicalDocumentSymbolSupport": True},
                    "definition": {"linkSupport": True},
                    "references": {},
                    "formatting": {},
                },
                "workspace": {"workspaceFolders": True},
            },
            "workspaceFolders": [{"uri": self.root.as_uri(), "name": self.root.name}],
        })
        self.capabilities = (result or {}).get("capabilities", {})
        self.notify("initialized", {})
        return self.capabilities

    def request(self, method: str, params: dict[str, Any] | None = None) -> Any:
        request_id = self._next_id
        self._next_id += 1
        future: concurrent.futures.Future = concurrent.futures.Future()
        with self._pending_lock:
            self._pending[request_id] = future
        try:
            self.channel.send({"jsonrpc": "2.0", "id": request_id, "method": method, "params": params or {}})
            return future.result(timeout=self.timeout)
        except concurrent.futures.TimeoutError as error:
            with self._pending_lock:
                self._pending.pop(request_id, None)
            raise EngineError(f"LSP request timed out: {method}") from error
        except Exception:
            with self._pending_lock:
                self._pending.pop(request_id, None)
            raise

    def notify(self, method: str, params: dict[str, Any]) -> None:
        self.channel.send({"jsonrpc": "2.0", "method": method, "params": params})

    def open_document(self, path: Path | str, text: str, language_id: str, version: int = 1) -> str:
        source = Path(path).expanduser().resolve()
        uri = source.as_uri()
        self.notify("textDocument/didOpen", {
            "textDocument": {"uri": uri, "languageId": language_id, "version": version, "text": text}
        })
        return uri

    def change_document(self, uri: str, text: str, version: int) -> None:
        self.notify("textDocument/didChange", {
            "textDocument": {"uri": uri, "version": version},
            "contentChanges": [{"text": text}],
        })

    def close_document(self, uri: str) -> None:
        self.notify("textDocument/didClose", {"textDocument": {"uri": uri}})

    def diagnostics(self, uri: str) -> list[dict[str, Any]]:
        with self._diagnostics_lock:
            return list(self._diagnostics.get(uri, []))

    def diagnostic_revision(self, uri: str) -> int:
        with self._diagnostics_lock:
            return self._diagnostic_versions.get(uri, 0)

    def drain_notifications(self) -> list[dict[str, Any]]:
        with self._notification_lock:
            result, self._notifications = self._notifications, []
        return result

    def completion(self, uri: str, line: int, character: int) -> Any:
        return self.request("textDocument/completion", {
            "textDocument": {"uri": uri}, "position": {"line": line, "character": character}
        })

    def hover(self, uri: str, line: int, character: int) -> Any:
        return self.request("textDocument/hover", {
            "textDocument": {"uri": uri}, "position": {"line": line, "character": character}
        })

    def definition(self, uri: str, line: int, character: int) -> Any:
        return self.request("textDocument/definition", {
            "textDocument": {"uri": uri}, "position": {"line": line, "character": character}
        })

    def references(self, uri: str, line: int, character: int) -> Any:
        return self.request("textDocument/references", {
            "textDocument": {"uri": uri}, "position": {"line": line, "character": character},
            "context": {"includeDeclaration": True},
        })

    def format_document(self, uri: str) -> Any:
        return self.request("textDocument/formatting", {
            "textDocument": {"uri": uri}, "options": {"tabSize": 4, "insertSpaces": True}
        })

    def document_symbols(self, uri: str) -> Any:
        return self.request("textDocument/documentSymbol", {
            "textDocument": {"uri": uri}
        })

    def workspace_symbols(self, query: str = "") -> Any:
        return self.request("workspace/symbol", {"query": query})

    def code_actions(self, uri: str, range_: dict[str, Any], diagnostics: list[dict[str, Any]] | None = None) -> Any:
        return self.request("textDocument/codeAction", {
            "textDocument": {"uri": uri},
            "range": range_,
            "context": {"diagnostics": diagnostics or []},
        })

    def rename(self, uri: str, line: int, character: int, new_name: str) -> Any:
        clean_name = new_name.strip()
        if not clean_name:
            raise EngineError("new symbol name cannot be empty")
        return self.request("textDocument/rename", {
            "textDocument": {"uri": uri},
            "position": {"line": line, "character": character},
            "newName": clean_name,
        })

    def semantic_tokens(self, uri: str) -> Any:
        return self.request("textDocument/semanticTokens/full", {
            "textDocument": {"uri": uri}
        })

    def shutdown(self) -> None:
        if self.channel.running:
            try:
                self.request("shutdown", {})
                self.notify("exit", {})
            except EngineError:
                pass
        self.channel.stop()


class DapSession:
    """DAP client transport for configured adapters, with run and stepping controls."""

    def __init__(self, command: Sequence[str], root: Path | str, *, timeout: float = 8.0):
        self.root = Path(root).expanduser().resolve()
        self.channel = FramedProcess(command, self.root)
        self.timeout = timeout
        self._next_seq = 1
        self._pending: dict[int, concurrent.futures.Future] = {}
        self._pending_lock = threading.Lock()
        self._events: list[dict[str, Any]] = []
        self._event_lock = threading.Lock()
        self.capabilities: dict[str, Any] = {}
        self.channel.add_handler(self._on_message)

    def _on_message(self, message: dict[str, Any]) -> None:
        if message.get("type") == "response":
            request_seq = message.get("request_seq")
            with self._pending_lock:
                future = self._pending.pop(request_seq, None)
            if future is not None and not future.done():
                if message.get("success", False):
                    future.set_result(message.get("body") or {})
                else:
                    future.set_exception(EngineError(message.get("message") or str(message)))
        elif message.get("type") == "event":
            with self._event_lock:
                self._events.append(message)
                del self._events[:-500]

    def start(self) -> dict[str, Any]:
        self.channel.start()
        self.capabilities = self.request("initialize", {
            "clientID": "vhs-polyglot-studio",
            "clientName": "VHS Polyglot Studio",
            "adapterID": "configured",
            "pathFormat": "path",
            "linesStartAt1": True,
            "columnsStartAt1": True,
            "supportsRunInTerminalRequest": False,
            "supportsVariableType": True,
            "supportsVariablePaging": True,
        })
        return self.capabilities

    def request(self, command: str, arguments: dict[str, Any] | None = None) -> Any:
        seq = self._next_seq
        self._next_seq += 1
        future: concurrent.futures.Future = concurrent.futures.Future()
        with self._pending_lock:
            self._pending[seq] = future
        try:
            self.channel.send({
                "seq": seq, "type": "request", "command": command, "arguments": arguments or {}
            })
            return future.result(timeout=self.timeout)
        except concurrent.futures.TimeoutError as error:
            with self._pending_lock:
                self._pending.pop(seq, None)
            raise EngineError(f"DAP request timed out: {command}") from error
        except Exception:
            with self._pending_lock:
                self._pending.pop(seq, None)
            raise

    def events(self) -> list[dict[str, Any]]:
        with self._event_lock:
            return list(self._events)

    def drain_events(self) -> list[dict[str, Any]]:
        with self._event_lock:
            result, self._events = self._events, []
        return result

    def launch(self, program: Path | str, *, arguments: list[str] | None = None, extra: dict[str, Any] | None = None) -> Any:
        path = Path(program).expanduser().resolve()
        if not path.is_file():
            raise EngineError("debug launch target does not exist")
        payload = {"program": str(path), "cwd": str(self.root), "args": arguments or [], "stopOnEntry": True}
        payload.update(extra or {})
        return self.request("launch", payload)

    def configuration_done(self) -> Any:
        """Signal that breakpoints and other launch configuration have been sent."""
        if not self.capabilities.get("supportsConfigurationDoneRequest", False):
            return {}
        return self.request("configurationDone", {})

    def set_breakpoints(self, source: Path | str, lines: Iterable[int]) -> Any:
        path = Path(source).expanduser().resolve()
        unique = sorted({int(line) for line in lines if int(line) > 0})
        return self.request("setBreakpoints", {
            "source": {"name": path.name, "path": str(path)},
            "breakpoints": [{"line": line} for line in unique],
            "sourceModified": False,
        })

    def threads(self) -> Any:
        return self.request("threads", {})

    def stack_trace(self, thread_id: int = 1) -> Any:
        return self.request("stackTrace", {"threadId": thread_id})

    def scopes(self, frame_id: int) -> Any:
        return self.request("scopes", {"frameId": frame_id})

    def variables(self, variables_reference: int) -> Any:
        return self.request("variables", {"variablesReference": variables_reference})

    def control(self, action: str, thread_id: int = 1) -> Any:
        commands = {
            "continue": ("continue", {"threadId": thread_id}),
            "next": ("next", {"threadId": thread_id}),
            "step-in": ("stepIn", {"threadId": thread_id}),
            "step-out": ("stepOut", {"threadId": thread_id}),
            "pause": ("pause", {"threadId": thread_id}),
            "stop": ("terminate", {}),
        }
        if action not in commands:
            raise EngineError(f"unsupported debug action: {action}")
        command, arguments = commands[action]
        return self.request(command, arguments)

    def disconnect(self) -> None:
        if self.channel.running:
            try:
                self.request("disconnect", {"restart": False, "terminateDebuggee": True})
            except EngineError:
                pass
        self.channel.stop()


class TaskEngine:
    """Plans extra project-native developer tasks with no shell interpretation."""

    EXTRA_TASKS = {"lint", "analyze", "format", "clean", "package", "coverage", "security", "docs", "profile", "benchmark"}

    @classmethod
    def plan(
        cls,
        root: Path | str,
        task: str,
        source: Path | str | None = None,
        *,
        lookup: Callable[[str], str | None] = shutil.which,
    ) -> tuple[tuple[str, ...], ...]:
        project = Path(root).expanduser().resolve()
        if task not in cls.EXTRA_TASKS:
            from .polyglot_studio import task_plan
            return task_plan(project, task, source, lookup=lookup)
        manifest = read_ide_manifest(project)
        commands = manifest.get("commands", {})
        custom = commands.get(task) if isinstance(commands, dict) else None
        if custom is not None:
            if not isinstance(custom, list) or not custom or any(not isinstance(item, str) or not item for item in custom):
                raise EngineError(f"custom {task} task must be a non-empty argv array")
            resolved_source = Path(source).expanduser().resolve() if source is not None else None
            return (tuple(item.replace("{workspace}", str(project)).replace("{file}", str(resolved_source or "")) for item in custom),)

        name = cls._project_type(project, source)
        python = lookup("python") or lookup("python3") or os.sys.executable
        if task == "lint" and name == "node" and lookup("npm") and (project / "package.json").is_file():
            package = _load_json(project / "package.json")
            if "lint" in package.get("scripts", {}):
                return ((lookup("npm"), "run", "lint"),)
        if task == "lint":
            choices = {
                "python": (lookup("ruff"), "check", str(project)),
                "rust": (lookup("cargo"), "clippy", "--all-targets", "--all-features"),
                "go": (lookup("go"), "vet", "./..."),
                "node": (lookup("npm"), "run", "lint"),
                "php": (lookup("composer"), "validate", "--no-check-publish"),
                "csharp": (lookup("dotnet"), "format", "--verify-no-changes"),
                "java": (lookup("gradle"), "check"),
                "kotlin": (lookup("gradle"), "check"),
                "swift": (lookup("swift"), "test"),
                "ruby": (lookup("rubocop"),),
                "lua": (lookup("luacheck"),),
                "zig": (lookup("zig"), "fmt", "--check"),
                "haskell": (lookup("hlint"),),
                "erlang": (lookup("rebar3"), "dialyzer"),
                "elixir": (lookup("mix"), "credo"),
                "sql": (lookup("sqlfluff"), "lint"),
            }
            command = choices.get(name)
            if command and command[0]:
                return (tuple(command),)
        if task == "analyze" and name == "node" and lookup("npm") and (project / "package.json").is_file():
            package = _load_json(project / "package.json")
            if "typecheck" in package.get("scripts", {}):
                return ((lookup("npm"), "run", "typecheck"),)
            if lookup("npx"):
                return ((lookup("npx"), "tsc", "--noEmit"),)
        if task == "analyze":
            choices = {
                "python": (lookup("mypy"), str(project)),
                "csharp": (lookup("dotnet"), "format", "--verify-no-changes"),
                "rust": (lookup("cargo"), "clippy", "--all-targets"),
                "go": (lookup("go"), "vet", "./..."),
                "node": (lookup("npx"), "tsc", "--noEmit"),
                "java": (lookup("gradle"), "check"),
                "kotlin": (lookup("gradle"), "check"),
                "swift": (lookup("swift"), "test"),
                "ruby": (lookup("rubocop"),),
                "lua": (lookup("luacheck"),),
                "zig": (lookup("zig"), "build"),
                "haskell": (lookup("hlint"),),
                "erlang": (lookup("rebar3"), "dialyzer"),
                "elixir": (lookup("mix"), "compile", "--warnings-as-errors"),
                "sql": (lookup("sqlfluff"), "lint"),
            }
            command = choices.get(name)
            if command and command[0]:
                return (tuple(command),)
            if name == "reaper" and source is not None:
                return ((python, "-m", "reaper", "--lint", str(Path(source).expanduser().resolve())),)
            if name in {"c", "c++"} and source is not None and lookup("clang-tidy"):
                return ((lookup("clang-tidy"), str(Path(source).expanduser().resolve())),)
            if name == "php" and source is not None and lookup("php"):
                return ((lookup("php"), "-l", str(Path(source).expanduser().resolve())),)
        if task == "format":
            source_path = Path(source).expanduser().resolve() if source is not None else None
            if name == "python" and lookup("ruff"):
                return ((lookup("ruff"), "format", "--check", str(source_path or project)),)
            if name == "rust" and lookup("cargo"):
                return ((lookup("cargo"), "fmt", "--all", "--", "--check"),)
            if name == "go" and lookup("gofmt"):
                return ((lookup("gofmt"), "-l", str(source_path or project)),)
            if name == "node" and lookup("prettier"):
                return ((lookup("prettier"), "--check", str(source_path or project)),)
            if name in {"c", "c++"} and lookup("clang-format") and source_path:
                return ((lookup("clang-format"), "--dry-run", "--Werror", str(source_path)),)
            if name == "zig" and lookup("zig"):
                return ((lookup("zig"), "fmt", "--check", str(source_path or project)),)
            if name == "sql" and lookup("sqlfluff"):
                return ((lookup("sqlfluff"), "format", "--check", str(source_path or project)),)
            if name == "ruby" and lookup("rubocop"):
                return ((lookup("rubocop"), "--format", "simple", str(source_path or project)),)
        if task == "clean":
            if name == "rust" and lookup("cargo"):
                return ((lookup("cargo"), "clean"),)
            if name == "cmake" and lookup("cmake") and (project / "build" / "CMakeCache.txt").is_file():
                return ((lookup("cmake"), "--build", str(project / "build"), "--target", "clean"),)
        if task == "package":
            if name == "python":
                return ((python, "-m", "build"),)
            if name == "node" and lookup("npm"):
                return ((lookup("npm"), "pack", "--dry-run"),)
            if name == "rust" and lookup("cargo"):
                return ((lookup("cargo"), "package", "--list"),)
            if name == "go" and lookup("go"):
                return ((lookup("go"), "list", "-m", "./..."),)
        if task == "coverage":
            if name == "python" and lookup("pytest"):
                return ((lookup("pytest"), "--cov", "--cov-report=term-missing"),)
            if name == "go" and lookup("go"):
                return ((lookup("go"), "test", "-cover", "./..."),)
            if name == "rust" and lookup("cargo-llvm-cov"):
                return ((lookup("cargo-llvm-cov"), "nextest", "--workspace"),)
            if name == "node" and lookup("npm") and (project / "package.json").is_file():
                package = _load_json(project / "package.json")
                if "coverage" in package.get("scripts", {}):
                    return ((lookup("npm"), "run", "coverage"),)
            if name == "swift" and lookup("swift"):
                return ((lookup("swift"), "test", "--enable-code-coverage"),)
        if task == "security":
            if name == "python" and lookup("pip-audit"):
                return ((lookup("pip-audit"),),)
            if name == "node" and lookup("npm"):
                return ((lookup("npm"), "audit", "--omit=dev"),)
            if name == "rust" and lookup("cargo-audit"):
                return ((lookup("cargo-audit"),),)
            if name == "go" and lookup("govulncheck"):
                return ((lookup("govulncheck"), "./..."),)
            if name == "php" and lookup("composer"):
                return ((lookup("composer"), "audit"),)
        if task == "docs":
            if (project / "mkdocs.yml").is_file() and lookup("mkdocs"):
                return ((lookup("mkdocs"), "build", "--strict"),)
            if (project / "package.json").is_file() and lookup("npm"):
                package = _load_json(project / "package.json")
                if "docs" in package.get("scripts", {}):
                    return ((lookup("npm"), "run", "docs"),)
        if task == "profile":
            if source is not None and detect_source_language(Path(source)) == "Python":
                return ((python, "-m", "cProfile", "-s", "cumulative", str(Path(source).resolve())),)
            if name == "go" and lookup("go"):
                return ((lookup("go"), "test", "-bench=.", "./..."),)
        if task == "benchmark":
            if name == "go" and lookup("go"):
                return ((lookup("go"), "test", "-bench=.", "-run=^$", "./..."),)
            if name == "rust" and lookup("cargo"):
                return ((lookup("cargo"), "bench", "--workspace"),)
            if name == "python" and source is not None:
                source_path = Path(source).expanduser().resolve()
                if lookup("pyperf"):
                    return ((lookup("pyperf"), "timeit", "-s", "import runpy",
                              f"runpy.run_path({str(source_path)!r})"),)
                return ((python, "-m", "timeit", "-n", "1", "-r", "3", "-s",
                         "import runpy", f"runpy.run_path({str(source_path)!r})"),)
        return ()

    @classmethod
    def plan_fleet(
        cls,
        workspace: Path | str,
        repositories: Iterable[tuple[str, str]],
        task: str,
        *,
        lookup: Callable[[str], str | None] = shutil.which,
    ) -> tuple[list[tuple[str, Path, tuple[tuple[str, ...], ...]]], list[tuple[str, str]]]:
        """Build a deterministic task plan for each local repository without running it."""
        workspace_root = Path(workspace).expanduser().resolve()
        candidates: list[tuple[str, Path]] = []
        if (workspace_root / ".git").exists():
            candidates.append((workspace_root.name, workspace_root))
        else:
            for name, folder_name in repositories:
                repo_root = (workspace_root / folder_name).resolve()
                try:
                    repo_root.relative_to(workspace_root)
                except ValueError:
                    continue
                candidates.append((name, repo_root))

        from .polyglot_studio import find_project_root

        planned: list[tuple[str, Path, tuple[tuple[str, ...], ...]]] = []
        skipped: list[tuple[str, str]] = []
        for name, repo_root in candidates:
            try:
                repo_root.relative_to(workspace_root)
            except ValueError:
                skipped.append((name, "checkout path escapes selected workspace"))
                continue
            if repo_root.is_symlink():
                skipped.append((name, "checkout path is a symlink"))
                continue
            if not repo_root.is_dir() or not (repo_root / ".git").exists():
                skipped.append((name, "not cloned"))
                continue
            project_root = find_project_root(repo_root)
            source = None
            if name.casefold() == "reaper" and task == "check":
                candidate = project_root / "examples" / "flow.rpr"
                if candidate.is_file():
                    source = candidate
            try:
                commands = cls.plan(project_root, task, source, lookup=lookup)
            except (EngineError, ValueError) as error:
                skipped.append((name, str(error)))
                continue
            if commands:
                planned.append((name, project_root, commands))
            else:
                skipped.append((name, "no safe native task was recognized"))
        return planned, skipped

    @staticmethod
    def _project_type(root: Path, source: Path | str | None = None) -> str:
        if (root / "pyproject.toml").is_file() or (root / "requirements.txt").is_file():
            return "python"
        if (root / "Cargo.toml").is_file():
            return "rust"
        if (root / "go.mod").is_file():
            return "go"
        if (root / "package.json").is_file():
            return "node"
        if (root / "pom.xml").is_file() or (root / "build.gradle").is_file():
            return "java"
        if (root / "build.gradle.kts").is_file():
            return "kotlin"
        if (root / "Package.swift").is_file():
            return "swift"
        if (root / "composer.json").is_file():
            return "php"
        if (root / "Gemfile").is_file():
            return "ruby"
        if (root / "mix.exs").is_file():
            return "elixir"
        if (root / "rebar.config").is_file():
            return "erlang"
        if any(root.glob("*.csproj")) or any(root.glob("*.sln")):
            return "csharp"
        if (root / "build.zig").is_file():
            return "zig"
        if (root / "CMakeLists.txt").is_file() or (root / "Makefile").is_file():
            return "cmake" if (root / "CMakeLists.txt").is_file() else "c"
        if source is not None:
            detected = detect_source_language(Path(source)).casefold()
            return {
                "c#": "csharp",
                "javascript": "node",
                "typescript": "node",
                "c/c++ build": "cmake",
                "plain text": "unknown",
            }.get(detected, detected)
        return "unknown"


def detect_source_language(path: Path) -> str:
    from .polyglot_studio import detect_language
    return detect_language(path)


def parse_diagnostics(output: str, *, root: Path | str | None = None, source: str = "build") -> list[Diagnostic]:
    """Normalize common GCC/Clang, Rust, Go, Python and TypeScript output lines."""
    base = Path(root).resolve() if root is not None else None
    patterns = (
        re.compile(r"^(.*?):(\d+):(\d+):\s*(fatal error|error|warning|note):\s*(.*)$", re.I),
        re.compile(r"^(.*?):(\d+):\s*(error|warning):\s*(.*)$", re.I),
        re.compile(r"^(.+?)\((\d+),(\d+)\):\s*(error|warning)\s*[^:]*:\s*(.*)$", re.I),
        re.compile(r"^(.+?):(\d+):(\d+):\s*(error|warning)\[([A-Z0-9_-]+)\]:\s*(.*)$", re.I),
    )
    results: list[Diagnostic] = []
    for line in output.splitlines():
        parsed = None
        for index, pattern in enumerate(patterns):
            match = pattern.match(line.strip())
            if not match:
                continue
            if index == 0:
                filename, row, col, severity, message = match.groups()
            elif index == 1:
                filename, row, severity, message = match.groups()
                col = "1"
            elif index == 2:
                filename, row, col, severity, message = match.groups()
            else:
                filename, row, col, severity, _code, message = match.groups()
            parsed = (filename, int(row), int(col), severity.casefold(), message)
            break
        if parsed is None:
            match = re.match(r"^\s*File\s+['\"](.+?)['\"],\s+line\s+(\d+)", line)
            if match:
                parsed = (match.group(1), int(match.group(2)), 1, "error", line.strip())
        if parsed is None:
            match = re.match(r"^(.+?):(\d+):\s*(undefined:|cannot find|no required module provides|FAIL\s)", line, re.I)
            if match:
                parsed = (match.group(1), int(match.group(2)), 1, "error", line.strip())
        if parsed is None:
            continue
        filename, row, col, severity, message = parsed
        path = Path(filename)
        if base is not None and not path.is_absolute():
            path = (base / path).resolve()
        results.append(Diagnostic(str(path), row, col, severity, message, source))
    return results


def workspace_dependencies(workspace: Path | str, *, max_repositories: int = 50) -> list[Dependency]:
    """Read local dependency manifests only; never contacts registries."""
    root = Path(workspace).expanduser().resolve()
    repositories = [root]
    if not (root / ".git").exists():
        repositories.extend(path for path in sorted(root.iterdir())[:max_repositories]
                            if path.is_dir() and not path.is_symlink() and (path / ".git").exists())
    found: list[Dependency] = []

    def add(repo: Path, manager: str, name: str, version: Any, manifest: Path) -> None:
        if not name:
            return
        if isinstance(version, dict):
            version = version.get("version") or version.get("path") or version.get("git") or "*"
        found.append(Dependency(repo.name, manager, str(name), str(version or "*"), manifest.relative_to(repo).as_posix()))

    for repo in repositories[:max_repositories]:
        package = repo / "package.json"
        if package.is_file():
            data = _load_json(package)
            for section in ("dependencies", "devDependencies", "optionalDependencies", "peerDependencies"):
                for name, version in (data.get(section, {}) or {}).items():
                    add(repo, "npm", name, version, package)
        cargo = repo / "Cargo.toml"
        if cargo.is_file():
            try:
                data = _parse_toml(cargo)
                for section in ("dependencies", "dev-dependencies", "build-dependencies"):
                    for name, version in (data.get(section, {}) or {}).items():
                        add(repo, "cargo", name, version, cargo)
            except (EngineError, ValueError) as error:
                add(repo, "cargo", f"[manifest parse error] {error}", "", cargo)
        pyproject = repo / "pyproject.toml"
        if pyproject.is_file():
            try:
                data = _parse_toml(pyproject)
                dependencies = data.get("project", {}).get("dependencies", [])
                for entry in dependencies:
                    name = re.split(r"[<>=!~;\[]", str(entry), maxsplit=1)[0].strip()
                    add(repo, "pypi", name, str(entry)[len(name):].strip() or "*", pyproject)
                optional = data.get("project", {}).get("optional-dependencies", {})
                for group, entries in optional.items():
                    for entry in entries:
                        name = re.split(r"[<>=!~;\[]", str(entry), maxsplit=1)[0].strip()
                        add(repo, f"pypi:{group}", name, str(entry)[len(name):].strip() or "*", pyproject)
            except (EngineError, ValueError) as error:
                add(repo, "pypi", f"[manifest parse error] {error}", "", pyproject)
        req = repo / "requirements.txt"
        if req.is_file():
            for line in _bounded_manifest(req).splitlines():
                line = line.split("#", 1)[0].strip()
                if line and not line.startswith(("-", "http:", "https:")):
                    name = re.split(r"[<>=!~;\[]", line, maxsplit=1)[0].strip()
                    add(repo, "pypi", name, line[len(name):].strip() or "*", req)
        go_mod = repo / "go.mod"
        if go_mod.is_file():
            text = _bounded_manifest(go_mod)
            for match in re.finditer(r"(?m)^\s*([A-Za-z0-9._~/-]+)\s+(v[^\s]+)", text):
                add(repo, "go", match.group(1), match.group(2), go_mod)
        composer = repo / "composer.json"
        if composer.is_file():
            data = _load_json(composer)
            for section in ("require", "require-dev"):
                for name, version in (data.get(section, {}) or {}).items():
                    if name != "php":
                        add(repo, "composer", name, version, composer)
        gemfile_lock = repo / "Gemfile.lock"
        if gemfile_lock.is_file():
            for match in re.finditer(r"(?m)^\s{4}([A-Za-z0-9_.-]+) \(([^)]+)\)", _bounded_manifest(gemfile_lock)):
                add(repo, "bundler", match.group(1), match.group(2), gemfile_lock)
        csproj_files = list(repo.glob("*.csproj"))
        for csproj in csproj_files:
            try:
                tree = ET.fromstring(_bounded_manifest(csproj))
                for item in tree.iter():
                    if item.tag.endswith("PackageReference"):
                        add(repo, "nuget", item.attrib.get("Include", ""), item.attrib.get("Version", "*"), csproj)
            except (ET.ParseError, EngineError) as error:
                add(repo, "nuget", f"[manifest parse error] {error}", "", csproj)
    unique = {(item.repository, item.manager, item.name, item.version, item.manifest): item for item in found}
    return sorted(unique.values(), key=lambda item: (item.repository.casefold(), item.manager, item.name.casefold()))


def workspace_health(workspace: Path | str) -> dict[str, Any]:
    """Produce bounded structural facts without running any project command."""
    root = Path(workspace).expanduser().resolve()
    report: dict[str, Any] = {
        "workspace": str(root), "repositories": 0, "source_files": 0, "test_files": 0,
        "manifests": 0, "readmes": 0, "ci_workflows": 0, "todo_markers": 0,
    }
    repositories = [root]
    if not (root / ".git").exists():
        repositories.extend(path for path in sorted(root.iterdir())[:50] if path.is_dir() and not path.is_symlink() and (path / ".git").exists())
    report["repositories"] = len(repositories)
    for repo in repositories:
        for current, dirs, files in os.walk(repo):
            dirs[:] = [name for name in dirs if name not in {
                ".git", "node_modules", "build", "dist", "target", ".venv", "__pycache__"
            }]
            for filename in files:
                path = Path(current) / filename
                suffix = path.suffix.casefold()
                if filename.casefold() in {
                    "pyproject.toml", "cargo.toml", "go.mod", "package.json",
                    "cmakelists.txt", "pom.xml", "composer.json", "gemfile",
                    "build.gradle", "build.gradle.kts", "package.swift", ".vhs-ide.json",
                }:
                    report["manifests"] += 1
                if filename.casefold().startswith("readme"):
                    report["readmes"] += 1
                if suffix in {".py", ".c", ".h", ".cpp", ".cc", ".rs", ".go", ".ts", ".tsx", ".js", ".java", ".kt", ".swift", ".php", ".lua", ".zig", ".rpr", ".ka"}:
                    report["source_files"] += 1
                    if "test" in filename.casefold() or "spec" in filename.casefold() or "test" in Path(current).parts:
                        report["test_files"] += 1
                    try:
                        if path.stat().st_size <= 500_000:
                            text = path.read_text(encoding="utf-8", errors="ignore")
                            report["todo_markers"] += len(re.findall(r"\b(?:TODO|FIXME|XXX)\b", text))
                    except OSError:
                        pass
                if path.name == "ci.yml" and ".github" in path.parts:
                    report["ci_workflows"] += 1
    return report
