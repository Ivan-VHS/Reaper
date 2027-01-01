"""Versioned plugin host for built-ins and explicitly trusted local extensions.

Discovery reads metadata only. External Python code is imported only after the caller
makes an explicit trust decision. In-process Python extensions are NOT OS-sandboxed.
"""
from __future__ import annotations

import json
import re
import threading
import time
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any, Iterable

from .capabilities import (
    CapabilityAuthority,
    CapabilityDenied,
    CapabilityError,
    CapabilityRequest,
    CapabilityToken,
)
from .products import PRODUCTS, ProductError, run_product


PLUGIN_API_VERSION = 1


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
    """Dispatches built-ins only while a matching scoped capability is active."""

    def __init__(
        self,
        enabled: Iterable[str] | None = None,
        *,
        authority: CapabilityAuthority | None = None,
        capability_ttl_seconds: int = 3_600,
        policy: PluginExecutionPolicy | None = None,
    ) -> None:
        if policy is not None and not isinstance(policy, PluginExecutionPolicy):
            raise PluginError("policy must be a PluginExecutionPolicy")
        self.policy = policy or PluginExecutionPolicy()
        if isinstance(enabled, str):
            raise PluginError("enabled plugins must be an iterable of complete names, not a string")
        if isinstance(capability_ttl_seconds, bool) or not isinstance(capability_ttl_seconds, int):
            raise PluginError("capability_ttl_seconds must be an integer")
        if not 1 <= capability_ttl_seconds <= 86_400:
            raise PluginError("plugin capability TTL must be within 1..86400 seconds")
        if authority is not None and not isinstance(authority, CapabilityAuthority):
            raise PluginError("authority must be a CapabilityAuthority")
        if policy is not None and not isinstance(policy, PluginExecutionPolicy):
            raise PluginError("policy must be a PluginExecutionPolicy")
        self.policy = policy or PluginExecutionPolicy()
        self._authority = authority or CapabilityAuthority(max_ttl_seconds=capability_ttl_seconds)
        self._owns_authority = authority is None
        if capability_ttl_seconds > self._authority.max_ttl_seconds:
            raise PluginError("plugin capability TTL exceeds authority policy")
        self._capability_ttl_seconds = capability_ttl_seconds
        self._enabled: set[str] = set()
        self._grants: dict[str, CapabilityToken] = {}
        self._external: dict[str, PluginSpec] = {}
        self._lock = threading.RLock()
        self._stats: dict[str, _PluginRunStats] = {
            spec.plugin_id: _PluginRunStats() for spec in PLUGIN_SPECS
        }
        self._semaphores: dict[str, threading.BoundedSemaphore] = {
            spec.plugin_id: threading.BoundedSemaphore(
                self.policy.max_concurrent_per_plugin
            )
            for spec in PLUGIN_SPECS
        }
        names = (spec.name for spec in PLUGIN_SPECS) if enabled is None else enabled
        try:
            for name in names:
                self.set_enabled(name, True)
        except Exception:
            self.close()
            raise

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
    def _principal(spec: PluginSpec) -> str:
        return f"reaper-plugin:{spec.plugin_id}"

    @staticmethod
    def _resource(spec: PluginSpec) -> str:
        return f"plugins/{spec.plugin_id}"

    def _issue_grant(self, spec: PluginSpec) -> CapabilityToken:
        request = CapabilityRequest.parse(
            {
                "principal": self._principal(spec),
                "resource": self._resource(spec),
                "actions": ("invoke", spec.operation, *spec.capabilities),
                "ttl_seconds": self._capability_ttl_seconds,
            },
            max_ttl_seconds=self._authority.max_ttl_seconds,
        )
        return self._authority.issue(request)

    def _grant_is_active(self, spec: PluginSpec) -> bool:
        token = self._grants.get(spec.plugin_id)
        if token is None:
            return False
        try:
            self._authority.verify(
                token,
                principal=self._principal(spec),
                resource=self._resource(spec),
                action="invoke",
            )
            self._authority.verify(
                token,
                principal=self._principal(spec),
                resource=self._resource(spec),
                action=spec.operation,
            )
            return True
        except CapabilityDenied:
            return False

    def list_plugins(self) -> list[dict[str, Any]]:
        with self._lock:
            rows = []
            for spec in PLUGIN_SPECS:
                row = asdict(spec)
                active = spec.plugin_id in self._enabled and self._grant_is_active(spec)
                row.update(
                    enabled=active,
                    host="reaper-python",
                    status="enabled" if active else "disabled",
                    capability_grant="active" if active else "absent_or_revoked",
                )
                rows.append(row)
            return rows

    def get_plugin(self, name: str) -> PluginSpec:
        return self._resolve(name)

    def is_enabled(self, name: str) -> bool:
        spec = self._resolve(name)
        with self._lock:
            return spec.plugin_id in self._enabled and self._grant_is_active(spec)

    def set_enabled(self, name: str, enabled: bool) -> bool:
        spec = self._resolve(name)
        if not isinstance(enabled, bool):
            raise PluginError("enabled state must be boolean")
        with self._lock:
            if enabled:
                current = self._grants.get(spec.plugin_id)
                if current is not None and self._grant_is_active(spec):
                    self._enabled.add(spec.plugin_id)
                    return True
                if current is not None:
                    self._authority.revoke(current)
                try:
                    token = self._issue_grant(spec)
                except CapabilityError as error:
                    raise PluginError(f"cannot issue plugin capability for {spec.name}: {error}") from error
                self._grants[spec.plugin_id] = token
                self._enabled.add(spec.plugin_id)
            else:
                self._enabled.discard(spec.plugin_id)
                current = self._grants.pop(spec.plugin_id, None)
                if current is not None:
                    self._authority.revoke(current)
            return enabled

    def revoke_capabilities(self, name: str) -> bool:
        """Revoke one plugin's grant and disable it atomically from this host."""
        spec = self._resolve(name)
        with self._lock:
            self._enabled.discard(spec.plugin_id)
            token = self._grants.pop(spec.plugin_id, None)
            return self._authority.revoke(token) if token is not None else False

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
        """Invoke one trusted built-in under size, concurrency and capability limits.

        Runtime limits are observed after a handler returns. They do not interrupt
        in-process Python code; untrusted extensions require an OS-isolated host.
        """
        spec = self._resolve(name)
        input_size = _encoded_size(arguments)
        if input_size > self.policy.max_input_bytes:
            raise PluginError(
                f"plugin input exceeds {self.policy.max_input_bytes} bytes"
            )

        with self._lock:
            if spec.plugin_id not in self._enabled:
                semaphore.release()
                raise PluginError(f"plugin {spec.name} is disabled")
            token = self._grants.get(spec.plugin_id)
            if token is None or not self._grant_is_active(spec):
                self._enabled.discard(spec.plugin_id)
                self._grants.pop(spec.plugin_id, None)
                semaphore.release()
                raise PluginError(f"plugin {spec.name} has no active capability grant")

            semaphore = self._semaphores.setdefault(
                spec.plugin_id,
                threading.BoundedSemaphore(self.policy.max_concurrent_per_plugin),
            )
            stats = self._stats.setdefault(spec.plugin_id, _PluginRunStats())
            if not semaphore.acquire(blocking=False):
                raise PluginError(
                    f"plugin {spec.name} concurrency limit "
                    f"({self.policy.max_concurrent_per_plugin}) reached"
                )
            stats.invocations += 1
            stats.in_flight += 1
            stats.last_status = "running"
            stats.last_error = None

        started = time.monotonic()
        succeeded = False
        failure: str | None = None
        try:
            try:
                with self._authority.authorized(
                    token,
                    principal=self._principal(spec),
                    resource=self._resource(spec),
                    action="invoke",
                ):
                    self._authority.verify(
                        token,
                        principal=self._principal(spec),
                        resource=self._resource(spec),
                        action=spec.operation,
                    )
                    result = run_product(spec.name, spec.operation, **arguments)
            except CapabilityDenied as error:
                with self._lock:
                    self._enabled.discard(spec.plugin_id)
                    self._grants.pop(spec.plugin_id, None)
                raise PluginError(
                    f"plugin {spec.name} has no active capability grant"
                ) from error
            except ProductError:
                raise
            except TypeError as error:
                raise PluginError(
                    f"invalid arguments for {spec.name}: {error}"
                ) from error

            output_size = _encoded_size(result)
            if output_size > self.policy.max_output_bytes:
                raise PluginError(
                    f"plugin output exceeds {self.policy.max_output_bytes} bytes"
                )

            duration_ms = (time.monotonic() - started) * 1000.0
            if duration_ms > self.policy.max_runtime_ms:
                raise PluginError(
                    f"plugin execution exceeded {self.policy.max_runtime_ms} ms "
                    "runtime budget (observed after handler return)"
                )

            succeeded = True
            return result
        except Exception as error:
            failure = f"{type(error).__name__}: {error}"[:2000]
            raise
        finally:
            duration_ms = (time.monotonic() - started) * 1000.0
            with self._lock:
                stats.in_flight = max(0, stats.in_flight - 1)
                stats.total_duration_ms += duration_ms
                stats.last_duration_ms = duration_ms
                stats.max_duration_ms = max(stats.max_duration_ms, duration_ms)
                if succeeded:
                    stats.successes += 1
                    stats.last_status = "success"
                else:
                    stats.failures += 1
                    stats.last_status = "failure"
                    stats.last_error = failure
            semaphore.release()

    def close(self) -> None:
        """Revoke this manager's grants; close only an authority it owns."""
        with self._lock:
            for token in tuple(self._grants.values()):
                self._authority.revoke(token)
            self._grants.clear()
            self._enabled.clear()
            if self._owns_authority:
                self._authority.close()


def list_plugins() -> list[dict[str, Any]]:
    manager = PluginManager()
    try:
        return manager.list_plugins()
    finally:
        manager.close()
