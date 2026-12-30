"""Verified NEKO package format and explicit host-side execution environment."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Sequence

from .neko import compose_file_extension

SCHEMA = "reaper.neko.runtime.v1"
MAGIC = b"RNEKO\r\n\x1a"
_HEADER = struct.Struct(">8sI")
MAX_MANIFEST_BYTES = 1 * 1024 * 1024
DEFAULT_MAX_PACKAGE_BYTES = 512 * 1024 * 1024
MAX_PACKAGE_BYTES = 4 * 1024 * 1024 * 1024
CHUNK_SIZE = 1024 * 1024
MAX_TIMEOUT_SECONDS = 300
MAX_MEMORY_MIB = 4096
_MAX_COMPONENT_NAME = 255
_OUTPUT_NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,127}\Z", re.ASCII)
_SHA256 = re.compile(r"[0-9a-f]{64}\Z", re.ASCII)
_ENVIRONMENT_KEYS = (
    "PATH", "SystemRoot", "WINDIR", "COMSPEC", "PATHEXT",
    "HOME", "USERPROFILE", "TMP", "TEMP", "TMPDIR",
    "LANG", "LC_ALL", "LC_CTYPE",
)


class NekoRuntimeError(ValueError):
    """A NEKO runtime package or launch request is invalid."""


@dataclass(frozen=True, slots=True)
class PackageArtifact:
    output_path: Path
    extension_code: str
    source_bytes: int
    manifest_sha256: str
    entrypoint: str

    def report(self) -> dict[str, Any]:
        return {
            "package": str(self.output_path),
            "extension": "." + self.extension_code,
            "source_bytes": self.source_bytes,
            "manifest_sha256": self.manifest_sha256,
            "entrypoint": self.entrypoint,
            "schema": SCHEMA,
        }


@dataclass(frozen=True, slots=True)
class LoadedPackage:
    path: Path
    manifest: dict[str, Any]
    payload_offset: int
    file_size: int

    @property
    def components(self) -> tuple[dict[str, Any], ...]:
        return tuple(self.manifest["components"])


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise NekoRuntimeError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise NekoRuntimeError(f"non-finite JSON number is not permitted: {value}")


def _safe_component_name(value: Any) -> str:
    if not isinstance(value, str) or not value:
        raise NekoRuntimeError(f"unsafe component filename: {value!r}")
    try:
        encoded_length = len(value.encode("utf-8"))
    except UnicodeError as error:
        raise NekoRuntimeError("component filenames must be valid UTF-8") from error
    if (
        encoded_length > _MAX_COMPONENT_NAME
        or value in {".", ".."}
        or "/" in value
        or "\\" in value
        or any(ord(character) < 32 or ord(character) == 127 for character in value)
    ):
        raise NekoRuntimeError(f"unsafe component filename: {value!r}")
    return value


def _source_file(path: str | os.PathLike[str]) -> Path:
    try:
        candidate = Path(path).expanduser()
        if candidate.is_symlink():
            raise NekoRuntimeError(f"symbolic-link input is not permitted: {candidate}")
        resolved = candidate.resolve(strict=True)
        if not resolved.is_file():
            raise NekoRuntimeError(f"input is not a regular file: {candidate}")
        _safe_component_name(resolved.name)
        return resolved
    except (OSError, RuntimeError, TypeError) as error:
        if isinstance(error, NekoRuntimeError):
            raise
        raise NekoRuntimeError(f"cannot resolve input file {path!s}: {error}") from error


def _hash_file(path: Path) -> tuple[int, str]:
    digest = hashlib.sha256()
    size = 0
    try:
        with path.open("rb") as stream:
            while True:
                chunk = stream.read(CHUNK_SIZE)
                if not chunk:
                    break
                size += len(chunk)
                digest.update(chunk)
    except OSError as error:
        raise NekoRuntimeError(f"cannot read component {path}: {error}") from error
    return size, digest.hexdigest()


def _safe_output_name(value: str | None) -> str:
    name = "combined" if value is None else value
    if not isinstance(name, str) or _OUTPUT_NAME.fullmatch(name) is None:
        raise NekoRuntimeError(
            "output name must be 1..128 ASCII letters, digits, '.', '_' or '-' "
            "and start with a letter or digit"
        )
    return name


def _publish_atomically(temporary: Path, destination: Path, *, overwrite: bool) -> None:
    try:
        if overwrite:
            os.replace(temporary, destination)
        else:
            os.link(temporary, destination)
    except FileExistsError as error:
        raise NekoRuntimeError(f"output already exists: {destination}") from error
    except OSError as error:
        raise NekoRuntimeError(f"cannot publish package {destination}: {error}") from error


def create_package(
    first_path: str | os.PathLike[str],
    second_path: str | os.PathLike[str],
    *,
    output_dir: str | os.PathLike[str] | None = None,
    output_name: str | None = None,
    entrypoint: str = "first",
    overwrite: bool = False,
    max_bytes: int = DEFAULT_MAX_PACKAGE_BYTES,
) -> PackageArtifact:
    """Create a self-describing two-component NEKO package without changing legacy compose."""
    if entrypoint not in {"first", "second"}:
        raise NekoRuntimeError("entrypoint must be 'first' or 'second'")
    if isinstance(max_bytes, bool) or not isinstance(max_bytes, int) or not 0 <= max_bytes <= MAX_PACKAGE_BYTES:
        raise NekoRuntimeError(f"max_bytes must be between 0 and {MAX_PACKAGE_BYTES}")
    first = _source_file(first_path)
    second = _source_file(second_path)
    try:
        if os.path.samefile(first, second):
            raise NekoRuntimeError("the two package components must be different files")
    except OSError as error:
        raise NekoRuntimeError(f"cannot compare package inputs: {error}") from error
    if first.name.casefold() == second.name.casefold():
        raise NekoRuntimeError(
            "component filenames collide in the portable package namespace; rename one input first"
        )

    first_size, first_hash = _hash_file(first)
    second_size, second_hash = _hash_file(second)
    total_size = first_size + second_size
    if total_size > max_bytes:
        raise NekoRuntimeError(f"combined input exceeds the {max_bytes}-byte package limit")

    code = compose_file_extension(first, second)
    directory = Path(output_dir).expanduser().resolve() if output_dir is not None else first.parent
    if not directory.is_dir():
        raise NekoRuntimeError(f"output directory does not exist: {directory}")
    destination = directory / f"{_safe_output_name(output_name)}.{code}"
    if destination.is_symlink():
        raise NekoRuntimeError(f"refusing symbolic-link output: {destination}")
    for source in (first, second):
        if destination == source:
            raise NekoRuntimeError("package output must not overwrite an input")
        if destination.exists():
            try:
                if os.path.samefile(destination, source):
                    raise NekoRuntimeError("package output must not refer to an input file")
            except OSError as error:
                raise NekoRuntimeError(f"cannot compare output and input identities: {error}") from error
    if destination.exists() and not overwrite:
        raise NekoRuntimeError(f"output already exists: {destination}")

    components = [
        {
            "id": "first",
            "name": first.name,
            "extension": first.suffix.casefold(),
            "size": first_size,
            "sha256": first_hash,
            "offset": 0,
        },
        {
            "id": "second",
            "name": second.name,
            "extension": second.suffix.casefold(),
            "size": second_size,
            "sha256": second_hash,
            "offset": first_size,
        },
    ]
    manifest = {
        "schema": SCHEMA,
        "version": 1,
        "created_by": "Reaper NEKO",
        "entrypoint": entrypoint,
        "components": components,
    }
    manifest_bytes = json.dumps(
        manifest, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
    ).encode("utf-8")
    if not manifest_bytes or len(manifest_bytes) > MAX_MANIFEST_BYTES:
        raise NekoRuntimeError("runtime manifest exceeds the supported size limit")
    header = _HEADER.pack(MAGIC, len(manifest_bytes))

    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb", prefix=".neko-runtime-", suffix=".tmp",
            dir=directory, delete=False,
        ) as output:
            temporary = Path(output.name)
            output.write(header)
            output.write(manifest_bytes)
            for source, expected_size, expected_hash in (
                (first, first_size, first_hash),
                (second, second_size, second_hash),
            ):
                digest = hashlib.sha256()
                copied = 0
                with source.open("rb") as input_stream:
                    while True:
                        chunk = input_stream.read(CHUNK_SIZE)
                        if not chunk:
                            break
                        copied += len(chunk)
                        digest.update(chunk)
                        output.write(chunk)
                if copied != expected_size or digest.hexdigest() != expected_hash:
                    raise NekoRuntimeError(
                        f"component changed while packaging; retry with stable inputs: {source}"
                    )
            output.flush()
            os.fsync(output.fileno())
        _publish_atomically(temporary, destination, overwrite=overwrite)
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass
        temporary = None
        return PackageArtifact(
            output_path=destination,
            extension_code=code,
            source_bytes=total_size,
            manifest_sha256=hashlib.sha256(manifest_bytes).hexdigest(),
            entrypoint=entrypoint,
        )
    except NekoRuntimeError:
        raise
    except OSError as error:
        raise NekoRuntimeError(f"cannot create runtime package {destination}: {error}") from error
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass


def _validate_manifest(value: Any, payload_size: int) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise NekoRuntimeError("runtime manifest must be a JSON object")
    if set(value) != {"schema", "version", "created_by", "entrypoint", "components"}:
        raise NekoRuntimeError("runtime manifest fields do not match reaper.neko.runtime.v1")
    if value["schema"] != SCHEMA or type(value["version"]) is not int or value["version"] != 1:
        raise NekoRuntimeError("unsupported NEKO runtime schema or version")
    if value["created_by"] != "Reaper NEKO":
        raise NekoRuntimeError("runtime manifest creator does not match Reaper NEKO")
    entrypoint = value["entrypoint"]
    if not isinstance(entrypoint, str) or entrypoint not in {"first", "second"}:
        raise NekoRuntimeError("runtime manifest has an invalid entrypoint")
    components = value["components"]
    if not isinstance(components, list) or len(components) != 2:
        raise NekoRuntimeError("NEKO runtime packages must contain exactly two components")

    cursor = 0
    seen_names: set[str] = set()
    seen_ids: set[str] = set()
    for index, component in enumerate(components):
        if not isinstance(component, dict) or set(component) != {
            "id", "name", "extension", "size", "sha256", "offset"
        }:
            raise NekoRuntimeError(f"component {index} has invalid manifest fields")
        component_id = "first" if index == 0 else "second"
        if component["id"] != component_id or component_id in seen_ids:
            raise NekoRuntimeError("component order and IDs must be first, then second")
        seen_ids.add(component_id)
        name = _safe_component_name(component["name"])
        if name.casefold() in seen_names:
            raise NekoRuntimeError("component filenames collide in the portable package namespace")
        seen_names.add(name.casefold())
        extension = component["extension"]
        if not isinstance(extension, str) or extension != Path(name).suffix.casefold():
            raise NekoRuntimeError(f"component extension does not match filename: {name}")
        size = component["size"]
        offset = component["offset"]
        if type(size) is not int or size < 0 or size > MAX_PACKAGE_BYTES:
            raise NekoRuntimeError(f"component size is invalid: {name}")
        if type(offset) is not int or offset != cursor:
            raise NekoRuntimeError(f"component payload offsets are not contiguous: {name}")
        digest = component["sha256"]
        if not isinstance(digest, str) or _SHA256.fullmatch(digest) is None:
            raise NekoRuntimeError(f"component SHA-256 is invalid: {name}")
        cursor += size
        if cursor > MAX_PACKAGE_BYTES:
            raise NekoRuntimeError("package payload exceeds the supported size limit")
    if value["entrypoint"] not in seen_ids:
        raise NekoRuntimeError("entrypoint does not name a packaged component")
    if cursor != payload_size:
        raise NekoRuntimeError(
            f"package payload length mismatch: manifest declares {cursor} bytes, file contains {payload_size}"
        )
    return value


def load_package(path: str | os.PathLike[str]) -> LoadedPackage:
    candidate = Path(path).expanduser()
    if candidate.is_symlink():
        raise NekoRuntimeError(f"symbolic-link package is not permitted: {candidate}")
    try:
        resolved = candidate.resolve(strict=True)
        if not resolved.is_file():
            raise NekoRuntimeError(f"package is not a regular file: {candidate}")
        file_size = resolved.stat().st_size
        if file_size > MAX_PACKAGE_BYTES + MAX_MANIFEST_BYTES + _HEADER.size:
            raise NekoRuntimeError("package exceeds the supported size limit")
        with resolved.open("rb") as stream:
            header_bytes = stream.read(_HEADER.size)
            if len(header_bytes) != _HEADER.size:
                raise NekoRuntimeError("truncated NEKO runtime header")
            magic, manifest_length = _HEADER.unpack(header_bytes)
            if magic != MAGIC:
                raise NekoRuntimeError(
                    "this is not a NEKO Runtime package; legacy reaper-neko compose output "
                    "contains raw concatenated bytes and has no component manifest or entrypoint"
                )
            if manifest_length < 2 or manifest_length > MAX_MANIFEST_BYTES:
                raise NekoRuntimeError("NEKO runtime manifest length is outside the supported bounds")
            manifest_bytes = stream.read(manifest_length)
            if len(manifest_bytes) != manifest_length:
                raise NekoRuntimeError("truncated NEKO runtime manifest")
        try:
            manifest_value = json.loads(
                manifest_bytes.decode("utf-8"),
                object_pairs_hook=_unique_object,
                parse_constant=_reject_constant,
            )
        except (UnicodeDecodeError, json.JSONDecodeError, RecursionError) as error:
            raise NekoRuntimeError(f"invalid UTF-8 NEKO runtime manifest: {error}") from error
        payload_offset = _HEADER.size + manifest_length
        manifest = _validate_manifest(manifest_value, file_size - payload_offset)
        return LoadedPackage(resolved, manifest, payload_offset, file_size)
    except (OSError, RuntimeError) as error:
        if isinstance(error, NekoRuntimeError):
            raise
        raise NekoRuntimeError(f"cannot read runtime package {candidate}: {error}") from error


def _hash_component(package: LoadedPackage, component: dict[str, Any]) -> str:
    digest = hashlib.sha256()
    remaining = component["size"]
    try:
        with package.path.open("rb") as stream:
            stream.seek(package.payload_offset + component["offset"])
            while remaining:
                chunk = stream.read(min(CHUNK_SIZE, remaining))
                if not chunk:
                    raise NekoRuntimeError(f"truncated component payload: {component['name']}")
                digest.update(chunk)
                remaining -= len(chunk)
    except OSError as error:
        raise NekoRuntimeError(f"cannot verify component {component['name']}: {error}") from error
    return digest.hexdigest()


def verify_package(path: str | os.PathLike[str]) -> tuple[LoadedPackage, dict[str, Any]]:
    package = load_package(path)
    components = []
    for component in package.components:
        actual = _hash_component(package, component)
        if actual != component["sha256"]:
            raise NekoRuntimeError(f"SHA-256 mismatch for component {component['name']}")
        components.append({
            "id": component["id"],
            "name": component["name"],
            "extension": component["extension"],
            "size": component["size"],
            "sha256": actual,
            "verified": True,
        })
    report = {
        "schema": SCHEMA,
        "package": str(package.path),
        "entrypoint": package.manifest["entrypoint"],
        "components": components,
        "integrity": "verified",
        "authenticity": "unsigned; SHA-256 detects corruption but does not establish publisher identity",
    }
    return package, report


def _extract_components(package: LoadedPackage, directory: Path) -> dict[str, Path]:
    extracted: dict[str, Path] = {}
    for component in package.components:
        destination = directory / component["name"]
        digest = hashlib.sha256()
        remaining = component["size"]
        try:
            with package.path.open("rb") as source, destination.open("xb") as output:
                source.seek(package.payload_offset + component["offset"])
                while remaining:
                    chunk = source.read(min(CHUNK_SIZE, remaining))
                    if not chunk:
                        raise NekoRuntimeError(f"component payload ended early: {component['name']}")
                    output.write(chunk)
                    digest.update(chunk)
                    remaining -= len(chunk)
                output.flush()
                os.fsync(output.fileno())
        except OSError as error:
            raise NekoRuntimeError(f"cannot extract component {component['name']}: {error}") from error
        if digest.hexdigest() != component["sha256"]:
            raise NekoRuntimeError(f"SHA-256 mismatch during extraction: {component['name']}")
        extracted[component["id"]] = destination
    return extracted


def _resolve_executable(command: str) -> str:
    if not isinstance(command, str) or not command.strip():
        raise NekoRuntimeError("runtime command must be non-empty text")
    located = shutil.which(command)
    if located is None:
        candidate = Path(command).expanduser()
        if candidate.is_file():
            located = str(candidate.resolve())
    if located is None:
        raise NekoRuntimeError(f"required runtime is not installed or not executable: {command}")
    return located


def _launch_command(
    entry: Path,
    *,
    runtime: str | None,
    runtime_args: Sequence[str],
    program_args: Sequence[str],
    max_steps: int,
) -> list[str]:
    if runtime is not None:
        return [_resolve_executable(runtime), *runtime_args, str(entry), *program_args]

    extension = entry.suffix.casefold()
    if extension == ".rpr":
        return [
            sys.executable, "-m", "reaper", str(entry),
            "--engine", "vm",
            "--steps", str(max_steps),
            "--program-args-json", json.dumps(list(program_args), ensure_ascii=False),
        ]
    if extension == ".py":
        return [sys.executable, str(entry), *program_args]
    runtime_by_extension = {
        ".js": "node", ".mjs": "node", ".cjs": "node",
        ".sh": "sh", ".bash": "bash", ".ps1": "pwsh",
    }
    command = runtime_by_extension.get(extension)
    if command is None:
        raise NekoRuntimeError(
            f"no default runtime is registered for {extension or 'extensionless files'}; "
            "select an installed interpreter explicitly with --runtime"
        )
    if extension in {".sh", ".bash"} and os.name == "nt":
        raise NekoRuntimeError("POSIX shell scripts require a POSIX host or an explicit compatible runtime")
    if extension == ".ps1" and shutil.which(command) is None and os.name == "nt":
        command = "powershell"
    return [_resolve_executable(command), str(entry), *program_args]


def _child_environment() -> dict[str, str]:
    environment = {key: os.environ[key] for key in _ENVIRONMENT_KEYS if key in os.environ}
    environment["PYTHONUTF8"] = "1"
    environment["PYTHONDONTWRITEBYTECODE"] = "1"
    package_root = str(Path(__file__).resolve().parent.parent)
    existing = environment.get("PYTHONPATH")
    environment["PYTHONPATH"] = os.pathsep.join(
        part for part in (package_root, existing) if part
    )
    return environment


def _posix_resource_limits(timeout_seconds: float, memory_mib: int):
    if os.name != "posix":
        return None

    def apply_limits() -> None:
        import resource
        cpu_seconds = max(1, int(timeout_seconds) + 1)
        if hasattr(resource, "RLIMIT_CPU"):
            resource.setrlimit(resource.RLIMIT_CPU, (cpu_seconds, cpu_seconds + 1))
        if hasattr(resource, "RLIMIT_FSIZE"):
            resource.setrlimit(resource.RLIMIT_FSIZE, (256 * 1024 * 1024, 256 * 1024 * 1024))
        if hasattr(resource, "RLIMIT_NOFILE"):
            resource.setrlimit(resource.RLIMIT_NOFILE, (64, 64))
        if hasattr(resource, "RLIMIT_AS"):
            memory_bytes = memory_mib * 1024 * 1024
            resource.setrlimit(resource.RLIMIT_AS, (memory_bytes, memory_bytes))
    return apply_limits


def _stop_process(process: subprocess.Popen[Any]) -> None:
    if os.name == "posix":
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except OSError:
            pass
        try:
            process.wait(timeout=1.0)
        except subprocess.TimeoutExpired:
            pass
        # Also kill remaining descendants if the group leader exited first.
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except OSError:
            pass
    else:
        try:
            process.terminate()
            process.wait(timeout=1.0)
        except (OSError, subprocess.TimeoutExpired):
            try:
                process.kill()
            except OSError:
                pass
    try:
        process.wait(timeout=2.0)
    except subprocess.TimeoutExpired:
        pass


def run_package(
    path: str | os.PathLike[str],
    *,
    component_id: str | None = None,
    runtime: str | None = None,
    runtime_args: Sequence[str] = (),
    program_args: Sequence[str] = (),
    timeout_seconds: float = 30.0,
    max_steps: int = 1_000_000,
    memory_mib: int = 1024,
    native: bool = False,
) -> int:
    if not isinstance(timeout_seconds, (int, float)) or isinstance(timeout_seconds, bool) or not 0 < timeout_seconds <= MAX_TIMEOUT_SECONDS:
        raise NekoRuntimeError(f"timeout must be greater than 0 and at most {MAX_TIMEOUT_SECONDS} seconds")
    if isinstance(max_steps, bool) or not isinstance(max_steps, int) or max_steps < 1:
        raise NekoRuntimeError("max_steps must be a positive integer")
    if isinstance(memory_mib, bool) or not isinstance(memory_mib, int) or not 64 <= memory_mib <= MAX_MEMORY_MIB:
        raise NekoRuntimeError(f"memory_mib must be between 64 and {MAX_MEMORY_MIB}")
    if any(not isinstance(item, str) for item in (*runtime_args, *program_args)):
        raise NekoRuntimeError("runtime and program arguments must be text values")

    package, _report = verify_package(path)
    selected = component_id or package.manifest["entrypoint"]
    if selected not in {"first", "second"}:
        raise NekoRuntimeError("component must be 'first' or 'second'")

    if native and runtime is not None:
        raise NekoRuntimeError("--native cannot be combined with --runtime")
    with tempfile.TemporaryDirectory(prefix="reaper-neko-") as temporary:
        workspace = Path(temporary)
        extracted = _extract_components(package, workspace)
        entry = extracted[selected]
        if native:
            if os.name != "nt":
                try:
                    entry.chmod(0o700)
                except OSError as error:
                    raise NekoRuntimeError(f"cannot mark native component executable: {error}") from error
            command = [str(entry), *program_args]
        else:
            command = _launch_command(
                entry,
                runtime=runtime,
                runtime_args=runtime_args,
                program_args=program_args,
                max_steps=max_steps,
            )
        options: dict[str, Any] = {
            "args": command,
            "cwd": str(workspace),
            "env": _child_environment(),
            "stdin": subprocess.DEVNULL,
            "shell": False,
            "close_fds": True,
        }
        if os.name == "posix":
            options["start_new_session"] = True
            options["preexec_fn"] = _posix_resource_limits(timeout_seconds, memory_mib)
        elif os.name == "nt":
            options["creationflags"] = getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0)

        print(
            f"NEKO Runtime: launching {selected} component ({entry.name}) "
            f"with {Path(command[0]).name}",
            file=sys.stderr,
        )
        try:
            process = subprocess.Popen(**options)
        except OSError as error:
            raise NekoRuntimeError(f"cannot start runtime {command[0]!r}: {error}") from error
        try:
            return process.wait(timeout=float(timeout_seconds))
        except subprocess.TimeoutExpired:
            _stop_process(process)
            print(
                f"NEKO Runtime: execution exceeded {timeout_seconds:g} seconds and was stopped",
                file=sys.stderr,
            )
            return 124


def runtime_environment() -> dict[str, Any]:
    candidates = {
        "reaper": (sys.executable, "Reaper VM and host CLI"),
        "python": (sys.executable, "Python source"),
        "node": ("node", "JavaScript source"),
        "sh": ("sh", "POSIX shell source"),
        "bash": ("bash", "Bash source"),
        "pwsh": ("pwsh", "PowerShell source"),
    }
    installed = {}
    for name, (command, purpose) in candidates.items():
        installed[name] = {
            "purpose": purpose,
            "available": shutil.which(command) is not None or name in {"reaper", "python"},
            "path": shutil.which(command) or (sys.executable if name in {"reaper", "python"} else None),
        }
    return {
        "runtime": "Reaper NEKO Runtime",
        "schema": SCHEMA,
        "host": {
            "system": platform.system(),
            "release": platform.release(),
            "machine": platform.machine(),
            "python": sys.version.split()[0],
            "python_executable": sys.executable,
        },
        "runtimes": installed,
        "supervision": {
            "shell": False,
            "stdin": "closed",
            "environment": "allowlisted host variables",
            "timeout_max_seconds": MAX_TIMEOUT_SECONDS,
            "posix_resource_limits": os.name == "posix",
            "windows_job_object": False,
            "network_isolation": False,
            "security_boundary": "process supervision, not a security sandbox",
        },
    }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper neko",
        description="Create, inspect and explicitly launch self-describing NEKO runtime packages.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    package = commands.add_parser("package", help="package two files with an integrity manifest and entrypoint")
    package.add_argument("first")
    package.add_argument("second")
    package.add_argument("--output-dir", type=Path)
    package.add_argument("--name", dest="output_name")
    package.add_argument("--entry", choices=("first", "second"), default="first")
    package.add_argument("--max-bytes", type=int, default=DEFAULT_MAX_PACKAGE_BYTES)
    package.add_argument("--overwrite", action="store_true")

    inspect = commands.add_parser("inspect", help="validate and hash-check a runtime package without executing it")
    inspect.add_argument("package", type=Path)

    run = commands.add_parser("run", help="explicitly execute a verified component through an installed runtime")
    run.add_argument("package", type=Path)
    run.add_argument("--component", choices=("first", "second"))
    run.add_argument("--runtime", help="explicit interpreter executable for an otherwise unsupported extension")
    run.add_argument("--native", action="store_true", help="explicitly execute the selected component as a host-native program")
    run.add_argument("--runtime-arg", action="append", default=[], help="argument passed to the selected interpreter; may be repeated")
    run.add_argument("--timeout", type=float, default=30.0)
    run.add_argument("--memory-mib", type=int, default=1024)
    run.add_argument("--steps", type=int, default=1_000_000, help="Reaper VM step limit for .rpr entrypoints")
    run.add_argument("program_args", nargs=argparse.REMAINDER, help="arguments for the launched component; place after --")

    commands.add_parser("env", help="show installed runtimes and host supervision limits")
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(list(argv) if argv is not None else None)
    try:
        if args.command == "package":
            artifact = create_package(
                args.first, args.second, output_dir=args.output_dir,
                output_name=args.output_name, entrypoint=args.entry,
                overwrite=args.overwrite, max_bytes=args.max_bytes,
            )
            print(json.dumps(artifact.report(), ensure_ascii=False, indent=2))
            return 0
        if args.command == "inspect":
            _package, report = verify_package(args.package)
            print(json.dumps(report, ensure_ascii=False, indent=2))
            return 0
        if args.command == "env":
            print(json.dumps(runtime_environment(), ensure_ascii=False, indent=2))
            return 0
        if args.command == "run":
            program_args = list(args.program_args)
            if program_args and program_args[0] == "--":
                program_args.pop(0)
            return run_package(
                args.package, component_id=args.component, runtime=args.runtime,
                runtime_args=args.runtime_arg, program_args=program_args,
                timeout_seconds=args.timeout, max_steps=args.steps, memory_mib=args.memory_mib,
                native=args.native,
            )
    except (NekoRuntimeError, OSError, UnicodeError, ValueError, TypeError, struct.error) as error:
        print(f"reaper neko: {error}", file=sys.stderr)
        return 1
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
