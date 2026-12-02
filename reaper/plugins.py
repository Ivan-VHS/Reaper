"""Versioned plugin host for built-ins and explicitly trusted local extensions.

Discovery reads metadata only. External Python code is imported only after the caller
makes an explicit trust decision. In-process Python extensions are NOT OS-sandboxed.
"""
from __future__ import annotations

import hashlib
import importlib.util
import json
import re
import json
import threading
import time
from pathlib import Path
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any, Iterable

from .products import PRODUCTS, ProductError, run_product

PLUGIN_SCHEMA = "ivan-vhs.plugin.v1"
PLUGIN_API_VERSION = 1
HOST_VERSION = "0.1.0"
_MAX_MANIFEST_BYTES = 64 * 1024
_MAX_DISCOVERED_PLUGINS = 256
_ID = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
_SEMVER = re.compile(r"^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$")


@dataclass(frozen=True)
class PluginSpec:
    plugin_id: str
    name: str
    domain: str
    version: str
    description: str
    operation: str
    capabilities: tuple[str, ...]
    api_version: int = PLUGIN_API_VERSION
    source: str = "builtin"
    manifest_path: str = ""
    entrypoint: str = ""


@dataclass(frozen=True)
class PluginContext:
    host_id: str
    host_version: str
    plugin_id: str


class PluginHostAPI:
    """Small SDK context; it deliberately grants no implicit host file or network access."""
    def __init__(self, context: PluginContext) -> None:
        self.context = context
        self._messages: list[str] = []

    def log(self, message: str) -> None:
        self._messages.append(str(message)[:2000])

    @property
    def messages(self) -> tuple[str, ...]:
        return tuple(self._messages)


def _plugin_id(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", name.casefold()).strip("-")


PLUGIN_SPECS = tuple(
    PluginSpec(_plugin_id(p.name), p.name, p.domain, "1.0.0", p.purpose,
               p.primary_service, tuple(p.capabilities))
    for p in PRODUCTS
)
_BY_ID = {p.plugin_id: p for p in PLUGIN_SPECS}
_BY_NAME = {p.name.casefold(): p for p in PLUGIN_SPECS}


class PluginError(ValueError):
    """Invalid plugin operation, state transition, manifest, or extension call."""


@dataclass(frozen=True, slots=True)
class PluginExecutionPolicy:
    """Host-owned limits for deterministic, trusted built-in product handlers."""

    max_input_bytes: int = 4 * 1024 * 1024
    max_output_bytes: int = 8 * 1024 * 1024
    max_runtime_ms: int = 30_000
    max_concurrent_per_plugin: int = 4

    def __post_init__(self) -> None:
        bounds = {
            "max_input_bytes": (self.max_input_bytes, 1, 64 * 1024 * 1024),
            "max_output_bytes": (self.max_output_bytes, 1, 128 * 1024 * 1024),
            "max_runtime_ms": (self.max_runtime_ms, 1, 10 * 60 * 1000),
            "max_concurrent_per_plugin": (self.max_concurrent_per_plugin, 1, 64),
        }
        for name, (value, lower, upper) in bounds.items():
            if isinstance(value, bool) or not isinstance(value, int) or not lower <= value <= upper:
                raise PluginError(f"{name} must be an integer in [{lower}, {upper}]")


@dataclass(slots=True)
class _PluginRunStats:
    invocations: int = 0
    successes: int = 0
    failures: int = 0
    in_flight: int = 0
    total_duration_ms: float = 0.0
    max_duration_ms: float = 0.0
    last_duration_ms: float = 0.0
    last_status: str = "never_run"
    last_error: str | None = None


def _encoded_size(value: Any) -> int:
    def encode_default(item: Any) -> str:
        if isinstance(item, Path):
            return str(item)
        raise TypeError(f"unsupported plugin boundary value: {type(item).__name__}")

    try:
        return len(json.dumps(
            value, ensure_ascii=False, sort_keys=True, separators=(",", ":"),
            allow_nan=False, default=encode_default,
        ).encode("utf-8"))
    except (TypeError, ValueError, RecursionError) as error:
        raise PluginError(f"plugin boundary data must be finite JSON-compatible data: {error}") from error


class PluginManager:
    """Manages approved products with bounded dispatch and health metrics.

    Python handlers are synchronous. The runtime budget is an observed deadline:
    the host rejects a late result after return and does not claim to pre-empt it.
    """

    def __init__(
        self,
        enabled: Iterable[str] | None = None,
        *,
        policy: PluginExecutionPolicy | None = None,
    ) -> None:
        self.policy = policy or PluginExecutionPolicy()
        self._enabled = set(_BY_ID) if enabled is None else set()
        self._external: dict[str, PluginSpec] = {}
        self._loaded: dict[str, tuple[Any, str, PluginHostAPI]] = {}
        self.discovery_errors: list[str] = []
        if plugin_dirs:
            self.discover(plugin_dirs)
        if enabled is not None:
            for name in enabled:
                self._enabled.add(self._resolve(name).plugin_id)
        self._lock = threading.RLock()
        self._semaphores = {
            spec.plugin_id: threading.BoundedSemaphore(self.policy.max_concurrent_per_plugin)
            for spec in PLUGIN_SPECS
        }
        self._stats = {spec.plugin_id: _PluginRunStats() for spec in PLUGIN_SPECS}

    def _resolve(self, name: str) -> PluginSpec:
        if not isinstance(name, str):
            raise PluginError(f"plugin name must be text, got {type(name).__name__}")
        key = name.strip().casefold()
        spec = _BY_ID.get(key) or _BY_NAME.get(key) or self._external.get(key)
        if spec is None:
            spec = next((p for p in self._external.values()
                         if p.name.casefold() == key), None)
        if spec is None:
            raise PluginError(f"unknown Reaper plugin: {name!r}")
        return spec

    @staticmethod
    def _read_manifest(path: Path) -> PluginSpec:
        try:
            if path.is_symlink() or path.stat().st_size > _MAX_MANIFEST_BYTES:
                raise PluginError("manifest is a symlink or exceeds the 64 KiB limit")
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as error:
            raise PluginError(f"cannot read manifest: {error}") from error
        required = {"schema", "id", "name", "version", "api_version", "host",
                    "domain", "description", "capabilities", "entrypoint"}
        if not isinstance(data, dict):
            raise PluginError("manifest root must be an object")
        missing = required - data.keys()
        if missing:
            raise PluginError(f"manifest missing fields: {', '.join(sorted(missing))}")
        identifier = data["id"]
        if data["schema"] != PLUGIN_SCHEMA:
            raise PluginError(f"unsupported schema: {data['schema']!r}")
        if not isinstance(identifier, str) or not _ID.fullmatch(identifier):
            raise PluginError("plugin id must be lowercase kebab-case")
        if not isinstance(data["name"], str) or not data["name"].strip():
            raise PluginError("plugin name must be non-empty text")
        if not isinstance(data["version"], str) or not _SEMVER.fullmatch(data["version"]):
            raise PluginError("plugin version must use semantic versioning")
        if type(data["api_version"]) is not int or data["api_version"] != PLUGIN_API_VERSION:
            raise PluginError(f"unsupported plugin API version: {data['api_version']!r}")
        if not isinstance(data["host"], dict) or data["host"].get("id") != "reaper":
            raise PluginError("manifest host.id must be 'reaper'")
        for field in ("domain", "description"):
            if not isinstance(data[field], str) or not data[field].strip():
                raise PluginError(f"manifest {field} must be non-empty text")
        capabilities = data["capabilities"]
        if (not isinstance(capabilities, list) or len(capabilities) > 32
                or any(not isinstance(v, str) or not v.strip() for v in capabilities)):
            raise PluginError("capabilities must contain at most 32 non-empty strings")
        entrypoint = data["entrypoint"]
        if not isinstance(entrypoint, str) or ":" not in entrypoint:
            raise PluginError("entrypoint must use 'relative_file.py:create_plugin' form")
        filename, symbol = entrypoint.split(":", 1)
        relative = Path(filename)
        if (not filename or relative.is_absolute() or ".." in relative.parts
                or relative.suffix != ".py"
                or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", symbol)):
            raise PluginError("entrypoint must reference a local Python file and valid factory")
        root = path.parent.resolve()
        target = (root / relative).resolve()
        if root not in target.parents or not target.is_file():
            raise PluginError("entrypoint must exist inside the plugin package directory")
        return PluginSpec(identifier, data["name"].strip(), data["domain"].strip(),
                          data["version"], data["description"].strip(), "execute",
                          tuple(capabilities), data["api_version"], "external",
                          str(path.resolve()), entrypoint)

    def discover(self, directories: Iterable[str | Path]) -> list[dict[str, Any]]:
        """Find plugin.json manifests without importing or executing extension code."""
        paths: list[Path] = []
        for item in directories:
            root = Path(item).expanduser()
            if root.is_file() and root.name == "plugin.json":
                paths.append(root)
            elif root.is_dir():
                paths.extend(sorted(root.rglob("plugin.json")))
            if len(paths) >= _MAX_DISCOVERED_PLUGINS:
                paths = paths[:_MAX_DISCOVERED_PLUGINS]
                break
        for path in paths:
            try:
                spec = self._read_manifest(path)
                if spec.plugin_id in _BY_ID or spec.plugin_id in self._external:
                    raise PluginError(f"duplicate plugin id: {spec.plugin_id}")
                if any(p.name.casefold() == spec.name.casefold()
                       for p in self._external.values()):
                    raise PluginError(f"duplicate plugin name: {spec.name}")
                self._external[spec.plugin_id] = spec
                self._enabled.discard(spec.plugin_id)
            except PluginError as error:
                self.discovery_errors.append(f"{path}: {error}")
        return [asdict(p) for p in self._external.values()]

    def list_plugins(self) -> list[dict[str, Any]]:
        rows = []
        with self._lock:
            for spec in PLUGIN_SPECS:
                row = asdict(spec)
                row.update(
                    enabled=spec.plugin_id in self._enabled,
                    host="reaper-python",
                    execution_mode="trusted-builtin",
                    status="enabled" if spec.plugin_id in self._enabled else "disabled",
                )
                rows.append(row)
        return rows

    def get_plugin(self, name: str) -> PluginSpec:
        return self._resolve(name)

    def is_enabled(self, name: str) -> bool:
        with self._lock:
            return self._resolve(name).plugin_id in self._enabled

    def is_loaded(self, name: str) -> bool:
        return self._resolve(name).plugin_id in self._loaded

    def set_enabled(self, name: str, enabled: bool) -> bool:
        spec = self._resolve(name)
        if not isinstance(enabled, bool):
            raise PluginError("enabled state must be boolean")
        with self._lock:
            if enabled:
                self._enabled.add(spec.plugin_id)
            else:
                self._enabled.discard(spec.plugin_id)
        return enabled

    def health(self) -> dict[str, Any]:
        """Return registry readiness and per-product execution metrics."""
        with self._lock:
            plugins = {}
            for spec in PLUGIN_SPECS:
                stats = self._stats[spec.plugin_id]
                plugins[spec.plugin_id] = {
                    "name": spec.name,
                    "enabled": spec.plugin_id in self._enabled,
                    "handler_attached": spec.name in {item.name for item in PRODUCTS},
                    "invocations": stats.invocations,
                    "successes": stats.successes,
                    "failures": stats.failures,
                    "in_flight": stats.in_flight,
                    "last_status": stats.last_status,
                    "last_error": stats.last_error,
                    "last_duration_ms": round(stats.last_duration_ms, 3),
                    "mean_duration_ms": round(stats.total_duration_ms / stats.invocations, 3)
                    if stats.invocations else 0.0,
                    "max_duration_ms": round(stats.max_duration_ms, 3),
                }
            ready = all(item["handler_attached"] for item in plugins.values())
            return {
                "schema": "reaper.plugin-health.v1",
                "status": "ready" if ready else "degraded",
                "live": True,
                "ready": ready,
                "registry_count": len(PLUGIN_SPECS),
                "enabled_count": len(self._enabled),
                "active_invocations": sum(item.in_flight for item in self._stats.values()),
                "policy": {
                    "max_input_bytes": self.policy.max_input_bytes,
                    "max_output_bytes": self.policy.max_output_bytes,
                    "max_runtime_ms": self.policy.max_runtime_ms,
                    "max_concurrent_per_plugin": self.policy.max_concurrent_per_plugin,
                    "deadline_mode": "observed-after-return",
                },
                "plugins": plugins,
            }

    def run(self, name: str, **arguments: Any) -> Any:
        spec = self._resolve(name)
        input_size = _encoded_size(arguments)
        if input_size > self.policy.max_input_bytes:
            raise PluginError(
                f"{spec.name} input exceeds {self.policy.max_input_bytes} bytes"
            )
        started = time.perf_counter()
        semaphore = self._semaphores[spec.plugin_id]
        # Reserve admission and read enabled state atomically with set_enabled().
        with self._lock:
            if spec.plugin_id not in self._enabled:
                raise PluginError(f"plugin {spec.name} is disabled")
            if not semaphore.acquire(blocking=False):
                stats = self._stats[spec.plugin_id]
                stats.failures += 1
                stats.last_status = "concurrency_limited"
                stats.last_error = f"{spec.name} concurrency limit reached"
                raise PluginError(f"{spec.name} concurrency limit reached")
            stats = self._stats[spec.plugin_id]
            stats.invocations += 1
            stats.in_flight += 1
            stats.last_status = "running"
            stats.last_error = None
        try:
            result = run_product(spec.name, spec.operation, **arguments)
            output_size = _encoded_size(result)
            elapsed_ms = (time.perf_counter() - started) * 1000.0
            if output_size > self.policy.max_output_bytes:
                raise PluginError(f"{spec.name} output exceeds {self.policy.max_output_bytes} bytes")
            if elapsed_ms > self.policy.max_runtime_ms:
                raise PluginError(
                    f"{spec.name} exceeded the observed runtime deadline "
                    f"({elapsed_ms:.1f} ms > {self.policy.max_runtime_ms} ms)"
                )
            with self._lock:
                stats.successes += 1
                stats.last_status = "success"
            return result
        except (ProductError, PluginError) as error:
            with self._lock:
                stats.failures += 1
                stats.last_status = "rejected"
                stats.last_error = str(error)[:500]
            raise
        except (TypeError, ValueError, OSError) as error:
            message = f"invalid arguments for {spec.name}: {error}"
            with self._lock:
                stats.failures += 1
                stats.last_status = "error"
                stats.last_error = message[:500]
            raise PluginError(message) from error
        finally:
            elapsed_ms = (time.perf_counter() - started) * 1000.0
            with self._lock:
                stats.in_flight -= 1
                stats.total_duration_ms += elapsed_ms
                stats.last_duration_ms = elapsed_ms
                stats.max_duration_ms = max(stats.max_duration_ms, elapsed_ms)
            semaphore.release()

    def emit(self, event: str, payload: dict[str, Any] | None = None) -> dict[str, Any]:
        """Publish JSON-compatible events to currently loaded, enabled extensions."""
        if not isinstance(event, str) or not 1 <= len(event) <= 80:
            raise PluginError("event name must contain 1-80 characters")
        data = {} if payload is None else dict(payload)
        json.dumps(data, ensure_ascii=False)
        results = {}
        for plugin_id, (instance, _module_name, _api) in tuple(self._loaded.items()):
            if plugin_id not in self._enabled:
                continue
            callback = getattr(instance, "on_event", None)
            if callable(callback):
                try:
                    result = callback(event, data)
                    json.dumps(result, ensure_ascii=False)
                    results[plugin_id] = result
                except Exception as error:
                    raise PluginError(f"plugin {plugin_id} failed on event {event}: {error}") from error
        return results


def list_plugins() -> list[dict[str, Any]]:
    return PluginManager().list_plugins()
