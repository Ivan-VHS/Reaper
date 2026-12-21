"""Local crash-recovery snapshots for Reaper Studio.

Snapshots never modify the source document. A host may offer the saved buffer
for recovery; the user decides whether to continue editing or discard it.
"""
from __future__ import annotations

from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import tempfile
from typing import Any
from datetime import datetime, timezone

CONTRACT = "reaper.studio.recovery.v1"
MAX_SNAPSHOT_BYTES = 8 * 1024 * 1024


def default_recovery_path() -> Path:
    """Return a per-user application-data path without creating it."""
    if os.name == "nt":
        root = Path(os.environ.get("LOCALAPPDATA") or (Path.home() / "AppData" / "Local"))
    elif os.name == "darwin":
        root = Path.home() / "Library" / "Application Support"
    else:
        root = Path(os.environ.get("XDG_DATA_HOME") or (Path.home() / ".local" / "share"))
    return root / "ReaperStudio" / "recovery.json"


def text_digest(content: str) -> str:
    """Hash the exact text held by the editor or written to disk."""
    return hashlib.sha256(content.encode("utf-8")).hexdigest()


def file_digest(path: Path) -> str | None:
    """Hash a file incrementally; return None when it cannot be read."""
    digest = hashlib.sha256()
    try:
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
    except OSError:
        return None
    return digest.hexdigest()


@dataclass(frozen=True)
class RecoverySnapshot:
    content: str
    source_path: str | None
    baseline_digest: str | None
    saved_at: str


class RecoveryStore:
    """Atomic, bounded JSON storage for one local editor recovery snapshot."""

    def __init__(self, path: Path | str | None = None) -> None:
        self.path = Path(path) if path is not None else default_recovery_path()

    def save(
        self,
        content: str,
        source_path: Path | str | None,
        baseline_digest: str | None,
    ) -> bool:
        try:
            encoded = content.encode("utf-8")
        except UnicodeError:
            return False
        if len(encoded) > MAX_SNAPSHOT_BYTES:
            self.clear()
            return False
        if baseline_digest is not None and (
            len(baseline_digest) != 64
            or any(character not in "0123456789abcdef" for character in baseline_digest.lower())
        ):
            return False

        payload = {
            "contract": CONTRACT,
            "content": content,
            "source_path": str(source_path) if source_path is not None else None,
            "baseline_digest": baseline_digest.lower() if baseline_digest else None,
            "saved_at": datetime.now(timezone.utc).isoformat(),
        }
        temporary_path: Path | None = None
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(
                "w",
                encoding="utf-8",
                newline="\n",
                dir=self.path.parent,
                prefix=self.path.name + ".",
                suffix=".tmp",
                delete=False,
            ) as stream:
                temporary_path = Path(stream.name)
                json.dump(payload, stream, ensure_ascii=False, separators=(",", ":"))
                stream.flush()
                os.fsync(stream.fileno())
            try:
                os.chmod(temporary_path, 0o600)
            except OSError:
                pass
            os.replace(temporary_path, self.path)
            temporary_path = None
            return True
        except (OSError, UnicodeError, TypeError, ValueError):
            return False
        finally:
            if temporary_path is not None:
                try:
                    temporary_path.unlink(missing_ok=True)
                except OSError:
                    pass

    def load(self) -> RecoverySnapshot | None:
        try:
            raw = self.path.read_text(encoding="utf-8")
            if len(raw.encode("utf-8")) > MAX_SNAPSHOT_BYTES + 64 * 1024:
                return None
            payload: Any = json.loads(raw)
        except (OSError, UnicodeError, json.JSONDecodeError):
            return None

        if not isinstance(payload, dict) or payload.get("contract") != CONTRACT:
            return None
        content = payload.get("content")
        source_path = payload.get("source_path")
        baseline_digest = payload.get("baseline_digest")
        saved_at = payload.get("saved_at")
        if not isinstance(content, str) or len(content.encode("utf-8")) > MAX_SNAPSHOT_BYTES:
            return None
        if source_path is not None and not isinstance(source_path, str):
            return None
        if baseline_digest is not None and (
            not isinstance(baseline_digest, str)
            or len(baseline_digest) != 64
            or any(character not in "0123456789abcdef" for character in baseline_digest.lower())
        ):
            return None
        if not isinstance(saved_at, str):
            return None
        return RecoverySnapshot(content, source_path, baseline_digest, saved_at)

    def clear(self) -> None:
        try:
            self.path.unlink(missing_ok=True)
        except OSError:
            pass
