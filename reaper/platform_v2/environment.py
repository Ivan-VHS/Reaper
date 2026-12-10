"""Project and developer environment for Reaper Language Core v2."""

from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path
from typing import Any, Callable

from ..formatter import format_document
from .core import CoreCompilation, compile_source
from .runtime import DEFAULT_EFFECTS, ExecutionResult, RuntimePolicy, RuntimeSession


_MANIFEST = "reaper.project.json"
_ALLOWED_CONFIG_KEYS = {"schema", "name", "entry", "engine", "allowed_effects", "limits"}
_ALLOWED_LIMIT_KEYS = {
    "max_steps", "max_call_depth", "max_collection_items", "max_text_length",
    "max_heap_bytes", "max_open_resources",
}


@dataclass(frozen=True, slots=True)
class WorkspaceConfig:
    name: str = "reaper-workspace"
    entry: str = "main.rpr"
    engine: str = "treewalk"
    allowed_effects: frozenset[str] = DEFAULT_EFFECTS
    max_steps: int = 1_000_000
    max_call_depth: int = 256
    max_collection_items: int = 100_000
    max_text_length: int = 1_000_000
    max_heap_bytes: int = 64 * 1024 * 1024
    max_open_resources: int = 64

    @classmethod
    def from_mapping(cls, value: dict[str, Any]) -> "WorkspaceConfig":
        if not isinstance(value, dict):
            raise ValueError("project manifest must contain a JSON object")
        unknown = set(value) - _ALLOWED_CONFIG_KEYS
        if unknown:
            raise ValueError("unknown project setting(s): " + ", ".join(sorted(unknown)))
        schema = value.get("schema", "reaper.project.v2")
        if schema != "reaper.project.v2":
            raise ValueError(f"unsupported project schema: {schema!r}")
        name = value.get("name", "reaper-workspace")
        entry = value.get("entry", "main.rpr")
        engine = value.get("engine", "treewalk")
        effects = value.get("allowed_effects", sorted(DEFAULT_EFFECTS))
        limits = value.get("limits", {})
        if not isinstance(name, str) or not name.strip():
            raise ValueError("project name must be non-empty text")
        if not isinstance(entry, str) or not entry.strip():
            raise ValueError("project entry must be a non-empty relative path")
        if Path(entry).is_absolute():
            raise ValueError("project entry must be relative to the workspace")
        if not isinstance(engine, str) or engine not in {"treewalk", "vm"}:
            raise ValueError("project engine must be 'treewalk' or 'vm'")
        if (
            not isinstance(effects, list)
            or any(not isinstance(item, str) for item in effects)
            or len(effects) != len(set(effects))
        ):
            raise ValueError("allowed_effects must be a unique array of effect names")
        if not isinstance(limits, dict):
            raise ValueError("limits must be a JSON object")
        unknown_limits = set(limits) - _ALLOWED_LIMIT_KEYS
        if unknown_limits:
            raise ValueError("unknown runtime limit(s): " + ", ".join(sorted(unknown_limits)))
        defaults = {
            "max_steps": 1_000_000,
            "max_call_depth": 256,
            "max_collection_items": 100_000,
            "max_text_length": 1_000_000,
            "max_heap_bytes": 64 * 1024 * 1024,
            "max_open_resources": 64,
        }
        defaults.update(limits)
        if any(type(item) is not int or item < 1 for item in defaults.values()):
            raise ValueError("runtime limits must be positive integers")
        return cls(
            name=name,
            entry=entry,
            engine=engine,
            allowed_effects=frozenset(effects),
            **defaults,
        )

    def runtime_policy(self) -> RuntimePolicy:
        return RuntimePolicy(
            allowed_effects=self.allowed_effects,
            engine=self.engine,
            max_steps=self.max_steps,
            max_call_depth=self.max_call_depth,
            max_collection_items=self.max_collection_items,
            max_text_length=self.max_text_length,
            max_heap_bytes=self.max_heap_bytes,
            max_open_resources=self.max_open_resources,
        )


class Workspace:
    """A root-confined project workspace with check, format and run operations."""

    def __init__(self, root: Path, config: WorkspaceConfig) -> None:
        self.root = root.resolve()
        self.config = config
        self.manifest = self.root / _MANIFEST
        self.entry_path = self._resolve_entry(config.entry)

    @classmethod
    def open(cls, root: str | Path) -> "Workspace":
        workspace_root = Path(root).expanduser().resolve()
        if not workspace_root.is_dir():
            raise ValueError(f"workspace directory does not exist: {workspace_root}")
        manifest = workspace_root / _MANIFEST
        if not manifest.exists():
            return cls(workspace_root, WorkspaceConfig())
        try:
            value = json.loads(manifest.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as error:
            raise ValueError(f"cannot read {manifest}: {error}") from error
        return cls(workspace_root, WorkspaceConfig.from_mapping(value))

    def _resolve_entry(self, entry: str) -> Path:
        candidate = (self.root / entry).resolve()
        if not candidate.is_relative_to(self.root):
            raise ValueError("project entry escapes the workspace root")
        return candidate

    def read_source(self) -> str:
        try:
            return self.entry_path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            raise ValueError(f"cannot read project entry {self.entry_path}: {error}") from error

    def check(self) -> CoreCompilation:
        return compile_source(
            self.read_source(),
            str(self.entry_path),
            allowed_effects=self.config.allowed_effects,
        )

    def run(self, output: Callable[[str], None] | None = None) -> ExecutionResult:
        session = RuntimeSession(self.config.runtime_policy(), output=output)
        return session.execute(self.read_source(), str(self.entry_path))

    def formatted_source(self, indent_width: int = 4) -> str:
        return format_document(self.read_source(), indent_width=indent_width)

    def write_formatted(self, indent_width: int = 4) -> None:
        formatted = self.formatted_source(indent_width)
        self.entry_path.write_text(formatted, encoding="utf-8")
