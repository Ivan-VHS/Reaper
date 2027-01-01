"""Local, capability-bounded host adapter for Reaper Studio.

Reaper-owned workflow policy lives in applications/studio_experience/backend.rpr.
This module supplies only bounded local project/document effects and delegates
language analysis/execution to the existing reference BackendService.
It is not an OS sandbox, a remote API, or the native DABI64 desktop host.
"""

from __future__ import annotations

import hashlib
import hmac
import json
import os
import re
import shutil
import stat
import tempfile
import threading
import uuid
from dataclasses import dataclass
from pathlib import Path, PurePosixPath, PureWindowsPath
from typing import Any

from .backend_service import API_VERSION, BackendService
from .errors import ReaperError
from .runtime import Interpreter
from .parser import parse
_REAPER_SOURCE_EXTENSIONS = frozenset({'.rpr', '.rpru', '.most', '.most-uk', '.rclass', '.rflow'})

PROJECT_SCHEMA = "reaper.studio-project.v1"
DOCUMENT_SCHEMA = "reaper.studio-document.v1"
PROJECT_MANIFEST = "reaper.project.json"
STARTER_SOURCE = 'make answer := 42\nsay(answer)\n'

_PROJECT_ID = re.compile(r"^[a-z0-9](?:[a-z0-9._-]{0,62}[a-z0-9])?$")
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_MAX_MANIFEST_BYTES = 64 * 1024
_DEFAULT_MAX_DOCUMENT_BYTES = 2 * 1024 * 1024
_DEFAULT_MAX_PROJECTS = 256


class StudioBackendError(RuntimeError):
    """Stable, user-facing Studio service error."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code
        self.message = message

    def as_dict(self) -> dict[str, str]:
        return {"code": self.code, "message": self.message}


@dataclass(frozen=True, slots=True)
class ProjectInfo:
    project_id: str
    name: str
    revision: int
    entrypoint: str
    root: Path

    def as_manifest(self) -> dict[str, Any]:
        return {
            "schema": PROJECT_SCHEMA,
            "project_id": self.project_id,
            "name": self.name,
            "revision": self.revision,
            "entrypoint": self.entrypoint,
        }


@dataclass(frozen=True, slots=True)
class DocumentSnapshot:
    project_id: str
    document_id: str
    relative_path: str
    text: str
    revision: int
    sha256: str
    byte_length: int
    read_only: bool = False

    def as_contract(self) -> dict[str, Any]:
        return {
            "schema": DOCUMENT_SCHEMA,
            "document_id": self.document_id,
            "project_id": self.project_id,
            "path": self.relative_path,
            "revision": self.revision,
            "sha256": self.sha256,
            "byte_length": self.byte_length,
            "read_only": self.read_only,
        }


class StudioBackend:
    """Single-process local Studio project/document service.

    The selected workspace root is the authority boundary. Project paths are
    relative to that root, document paths are relative to a project, symlink
    components are rejected, and writes use same-directory temporary files
    followed by atomic replacement. An in-process lock serializes mutations;
    this adapter does not claim cross-process locking or an OS sandbox.
    """

    def __init__(
        self,
        workspace_root: str | os.PathLike[str],
        *,
        max_document_bytes: int = _DEFAULT_MAX_DOCUMENT_BYTES,
        max_projects: int = _DEFAULT_MAX_PROJECTS,
        allow_execution: bool = False,
        max_steps: int = 250_000,
        max_call_depth: int = 128,
        max_collection_items: int = 50_000,
        max_text_length: int = 250_000,
        max_heap_bytes: int = 32 * 1024 * 1024,
        max_output_chars: int = 128_000,
    ) -> None:
        for label, value in (
            ("max_document_bytes", max_document_bytes),
            ("max_projects", max_projects),
            ("max_steps", max_steps),
            ("max_call_depth", max_call_depth),
            ("max_collection_items", max_collection_items),
            ("max_text_length", max_text_length),
            ("max_heap_bytes", max_heap_bytes),
            ("max_output_chars", max_output_chars),
        ):
            if isinstance(value, bool) or not isinstance(value, int) or value < 1:
                raise ValueError(f"{label} must be a positive integer")
        if not isinstance(allow_execution, bool):
            raise ValueError("allow_execution must be a boolean")

        requested_root = Path(workspace_root).expanduser()
        if requested_root.is_symlink():
            raise StudioBackendError("invalid_workspace", "workspace root must not be a symbolic link")
        try:
            requested_root.mkdir(parents=True, exist_ok=True)
            self.workspace_root = requested_root.resolve(strict=True)
        except OSError as error:
            raise StudioBackendError("workspace_io", f"cannot initialize workspace root: {error}") from error
        if not self.workspace_root.is_dir():
            raise StudioBackendError("invalid_workspace", "workspace root is not a directory")

        self.max_document_bytes = max_document_bytes
        self.max_projects = max_projects
        self.allow_execution = allow_execution
        repository_root = Path(__file__).resolve().parents[1]
        source_policy_root = repository_root / "applications" / "studio_experience"
        source_shell_policy = repository_root / "studio" / "experience_shell.rpr"
        package_policy_root = (
            Path(__file__).resolve().parent
            / "studio_policy"
            / "applications"
            / "studio_experience"
        )
        package_shell_policy = (
            Path(__file__).resolve().parent
            / "studio_policy"
            / "studio"
            / "experience_shell.rpr"
        )
        if (source_policy_root / "backend.rpr").is_file() and source_shell_policy.is_file():
            self._policy_root = source_policy_root
            self._policy_file = self._policy_root / "backend.rpr"
            self._shell_policy_file = source_shell_policy
        elif (package_policy_root / "backend.rpr").is_file() and package_shell_policy.is_file():
            self._policy_root = package_policy_root
            self._policy_file = package_policy_root / "backend.rpr"
            self._shell_policy_file = package_shell_policy
        else:
            raise StudioBackendError(
                "studio_policy_unavailable",
                "Reaper Studio .rpr policy modules are missing from source and package resources",
            )
        self._lock = threading.RLock()
        self._studio_runtime_builtin_allowlist: frozenset[str] | None = None
        self._language = BackendService(
            max_steps=max_steps,
            max_call_depth=max_call_depth,
            max_collection_items=max_collection_items,
            max_text_length=max_text_length,
            max_heap_bytes=max_heap_bytes,
            max_output_chars=max_output_chars,
        )

    def authorize_operation(
        self,
        page: str,
        action: str,
        capability: str,
        *,
        confirmed: bool = False,
        expected_revision: int = 0,
        relative_path: str = "",
    ) -> str:
        """Evaluate the canonical Reaper .rpr shell and Studio policy before host effects."""
        if not isinstance(capability, str) or not capability.strip():
            raise StudioBackendError("invalid_capability", "a non-empty service capability is required")
        if not isinstance(confirmed, bool):
            raise StudioBackendError("invalid_confirmation", "confirmed must be a boolean")
        if isinstance(expected_revision, bool) or not isinstance(expected_revision, int) or expected_revision < 0 or expected_revision > 2_147_483_647:
            raise StudioBackendError("invalid_revision", "expected_revision must be a non-negative integer")
        if not isinstance(relative_path, str) or len(relative_path) > 512:
            raise StudioBackendError("invalid_path", "relative_path must be text within the 512-character bound")

        request = {
            "schema": "reaper.studio-operation.v1",
            "operation_id": f"studio-{uuid.uuid4().hex}",
            "page": page,
            "action": action,
            "scope": "studio_session",
            "confirmed": confirmed,
            "expected_revision": expected_revision,
            "relative_path": relative_path,
        }
        output: list[str] = []
        interpreter = Interpreter(
            output=output.append,
            max_steps=20_000,
            max_call_depth=64,
            max_collection_items=1_024,
            max_text_length=8_192,
            allow_native_ffi=False,
            max_heap_bytes=4 * 1024 * 1024,
            max_open_resources=4,
        )
        interpreter.globals.define("studio_operation_request", request)
        interpreter.globals.define("studio_granted_capabilities", [capability])
        dispatch_source = (
            'import "backend.rpr" as studio_policy\n'
            'make studio_runtime_builtin_names := studio_policy["studio_runtime_builtin_allowlist"]()\n'
            'emit(studio_policy["studio_operation_decision"]('
            'studio_operation_request, studio_granted_capabilities))\n'
        )
        dispatch_file = self._policy_root / "_host_dispatch.rpr"
        try:
            interpreter.run(dispatch_source, filename=str(dispatch_file))
        except (ReaperError, OSError, ValueError, RecursionError) as error:
            raise StudioBackendError(
                "studio_policy_error",
                f"Reaper Studio policy evaluation failed closed: {error}",
            ) from error
        if len(output) != 1:
            raise StudioBackendError(
                "studio_policy_error",
                "Reaper Studio policy returned an invalid decision envelope",
            )
        runtime_builtin_names = interpreter.globals.get("studio_runtime_builtin_names")
        if (
            not isinstance(runtime_builtin_names, list)
            or not runtime_builtin_names
            or len(runtime_builtin_names) > 128
            or any(not isinstance(name, str) or not name for name in runtime_builtin_names)
            or len(set(runtime_builtin_names)) != len(runtime_builtin_names)
        ):
            raise StudioBackendError(
                "studio_policy_error",
                "Reaper Studio runtime allowlist is missing, duplicated or malformed",
            )
        self._studio_runtime_builtin_allowlist = frozenset(runtime_builtin_names)
        decision = output[0]
        if decision != "dispatch-studio-service":
            code = {
                "deny-capability": "capability_denied",
                "deny-confirmation": "confirmation_required",
                "deny-scope": "scope_denied",
                "deny-invalid-operation": "invalid_operation",
                "deny-invalid-path": "invalid_path",
                "deny-invalid-capability-set": "invalid_capability_set",
            }.get(decision, "operation_denied")
            raise StudioBackendError(code, f"Reaper Studio denied {page}.{action}: {decision}")
        return decision

    @staticmethod
    def _validate_project_id(project_id: str) -> str:
        if not isinstance(project_id, str) or not _PROJECT_ID.fullmatch(project_id):
            raise StudioBackendError(
                "invalid_project_id",
                "project id must be 1..64 lowercase ASCII letters, digits, dots, underscores or hyphens",
            )
        if project_id in {".", ".."}:
            raise StudioBackendError("invalid_project_id", "project id is reserved")
        return project_id

    @staticmethod
    def _validate_project_name(name: str) -> str:
        if not isinstance(name, str):
            raise StudioBackendError("invalid_project_name", "project name must be text")
        normalized = name.strip()
        if not normalized or len(normalized) > 96 or any(ord(char) < 32 or ord(char) == 127 for char in normalized):
            raise StudioBackendError("invalid_project_name", "project name must contain 1..96 printable characters")
        return normalized

    @staticmethod
    def _validate_revision(revision: int) -> int:
        if isinstance(revision, bool) or not isinstance(revision, int) or revision < 1 or revision > 2_147_483_647:
            raise StudioBackendError("invalid_revision", "document revision must be a positive 32-bit integer")
        return revision

    @staticmethod
    def _validate_relative_path(relative_path: str) -> tuple[str, ...]:
        if not isinstance(relative_path, str) or not relative_path or len(relative_path) > 512:
            raise StudioBackendError("invalid_path", "document path must contain 1..512 characters")
        if "\x00" in relative_path or "\\" in relative_path:
            raise StudioBackendError("invalid_path", "document path must use normalized relative POSIX separators")
        if relative_path.startswith("/") or PureWindowsPath(relative_path).is_absolute() or PureWindowsPath(relative_path).drive:
            raise StudioBackendError("invalid_path", "absolute paths are not allowed")
        parts = relative_path.split("/")
        if any(part in {"", ".", ".."} for part in parts):
            raise StudioBackendError("invalid_path", "document path contains an empty, dot or parent component")
        if PurePosixPath(relative_path).as_posix() != relative_path:
            raise StudioBackendError("invalid_path", "document path is not normalized")
        return tuple(parts)

    def _project_directory(self, project_id: str, *, must_exist: bool = True) -> Path:
        project_id = self._validate_project_id(project_id)
        project_dir = self.workspace_root / project_id
        try:
            metadata = project_dir.lstat()
        except FileNotFoundError:
            if must_exist:
                raise StudioBackendError("project_not_found", f"project '{project_id}' does not exist") from None
            return project_dir
        except OSError as error:
            raise StudioBackendError("project_io", f"cannot inspect project '{project_id}': {error}") from error
        if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISDIR(metadata.st_mode):
            raise StudioBackendError("unsafe_project_path", "project root must be a real directory, not a link")
        try:
            resolved = project_dir.resolve(strict=True)
        except OSError as error:
            raise StudioBackendError("project_io", f"cannot resolve project path: {error}") from error
        if resolved.parent != self.workspace_root:
            raise StudioBackendError("unsafe_project_path", "project path escapes the selected workspace root")
        return resolved

    def _resolve_document_path(
        self,
        project_dir: Path,
        relative_path: str,
        *,
        create_parents: bool = False,
    ) -> Path:
        parts = self._validate_relative_path(relative_path)
        current = project_dir
        for part in parts[:-1]:
            candidate = current / part
            try:
                candidate.lstat()
            except FileNotFoundError:
                if not create_parents:
                    raise StudioBackendError("document_not_found", f"document directory '{part}' does not exist") from None
                try:
                    candidate.mkdir()
                except FileExistsError:
                    pass
                except OSError as error:
                    raise StudioBackendError("document_io", f"cannot create document directory: {error}") from error
            try:
                metadata = candidate.lstat()
            except OSError as error:
                raise StudioBackendError("document_io", f"cannot inspect document directory: {error}") from error
            if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISDIR(metadata.st_mode):
                raise StudioBackendError("unsafe_document_path", "document path contains a symlink or non-directory component")
            current = candidate

        target = current / parts[-1]
        try:
            metadata = target.lstat()
        except FileNotFoundError:
            return target
        except OSError as error:
            raise StudioBackendError("document_io", f"cannot inspect document: {error}") from error
        if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISREG(metadata.st_mode):
            raise StudioBackendError("unsafe_document_path", "document must be a regular file, not a link or special file")
        try:
            resolved = target.resolve(strict=True)
        except OSError as error:
            raise StudioBackendError("document_io", f"cannot resolve document path: {error}") from error
        if resolved.parent != current.resolve(strict=True):
            raise StudioBackendError("unsafe_document_path", "document path escapes its project directory")
        return resolved

    @staticmethod
    def _read_regular_file(path: Path, maximum_bytes: int, *, error_code: str) -> bytes:
        flags = os.O_RDONLY
        if hasattr(os, "O_BINARY"):
            flags |= os.O_BINARY
        if hasattr(os, "O_NOFOLLOW"):
            flags |= os.O_NOFOLLOW
        try:
            descriptor = os.open(path, flags)
        except FileNotFoundError:
            raise StudioBackendError("document_not_found", f"file not found: {path.name}") from None
        except OSError as error:
            raise StudioBackendError(error_code, f"cannot open file '{path.name}': {error}") from error
        try:
            metadata = os.fstat(descriptor)
            if not stat.S_ISREG(metadata.st_mode):
                raise StudioBackendError("unsafe_document_path", "only regular files may be read")
            if metadata.st_size > maximum_bytes:
                raise StudioBackendError("size_limit", f"file exceeds the {maximum_bytes}-byte limit")
            chunks: list[bytes] = []
            remaining = maximum_bytes + 1
            while remaining > 0:
                chunk = os.read(descriptor, min(64 * 1024, remaining))
                if not chunk:
                    break
                chunks.append(chunk)
                remaining -= len(chunk)
            rendered = b"".join(chunks)
            if len(rendered) > maximum_bytes:
                raise StudioBackendError("size_limit", f"file exceeds the {maximum_bytes}-byte limit")
            return rendered
        finally:
            os.close(descriptor)

    @staticmethod
    def _json_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
        result: dict[str, Any] = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate object key: {key}")
            result[key] = value
        return result

    @staticmethod
    def _reject_json_constant(value: str) -> None:
        raise ValueError(f"non-finite JSON number is not allowed: {value}")

    @staticmethod
    def _sync_directory(directory: Path) -> None:
        if os.name == "nt":
            return
        try:
            descriptor = os.open(directory, os.O_RDONLY)
        except OSError:
            return
        try:
            try:
                os.fsync(descriptor)
            except OSError:
                # Some filesystems do not support directory fsync.
                pass
        finally:
            os.close(descriptor)

    @classmethod
    def _atomic_write(cls, path: Path, content: bytes) -> None:
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=f".{path.name}.",
            suffix=".tmp",
            dir=str(path.parent),
        )
        temporary = Path(temporary_name)
        try:
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(content)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary, path)
            cls._sync_directory(path.parent)
        except OSError as error:
            try:
                temporary.unlink()
            except OSError:
                pass
            raise StudioBackendError("document_io", f"atomic write failed: {error}") from error
        finally:
            try:
                temporary.unlink()
            except FileNotFoundError:
                pass
            except OSError:
                pass

    @staticmethod
    def _sha256(content: bytes) -> str:
        return hashlib.sha256(content).hexdigest()

    def _load_manifest(self, project_dir: Path, expected_project_id: str) -> ProjectInfo:
        manifest_path = project_dir / PROJECT_MANIFEST
        try:
            metadata = manifest_path.lstat()
        except FileNotFoundError:
            raise StudioBackendError("invalid_project", "project manifest is missing") from None
        except OSError as error:
            raise StudioBackendError("project_io", f"cannot inspect project manifest: {error}") from error
        if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISREG(metadata.st_mode):
            raise StudioBackendError("invalid_project", "project manifest must be a regular file")
        rendered = self._read_regular_file(manifest_path, _MAX_MANIFEST_BYTES, error_code="project_io")
        try:
            manifest = json.loads(
                rendered.decode("utf-8"),
                object_pairs_hook=self._json_object,
                parse_constant=self._reject_json_constant,
            )
        except (UnicodeError, ValueError, json.JSONDecodeError, RecursionError) as error:
            raise StudioBackendError("invalid_project", f"project manifest is invalid JSON: {error}") from error
        if not isinstance(manifest, dict) or set(manifest) != {"schema", "project_id", "name", "revision", "entrypoint"}:
            raise StudioBackendError("invalid_project", "project manifest has an unsupported shape")
        if manifest.get("schema") != PROJECT_SCHEMA:
            raise StudioBackendError("unsupported_project_schema", "project manifest schema is not supported")
        project_id = self._validate_project_id(manifest.get("project_id"))
        if project_id != expected_project_id:
            raise StudioBackendError("invalid_project", "manifest project id does not match its directory")
        name = self._validate_project_name(manifest.get("name"))
        revision = manifest.get("revision")
        if isinstance(revision, bool) or not isinstance(revision, int) or not 1 <= revision <= 2_147_483_647:
            raise StudioBackendError("invalid_project", "manifest revision must be a positive 32-bit integer")
        entrypoint = manifest.get("entrypoint")
        parts = self._validate_relative_path(entrypoint)
        if Path(parts[-1]).suffix.lower() not in _REAPER_SOURCE_EXTENSIONS:
            raise StudioBackendError("invalid_project", "project entrypoint must use a supported source extension")
        try:
            entrypoint_path = self._resolve_document_path(project_dir, entrypoint)
            if not entrypoint_path.is_file():
                raise StudioBackendError("invalid_project", "project entrypoint does not exist as a regular file")
        except StudioBackendError as error:
            raise StudioBackendError("invalid_project", f"project entrypoint is unsafe or missing: {error.message}") from error
        return ProjectInfo(project_id, name, revision, entrypoint, project_dir)

    def create_project(self, project_id: str, name: str) -> ProjectInfo:
        self.authorize_operation("projects", "create-local", "studio.project.read", confirmed=True)
        project_id = self._validate_project_id(project_id)
        name = self._validate_project_name(name)
        with self._lock:
            target = self._project_directory(project_id, must_exist=False)
            try:
                target.mkdir(mode=0o700)
            except FileExistsError:
                raise StudioBackendError("project_exists", f"project '{project_id}' already exists") from None
            except OSError as error:
                raise StudioBackendError("project_io", f"cannot create project directory: {error}") from error

            try:
                source_directory = target / "src"
                source_directory.mkdir()
                manifest = {
                    "schema": PROJECT_SCHEMA,
                    "project_id": project_id,
                    "name": name,
                    "revision": 1,
                    "entrypoint": "src/main.rpr",
                }
                self._atomic_write(
                    target / PROJECT_MANIFEST,
                    json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2).encode("utf-8") + b"\n",
                )
                self._atomic_write(source_directory / "main.rpr", STARTER_SOURCE.encode("utf-8"))
            except Exception:
                try:
                    shutil.rmtree(target)
                except OSError:
                    pass
                raise
            return self.open_project(project_id)

    def open_project(self, project_id: str) -> ProjectInfo:
        self.authorize_operation("projects", "open-local", "studio.project.read")
        with self._lock:
            project_dir = self._project_directory(project_id)
            return self._load_manifest(project_dir, project_id)

    def list_projects(self) -> tuple[ProjectInfo, ...]:
        self.authorize_operation("projects", "list", "studio.project.read")
        with self._lock:
            try:
                entries = sorted(self.workspace_root.iterdir(), key=lambda item: item.name.casefold())
            except OSError as error:
                raise StudioBackendError("workspace_io", f"cannot list workspace: {error}") from error
            projects: list[ProjectInfo] = []
            for entry in entries:
                if entry.is_symlink() or not entry.is_dir():
                    continue
                if not _PROJECT_ID.fullmatch(entry.name):
                    continue
                if len(projects) >= self.max_projects:
                    raise StudioBackendError("project_limit", f"workspace exceeds the {self.max_projects}-project listing limit")
                projects.append(self._load_manifest(entry, entry.name))
            return tuple(projects)

    def read_document(
        self,
        project_id: str,
        relative_path: str,
        *,
        revision: int = 1,
        read_only: bool = False,
    ) -> DocumentSnapshot:
        revision = self._validate_revision(revision)
        self._validate_relative_path(relative_path)
        self.authorize_operation("editor", "edit", "studio.source.edit", expected_revision=revision, relative_path=relative_path)
        if not isinstance(read_only, bool):
            raise StudioBackendError("invalid_document_state", "read_only must be a boolean")
        with self._lock:
            project = self.open_project(project_id)
            path = self._resolve_document_path(project.root, relative_path)
            rendered = self._read_regular_file(path, self.max_document_bytes, error_code="document_io")
            try:
                text = rendered.decode("utf-8")
            except UnicodeDecodeError as error:
                raise StudioBackendError("invalid_encoding", f"document is not valid UTF-8: {error}") from error
            return DocumentSnapshot(
                project_id=project.project_id,
                document_id=relative_path,
                relative_path=relative_path,
                text=text,
                revision=revision,
                sha256=self._sha256(rendered),
                byte_length=len(rendered),
                read_only=read_only,
            )

    def save_document(
        self,
        project_id: str,
        relative_path: str,
        text: str,
        *,
        expected_sha256: str | None,
        revision: int,
        read_only: bool = False,
    ) -> DocumentSnapshot:
        revision = self._validate_revision(revision)
        self._validate_relative_path(relative_path)
        self.authorize_operation("editor", "save", "studio.source.edit", expected_revision=revision, relative_path=relative_path)
        if read_only:
            raise StudioBackendError("read_only_document", "read-only documents cannot be saved")
        if not isinstance(text, str) or "\x00" in text:
            raise StudioBackendError("invalid_document", "document content must be UTF-8 text without NUL characters")
        try:
            rendered = text.encode("utf-8")
        except UnicodeEncodeError as error:
            raise StudioBackendError("invalid_encoding", f"document cannot be encoded as UTF-8: {error}") from error
        if len(rendered) > self.max_document_bytes:
            raise StudioBackendError("size_limit", f"document exceeds the {self.max_document_bytes}-byte limit")
        if revision >= 2_147_483_647:
            raise StudioBackendError("revision_exhausted", "document revision reached the supported 32-bit limit")
        if expected_sha256 is not None and (
            not isinstance(expected_sha256, str) or not _SHA256.fullmatch(expected_sha256)
        ):
            raise StudioBackendError("invalid_revision_token", "expected_sha256 must be a lowercase SHA-256 digest")

        with self._lock:
            project = self.open_project(project_id)
            path = self._resolve_document_path(project.root, relative_path, create_parents=True)
            try:
                metadata = path.lstat()
            except FileNotFoundError:
                metadata = None
            except OSError as error:
                raise StudioBackendError("document_io", f"cannot inspect document before save: {error}") from error

            if metadata is not None:
                if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISREG(metadata.st_mode):
                    raise StudioBackendError("unsafe_document_path", "document must be a regular file")
                current = self._read_regular_file(path, self.max_document_bytes, error_code="document_io")
                current_hash = self._sha256(current)
                if expected_sha256 is None or not hmac.compare_digest(current_hash, expected_sha256):
                    raise StudioBackendError("write_conflict", "document changed since it was opened; reload before saving")
            elif expected_sha256 is not None:
                raise StudioBackendError("write_conflict", "document no longer exists; reload before saving")

            self._atomic_write(path, rendered)
            return DocumentSnapshot(
                project_id=project.project_id,
                document_id=relative_path,
                relative_path=relative_path,
                text=text,
                revision=revision + 1,
                sha256=self._sha256(rendered),
                byte_length=len(rendered),
                read_only=False,
            )

    def _require_reaper_source(self, relative_path: str) -> None:
        parts = self._validate_relative_path(relative_path)
        if Path(parts[-1]).suffix.lower() not in _REAPER_SOURCE_EXTENSIONS:
            raise StudioBackendError(
                "unsupported_source_type",
                "language services accept .rpr, .most and .most-uk source files only",
            )

    def check_source_text(
        self,
        project_id: str,
        relative_path: str,
        source: str,
        *,
        revision: int = 1,
    ) -> tuple[int, dict[str, Any]]:
        """Check the current editor buffer without requiring a prior disk save."""
        self._require_reaper_source(relative_path)
        revision = self._validate_revision(revision)
        self.authorize_operation("editor", "check", "studio.source.edit", expected_revision=revision, relative_path=relative_path)
        project = self.open_project(project_id)
        if not isinstance(source, str) or "\x00" in source:
            raise StudioBackendError("invalid_document", "source must be UTF-8 text without NUL characters")
        try:
            rendered = source.encode("utf-8")
        except UnicodeEncodeError as error:
            raise StudioBackendError("invalid_encoding", f"source cannot be encoded as UTF-8: {error}") from error
        if len(rendered) > self.max_document_bytes:
            raise StudioBackendError("size_limit", f"source exceeds the {self.max_document_bytes}-byte limit")
        status, result = self._language.check_source(source)
        return status, {
            "api_version": API_VERSION,
            "operation": "language.check",
            "project_id": project.project_id,
            "document_id": relative_path,
            "document_sha256": self._sha256(rendered),
            "document_revision": revision,
            "ok": bool(result.get("ok", False)),
            "result": result,
        }

    def check_document(self, project_id: str, relative_path: str) -> tuple[int, dict[str, Any]]:
        snapshot = self.read_document(project_id, relative_path)
        return self.check_source_text(
            snapshot.project_id,
            snapshot.relative_path,
            snapshot.text,
            revision=snapshot.revision,
        )

    @staticmethod
    def _contains_maza_directive(source: str) -> bool:
        """Detect MAZA imports, which must not bypass the restricted backend."""
        try:
            tree = parse(source, "<studio-restricted-run>")
        except ReaperError:
            # Let BackendService return the canonical parser diagnostic.
            return False
        pending = [tree]
        while pending:
            node = pending.pop()
            if node.kind == "maza":
                return True
            pending.extend(node.children or [])
        return False

    def run_document(
        self,
        project_id: str,
        relative_path: str,
        *,
        engine: str = "treewalk",
        confirmed: bool = False,
        revision: int = 1,
    ) -> tuple[int, dict[str, Any]]:
        if not self.allow_execution:
            raise StudioBackendError("execution_disabled", "Studio source execution is disabled by configuration")
        if confirmed is not True:
            raise StudioBackendError("confirmation_required", "source execution requires per-operation confirmation")
        if engine not in {"treewalk", "vm"}:
            raise StudioBackendError("invalid_engine", "engine must be treewalk or vm")
        self._require_reaper_source(relative_path)
        revision = self._validate_revision(revision)
        self.authorize_operation(
            "editor",
            "run",
            "reaper.runtime.execute",
            confirmed=True,
            expected_revision=revision,
            relative_path=relative_path,
        )
        snapshot = self.read_document(project_id, relative_path, revision=revision)
        if self._contains_maza_directive(snapshot.text):
            status, result = 422, {
                "api_version": API_VERSION,
                "ok": False,
                "error": {
                    "code": "restricted_effect",
                    "message": "MAZA links are disabled in Studio restricted execution",
                },
            }
        else:
            allowed_builtins = self._studio_runtime_builtin_allowlist
            if allowed_builtins is None:
                raise StudioBackendError(
                    "studio_policy_error",
                    "Reaper Studio runtime allowlist was not initialized",
                )
            status, result = self._language.run_source(
                snapshot.text,
                engine,
                allowed_builtins=allowed_builtins,
            )
        return status, {
            "api_version": API_VERSION,
            "operation": "language.run",
            "project_id": snapshot.project_id,
            "document_id": snapshot.document_id,
            "document_sha256": snapshot.sha256,
            "document_revision": snapshot.revision,
            "result": result,
        }

    def capability_report(self) -> tuple[dict[str, str], ...]:
        """Return real service maturity; unbound Studio surfaces stay unbound."""
        return (
            {"id": "projects.list", "status": "implemented", "boundary": "Selected local workspace root"},
            {"id": "projects.create", "status": "implemented", "boundary": "Explicit local creation; no remote sync"},
            {"id": "projects.open", "status": "implemented", "boundary": "Versioned manifest validation"},
            {"id": "documents.read", "status": "implemented", "boundary": "Project-relative bounded UTF-8 reads"},
            {"id": "documents.save", "status": "implemented", "boundary": "Atomic replacement and optimistic SHA-256 checks"},
            {"id": "language.check", "status": "implemented", "boundary": "Existing Reaper parser and conservative type checker"},
            {
                "id": "language.run",
                "status": "opt_in",
                "boundary": "Restricted reference runtime; configuration and per-call confirmation required",
            },
            {"id": "compiler.build", "status": "not_bound", "boundary": "No qualified Studio build service in this adapter"},
            {"id": "debug.session", "status": "not_bound", "boundary": "Existing DAP subset is separate"},
            {"id": "tests.explorer", "status": "not_bound", "boundary": "No Studio test-discovery service is connected"},
            {"id": "desktop.windowing", "status": "not_bound", "boundary": "Native DABI64 host service is not connected"},
            {"id": "desktop.session", "status": "not_bound", "boundary": "No crash-safe native desktop session adapter is connected"},
        )
