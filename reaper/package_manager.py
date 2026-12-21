"""Offline-first package, lockfile, bundle and cache installer for Reaper v1.

The v1 registry boundary is intentionally local-only: dependencies are resolved
from explicit relative paths, artifacts are content-addressed, and installation
never executes package code or build hooks.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import sys
import tempfile
import zipfile
from dataclasses import dataclass
from typing import Any

MANIFEST_NAME = "reaper.package.json"
LOCK_NAME = "reaper.lock.json"
MANIFEST_SCHEMA = "reaper.package.v1"
LOCK_SCHEMA = "reaper.lock.v1"
BUNDLE_SCHEMA = "reaper.package-bundle.v1"
MAX_FILES = 10_000
MAX_FILE_BYTES = 128 * 1024 * 1024
MAX_TOTAL_BYTES = 512 * 1024 * 1024
MAX_DEPENDENCIES = 2_048
MAX_EDGES = 16_384
MAX_ARCHIVE_BYTES = 1024 * 1024 * 1024
MAX_DEPTH = 64
_NAME = re.compile(r"[a-z][a-z0-9-]{0,127}\Z")
_VERSION_PART = re.compile(r"(?:0|[1-9][0-9]*)\Z")


class PackageError(ValueError):
    """A Reaper package, lock, archive or installation violates its contract."""


@dataclass(frozen=True)
class Project:
    root: Path
    manifest: dict[str, Any]
    manifest_bytes: bytes
    manifest_sha256: str
    files: tuple[tuple[str, bytes, str], ...]
    tree_sha256: str


def _canonical(value: Any) -> bytes:
    try:
        return json.dumps(
            value, ensure_ascii=False, sort_keys=True, separators=(",", ":"),
            allow_nan=False,
        ).encode("utf-8")
    except (TypeError, ValueError, UnicodeError) as error:
        raise PackageError("value is not canonical UTF-8 JSON") from error


def _no_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise PackageError(f"duplicate JSON object key: {key}")
        result[key] = value
    return result


def _load_json(raw: bytes, label: str) -> Any:
    try:
        text = raw.decode("utf-8", errors="strict")
        return json.loads(text, object_pairs_hook=_no_duplicate_keys)
    except (UnicodeError, json.JSONDecodeError) as error:
        raise PackageError(f"{label} must be valid UTF-8 JSON: {error}") from error


def _valid_version(value: Any) -> bool:
    if not isinstance(value, str):
        return False
    parts = value.split(".")
    return len(parts) == 3 and all(_VERSION_PART.fullmatch(part) for part in parts)


def _safe_package_path(value: Any) -> str:
    if not isinstance(value, str) or not value or len(value) > 4096:
        raise PackageError("package file paths must be non-empty strings of at most 4096 characters")
    if value.startswith("/") or "\\" in value or ":" in value or "\x00" in value:
        raise PackageError(f"package path is not a portable relative path: {value!r}")
    if any(ord(char) < 0x21 or ord(char) > 0x7E for char in value):
        raise PackageError(f"package paths must use printable ASCII: {value!r}")
    parts = value.split("/")
    if any(part in ("", ".", "..") for part in parts):
        raise PackageError(f"package path contains an unsafe segment: {value!r}")
    if parts[0] in (".git", ".reaper", "__pycache__"):
        raise PackageError(f"package path uses a reserved directory: {value!r}")
    if value in (MANIFEST_NAME, LOCK_NAME):
        raise PackageError(f"{value} is managed by the package tool")
    return value


def _dependency_path(value: Any) -> str:
    if not isinstance(value, str) or not value or len(value) > 4096:
        raise PackageError("dependency path must be non-empty text")
    if "\\" in value or ":" in value or "\x00" in value or value.startswith("/"):
        raise PackageError(f"dependency path must be relative: {value!r}")
    if any(ord(char) < 0x20 or ord(char) > 0x7E for char in value):
        raise PackageError("dependency paths must use printable ASCII")
    path = PurePosixPath(value)
    if not path.parts or path.as_posix() != value or any(part in ("", ".") for part in path.parts):
        raise PackageError(f"dependency path is not canonical: {value!r}")
    return value


def _normalize_manifest(value: Any) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise PackageError("package manifest must be a JSON object")
    expected = {"schema", "name", "version", "edition", "entry", "files", "dependencies"}
    if set(value) != expected:
        missing = sorted(expected - set(value))
        extra = sorted(set(value) - expected)
        raise PackageError(f"manifest keys differ from v1 contract; missing={missing}, extra={extra}")
    if value["schema"] != MANIFEST_SCHEMA:
        raise PackageError(f"manifest schema must be {MANIFEST_SCHEMA}")
    name = value["name"]
    if not isinstance(name, str) or not _NAME.fullmatch(name):
        raise PackageError("package name must match [a-z][a-z0-9-]{0,127}")
    if not _valid_version(value["version"]):
        raise PackageError("package version must be strict numeric SemVer MAJOR.MINOR.PATCH")
    if value["edition"] != "1.0":
        raise PackageError("only Reaper package edition 1.0 is supported")
    entry = _safe_package_path(value["entry"])
    if not entry.endswith(".rpr"):
        raise PackageError("package entry must be a .rpr source file")
    raw_files = value["files"]
    if not isinstance(raw_files, list) or not 1 <= len(raw_files) <= MAX_FILES:
        raise PackageError(f"files must contain between 1 and {MAX_FILES} paths")
    files = [_safe_package_path(item) for item in raw_files]
    if len(set(path.casefold() for path in files)) != len(files):
        raise PackageError("package file paths must be unique, including case-insensitive collisions")
    if entry not in files:
        raise PackageError("package entry must be included in files")
    dependencies = value["dependencies"]
    if not isinstance(dependencies, dict) or len(dependencies) > MAX_DEPENDENCIES:
        raise PackageError(f"dependencies must be an object with at most {MAX_DEPENDENCIES} entries")
    normalized_dependencies: dict[str, dict[str, str]] = {}
    for dep_name, spec in sorted(dependencies.items()):
        if not isinstance(dep_name, str) or not _NAME.fullmatch(dep_name):
            raise PackageError(f"invalid dependency name: {dep_name!r}")
        if not isinstance(spec, dict) or set(spec) != {"path"}:
            raise PackageError(f"dependency {dep_name} must contain exactly one local path")
        normalized_dependencies[dep_name] = {"path": _dependency_path(spec["path"])}
    return {
        "schema": MANIFEST_SCHEMA,
        "name": name,
        "version": value["version"],
        "edition": "1.0",
        "entry": entry,
        "files": sorted(files),
        "dependencies": normalized_dependencies,
    }


def _resolve_project_file(root: Path, relative: str) -> Path:
    candidate = root.joinpath(*PurePosixPath(relative).parts)
    cursor = root
    for part in PurePosixPath(relative).parts:
        cursor = cursor / part
        if cursor.is_symlink():
            raise PackageError(f"package files may not be symlinks: {relative}")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise PackageError(f"package file does not exist: {relative}") from error
    if not resolved.is_relative_to(root):
        raise PackageError(f"package path escapes its project root: {relative}")
    if not resolved.is_file():
        raise PackageError(f"package path is not a regular file: {relative}")
    return resolved


def _tree_digest(entries: list[tuple[str, str]]) -> str:
    ordered = sorted(entries, key=lambda item: item[0])
    digest = hashlib.sha256()
    digest.update(b"REAPER-PACKAGE-TREE-V1\x00")
    digest.update(len(ordered).to_bytes(8, "big"))
    previous = ""
    for path, hex_digest in ordered:
        if path != MANIFEST_NAME:
            _safe_package_path(path)
        if path <= previous:
            raise PackageError("package tree paths must be unique and strictly sorted")
        previous = path
        try:
            raw_digest = bytes.fromhex(hex_digest)
        except ValueError as error:
            raise PackageError(f"invalid SHA-256 digest for {path}") from error
        if len(raw_digest) != 32 or hex_digest != hex_digest.lower():
            raise PackageError(f"invalid lowercase SHA-256 digest for {path}")
        encoded_path = path.encode("ascii")
        digest.update(len(encoded_path).to_bytes(8, "big"))
        digest.update(encoded_path)
        digest.update(raw_digest)
    return digest.hexdigest()


def inspect_project(path: str | Path) -> Project:
    root_input = Path(path)
    if root_input.is_symlink():
        raise PackageError("package project root may not be a symlink")
    try:
        root = root_input.resolve(strict=True)
    except OSError as error:
        raise PackageError(f"package project directory does not exist: {path}") from error
    if not root.is_dir():
        raise PackageError(f"package project path is not a directory: {path}")
    manifest_path = root / MANIFEST_NAME
    if manifest_path.is_symlink() or not manifest_path.is_file():
        raise PackageError(f"missing regular {MANIFEST_NAME} in {root}")
    try:
        if manifest_path.stat().st_size > 1024 * 1024:
            raise PackageError("package manifest exceeds the 1 MiB limit")
        manifest_value = _load_json(manifest_path.read_bytes(), MANIFEST_NAME)
    except OSError as error:
        raise PackageError(f"cannot read {MANIFEST_NAME}: {error}") from error
    manifest = _normalize_manifest(manifest_value)
    manifest_bytes = _canonical(manifest)
    manifest_digest = hashlib.sha256(manifest_bytes).hexdigest()
    files: list[tuple[str, bytes, str]] = []
    total = 0
    for relative in manifest["files"]:
        file_path = _resolve_project_file(root, relative)
        try:
            size = file_path.stat().st_size
            if size > MAX_FILE_BYTES:
                raise PackageError(f"package file exceeds {MAX_FILE_BYTES} bytes: {relative}")
            raw = file_path.read_bytes()
        except OSError as error:
            raise PackageError(f"cannot read package file {relative}: {error}") from error
        total += len(raw)
        if total > MAX_TOTAL_BYTES:
            raise PackageError(f"package source payload exceeds {MAX_TOTAL_BYTES} bytes")
        files.append((relative, raw, hashlib.sha256(raw).hexdigest()))
    tree_entries = [(MANIFEST_NAME, manifest_digest)]
    tree_entries.extend((relative, file_digest) for relative, _raw, file_digest in files)
    tree_digest = _tree_digest(sorted(tree_entries))
    return Project(root, manifest, manifest_bytes, manifest_digest, tuple(files), tree_digest)


def _resolve_graph(root: Project) -> tuple[dict[str, Any], dict[str, Project]]:
    packages: dict[str, Project] = {}
    edges: set[tuple[str, str, str]] = set()
    visiting = [root.manifest["name"]]

    def visit(parent_name: str, parent_root: Path, dependency_name: str, spec: dict[str, str]) -> None:
        if dependency_name in visiting:
            chain = " -> ".join([*visiting, dependency_name])
            raise PackageError(f"local dependency cycle: {chain}")
        target_text = spec["path"]
        target_path = parent_root
        for part in PurePosixPath(target_text).parts:
            target_path = target_path.parent if part == ".." else target_path / part
            if target_path.is_symlink():
                raise PackageError(f"dependency paths may not cross symlinks: {target_text}")
        try:
            target = target_path.resolve(strict=True)
        except OSError as error:
            raise PackageError(f"dependency {dependency_name} cannot be resolved from {parent_name}: {target_text}") from error
        if not target.is_dir():
            raise PackageError(f"dependency {dependency_name} is not a directory: {target_text}")
        project = inspect_project(target)
        if project.manifest["name"] != dependency_name:
            raise PackageError(
                f"dependency name mismatch: declared {dependency_name}, found {project.manifest['name']}"
            )
        edges.add((parent_name, dependency_name, target_text))
        if len(edges) > MAX_EDGES:
            raise PackageError("dependency graph exceeds the configured edge limit")
        previous = packages.get(dependency_name)
        if previous is not None:
            if (previous.manifest["version"], previous.tree_sha256) != (
                project.manifest["version"], project.tree_sha256
            ):
                raise PackageError(f"dependency graph resolves conflicting copies of {dependency_name}")
            return
        if len(packages) >= MAX_DEPENDENCIES or len(visiting) >= MAX_DEPTH:
            raise PackageError("dependency graph exceeds the configured package or depth limit")
        packages[dependency_name] = project
        visiting.append(dependency_name)
        for child_name, child_spec in project.manifest["dependencies"].items():
            visit(dependency_name, project.root, child_name, child_spec)
        visiting.pop()

    for name, spec in root.manifest["dependencies"].items():
        visit(root.manifest["name"], root.root, name, spec)

    records = []
    for name, project in sorted(packages.items()):
        records.append({
            "name": name,
            "version": project.manifest["version"],
            "manifest_sha256": project.manifest_sha256,
            "tree_sha256": project.tree_sha256,
            "dependencies": sorted(project.manifest["dependencies"]),
        })
    body = {
        "schema": LOCK_SCHEMA,
        "root": {
            "name": root.manifest["name"],
            "version": root.manifest["version"],
            "manifest_sha256": root.manifest_sha256,
            "tree_sha256": root.tree_sha256,
            "dependencies": sorted(root.manifest["dependencies"]),
        },
        "packages": records,
        "edges": [
            {"from": parent, "to": child, "path": source}
            for parent, child, source in sorted(edges)
        ],
    }
    lock = dict(body)
    lock["lock_sha256"] = hashlib.sha256(_canonical(body)).hexdigest()
    return lock, packages


def _read_lock(path: Path) -> dict[str, Any]:
    lock_path = path / LOCK_NAME
    if lock_path.is_symlink() or not lock_path.is_file():
        raise PackageError(f"missing regular {LOCK_NAME}; run reaper-package lock first")
    try:
        lock = _load_json(lock_path.read_bytes(), LOCK_NAME)
    except OSError as error:
        raise PackageError(f"cannot read {LOCK_NAME}: {error}") from error
    if not isinstance(lock, dict) or lock.get("schema") != LOCK_SCHEMA:
        raise PackageError(f"lockfile schema must be {LOCK_SCHEMA}")
    expected = lock.get("lock_sha256")
    body = {key: value for key, value in lock.items() if key != "lock_sha256"}
    actual = hashlib.sha256(_canonical(body)).hexdigest()
    if not isinstance(expected, str) or expected != actual:
        raise PackageError("lockfile integrity digest does not match")
    return lock


def lock_project(path: str | Path) -> dict[str, Any]:
    project = inspect_project(path)
    lock, _packages = _resolve_graph(project)
    lock_path = project.root / LOCK_NAME
    if lock_path.is_symlink():
        raise PackageError("lockfile may not be a symlink")
    payload = _canonical(lock) + b"\n"
    descriptor, temporary_name = tempfile.mkstemp(prefix=".reaper-lock-", dir=project.root)
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, lock_path)
    except OSError as error:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise PackageError(f"cannot atomically write {LOCK_NAME}: {error}") from error
    return lock


def verify_project(path: str | Path) -> tuple[Project, dict[str, Any], dict[str, Project]]:
    project = inspect_project(path)
    stored = _read_lock(project.root)
    expected, packages = _resolve_graph(project)
    if stored != expected:
        raise PackageError("lockfile is stale: package versions, dependency graph or content hashes changed")
    return project, stored, packages


def _bundle_payload(project: Project, lock: dict[str, Any], packages: dict[str, Project]) -> dict[str, bytes]:
    payload: dict[str, bytes] = {
        MANIFEST_NAME: project.manifest_bytes,
        LOCK_NAME: _canonical(lock) + b"\n",
    }
    total_bytes = sum(len(raw) for raw in payload.values())
    for relative, raw, _digest in project.files:
        payload[relative] = raw
        total_bytes += len(raw)
        if len(payload) > MAX_FILES * 2 + 2 or total_bytes > MAX_TOTAL_BYTES:
            raise PackageError("package bundle exceeds the aggregate file or source-size limit")
    for name, dependency in packages.items():
        prefix = f".reaper/packages/{name}/{dependency.manifest['version']}/"
        payload[prefix + MANIFEST_NAME] = dependency.manifest_bytes
        total_bytes += len(dependency.manifest_bytes)
        for relative, raw, _digest in dependency.files:
            payload[prefix + relative] = raw
            total_bytes += len(raw)
            if len(payload) > MAX_FILES * 2 + 2 or total_bytes > MAX_TOTAL_BYTES:
                raise PackageError("package bundle exceeds the aggregate file or source-size limit")
    return payload


def _safe_archive_path(value: Any) -> str:
    if value in (MANIFEST_NAME, LOCK_NAME):
        return str(value)
    if isinstance(value, str) and value.startswith(".reaper/packages/"):
        parts = value.split("/")
        if len(parts) < 4 or parts[0:2] != [".reaper", "packages"]:
            raise PackageError(f"invalid bundled dependency path: {value!r}")
        if not _NAME.fullmatch(parts[2]) or not _valid_version(parts[3]):
            raise PackageError(f"invalid bundled dependency identity: {value!r}")
        if len(parts) == 5 and parts[4] == MANIFEST_NAME:
            return value
        if len(parts) >= 5:
            _safe_package_path("/".join(parts[4:]))
            return value
        raise PackageError(f"invalid bundled dependency path: {value!r}")
    return _safe_package_path(value)


def _zip_info(path: str) -> zipfile.ZipInfo:
    info = zipfile.ZipInfo(path, date_time=(1980, 1, 1, 0, 0, 0))
    info.create_system = 3
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = (stat.S_IFREG | 0o644) << 16
    info.flag_bits = 0x800
    return info


def pack_project(path: str | Path, output: str | Path | None = None) -> dict[str, Any]:
    project, lock, packages = verify_project(path)
    destination = Path(output) if output is not None else (
        project.root / f"{project.manifest['name']}-{project.manifest['version']}.rpk"
    )
    destination.parent.mkdir(parents=True, exist_ok=True)
    payload = _bundle_payload(project, lock, packages)
    descriptor, temporary_name = tempfile.mkstemp(prefix=".reaper-pack-", dir=destination.parent)
    os.close(descriptor)
    try:
        with zipfile.ZipFile(temporary_name, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for relative, raw in sorted(payload.items()):
                archive.writestr(_zip_info(relative), raw, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        result = verify_archive(temporary_name)
        os.replace(temporary_name, destination)
    except Exception:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise
    return {"path": str(destination), "name": project.manifest["name"],
            "version": project.manifest["version"], "tree_sha256": result["tree_sha256"],
            "packages": len(packages), "archive_sha256": _file_sha256(destination)}


def _file_sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _validate_lock_shape(lock: Any) -> dict[str, Any]:
    if not isinstance(lock, dict) or set(lock) != {"schema", "root", "packages", "edges", "lock_sha256"}:
        raise PackageError("package bundle contains an invalid lockfile shape")
    body = {key: value for key, value in lock.items() if key != "lock_sha256"}
    actual = hashlib.sha256(_canonical(body)).hexdigest()
    if lock.get("schema") != LOCK_SCHEMA or lock.get("lock_sha256") != actual:
        raise PackageError("package bundle lockfile integrity check failed")
    root = lock["root"]
    root_keys = {"name", "version", "manifest_sha256", "tree_sha256", "dependencies"}
    if not isinstance(root, dict) or set(root) != root_keys:
        raise PackageError("package bundle lock root record is malformed")
    if not isinstance(root.get("name"), str) or not _NAME.fullmatch(root["name"]) or not _valid_version(root.get("version")):
        raise PackageError("package bundle lock root identity is invalid")
    if not all(isinstance(root.get(key), str) and re.fullmatch(r"[0-9a-f]{64}", root[key])
               for key in ("manifest_sha256", "tree_sha256")):
        raise PackageError("package bundle lock root digest is invalid")
    if not isinstance(root.get("dependencies"), list) or any(not isinstance(dep, str) or not _NAME.fullmatch(dep) for dep in root["dependencies"]) or root["dependencies"] != sorted(set(root["dependencies"])):
        raise PackageError("package bundle lock root dependencies must be unique and sorted")
    packages = lock["packages"]
    edges = lock["edges"]
    package_keys = {"name", "version", "manifest_sha256", "tree_sha256", "dependencies"}
    if not isinstance(packages, list) or len(packages) > MAX_DEPENDENCIES:
        raise PackageError("package bundle dependency table is invalid or oversized")
    names = []
    for item in packages:
        if not isinstance(item, dict) or set(item) != package_keys:
            raise PackageError("package bundle dependency record is malformed")
        if not isinstance(item.get("name"), str) or not _NAME.fullmatch(item["name"]) or not _valid_version(item.get("version")):
            raise PackageError("package bundle dependency identity is invalid")
        if not all(isinstance(item.get(key), str) and re.fullmatch(r"[0-9a-f]{64}", item[key])
                   for key in ("manifest_sha256", "tree_sha256")):
            raise PackageError("package bundle dependency digest is invalid")
        deps = item.get("dependencies")
        if not isinstance(deps, list) or any(not isinstance(dep, str) or not _NAME.fullmatch(dep) for dep in deps) or deps != sorted(set(deps)):
            raise PackageError("package bundle dependency names must be unique, valid and sorted")
        names.append(item["name"])
    if names != sorted(names) or len(set(names)) != len(names):
        raise PackageError("package lock dependency records must be unique and sorted")
    if not isinstance(edges, list) or len(edges) > MAX_EDGES:
        raise PackageError("package bundle dependency edges are invalid or oversized")
    for edge in edges:
        if not isinstance(edge, dict) or set(edge) != {"from", "to", "path"}:
            raise PackageError("package bundle contains a malformed dependency edge")
        if not isinstance(edge["from"], str) or not isinstance(edge["to"], str) or not isinstance(edge["path"], str):
            raise PackageError("package bundle dependency edge values must be text")
        if not _NAME.fullmatch(edge["from"]) or not _NAME.fullmatch(edge["to"]):
            raise PackageError("package bundle dependency edge identity is invalid")
        _dependency_path(edge["path"])
    return lock


def verify_archive(path: str | Path) -> dict[str, Any]:
    archive_path = Path(path)
    try:
        if archive_path.stat().st_size > MAX_ARCHIVE_BYTES:
            raise PackageError("package archive exceeds the compressed size limit")
        with zipfile.ZipFile(archive_path, "r") as archive:
            infos = archive.infolist()
            if len(infos) > MAX_FILES * 2 + 2:
                raise PackageError("package archive contains too many entries")
            payload: dict[str, bytes] = {}
            total = 0
            for info in infos:
                relative = _safe_archive_path(info.filename)
                if info.is_dir() or relative in payload:
                    raise PackageError(f"package archive has a directory entry or duplicate path: {relative}")
                mode = (info.external_attr >> 16) & 0xFFFF
                if info.create_system == 3 and mode and not stat.S_ISREG(mode):
                    raise PackageError(f"package archive contains a non-regular file: {relative}")
                if info.file_size > MAX_FILE_BYTES:
                    raise PackageError(f"package archive entry exceeds the file limit: {relative}")
                total += info.file_size
                if total > MAX_ARCHIVE_BYTES:
                    raise PackageError("package archive exceeds the uncompressed size limit")
                payload[relative] = archive.read(info)
    except (OSError, zipfile.BadZipFile, RuntimeError) as error:
        raise PackageError(f"cannot read package archive: {error}") from error

    if MANIFEST_NAME not in payload or LOCK_NAME not in payload:
        raise PackageError("package bundle must contain its manifest and lockfile")
    manifest = _normalize_manifest(_load_json(payload[MANIFEST_NAME], MANIFEST_NAME))
    if payload[MANIFEST_NAME] != _canonical(manifest):
        raise PackageError("package manifest is not in canonical v1 encoding")
    lock = _validate_lock_shape(_load_json(payload[LOCK_NAME], LOCK_NAME))
    root_record = lock["root"]
    if not isinstance(root_record, dict) or root_record.get("name") != manifest["name"] or root_record.get("version") != manifest["version"]:
        raise PackageError("package lock root identity does not match the manifest")
    expected_paths = {MANIFEST_NAME, LOCK_NAME}
    root_entries = [(MANIFEST_NAME, hashlib.sha256(payload[MANIFEST_NAME]).hexdigest())]
    total_source = 0

    def verify_tree(prefix: str, package_manifest: dict[str, Any], record: dict[str, Any]) -> None:
        nonlocal total_source
        entries = [(MANIFEST_NAME, hashlib.sha256(_canonical(package_manifest)).hexdigest())]
        expected_paths.add(prefix + MANIFEST_NAME)
        for relative in package_manifest["files"]:
            archive_name = prefix + relative
            raw = payload.get(archive_name)
            if raw is None:
                raise PackageError(f"package bundle is missing {archive_name}")
            if len(raw) > MAX_FILE_BYTES:
                raise PackageError(f"package bundle file exceeds the limit: {archive_name}")
            total_source += len(raw)
            if total_source > MAX_TOTAL_BYTES:
                raise PackageError("package bundle source payload exceeds the limit")
            expected_paths.add(archive_name)
            entries.append((relative, hashlib.sha256(raw).hexdigest()))
        if _tree_digest(sorted(entries)) != record.get("tree_sha256"):
            raise PackageError(f"package content hash mismatch: {package_manifest['name']}")

    root_stub = {"tree_sha256": root_record.get("tree_sha256")}
    verify_tree("", manifest, root_stub)
    for relative in manifest["files"]:
        root_entries.append((relative, hashlib.sha256(payload[relative]).hexdigest()))
        expected_paths.add(relative)
    if _tree_digest(sorted(root_entries)) != root_record.get("tree_sha256"):
        raise PackageError("root package content hash mismatch")
    if root_record.get("manifest_sha256") != hashlib.sha256(payload[MANIFEST_NAME]).hexdigest():
        raise PackageError("root package manifest hash mismatch")

    package_records = lock["packages"]
    if not all(isinstance(item, dict) for item in package_records):
        raise PackageError("package lock contains an invalid dependency record")
    names = [item.get("name") for item in package_records]
    if names != sorted(names) or len(set(names)) != len(names):
        raise PackageError("package lock dependency records must be unique and sorted")
    records = {item["name"]: item for item in package_records}
    for name, record in records.items():
        version = record.get("version")
        if not isinstance(name, str) or not _NAME.fullmatch(name) or not _valid_version(version):
            raise PackageError("package lock contains an invalid dependency identity")
        prefix = f".reaper/packages/{name}/{version}/"
        manifest_path = prefix + MANIFEST_NAME
        if manifest_path not in payload:
            raise PackageError(f"package bundle is missing dependency manifest: {name}")
        dependency_manifest = _normalize_manifest(_load_json(payload[manifest_path], manifest_path))
        if payload[manifest_path] != _canonical(dependency_manifest):
            raise PackageError(f"dependency manifest is not in canonical v1 encoding: {name}")
        if dependency_manifest["name"] != name or dependency_manifest["version"] != version:
            raise PackageError(f"dependency identity mismatch: {name}")
        if hashlib.sha256(payload[manifest_path]).hexdigest() != record.get("manifest_sha256"):
            raise PackageError(f"dependency manifest hash mismatch: {name}")
        if sorted(dependency_manifest["dependencies"]) != record.get("dependencies"):
            raise PackageError(f"dependency graph mismatch: {name}")
        verify_tree(prefix, dependency_manifest, record)

    actual_paths = set(payload)
    if actual_paths != expected_paths:
        extra = sorted(actual_paths - expected_paths)
        missing = sorted(expected_paths - actual_paths)
        raise PackageError(f"package archive entry set mismatch; extra={extra}, missing={missing}")
    if payload[LOCK_NAME] != _canonical(lock) + b"\n":
        raise PackageError("package lockfile is not in canonical v1 encoding")
    if sorted(manifest["dependencies"]) != root_record.get("dependencies"):
        raise PackageError("root dependency list differs from the lockfile")
    edge_pairs: set[tuple[str, str, str]] = set()
    for edge in lock["edges"]:
        edge_pairs.add((edge["from"], edge["to"], edge["path"]))
    if len(edge_pairs) != len(lock["edges"]):
        raise PackageError("package lock contains duplicate dependency edges")
    expected_edges: set[tuple[str, str, str]] = set()
    manifests = {manifest["name"]: manifest}
    for name, record in records.items():
        prefix = f".reaper/packages/{name}/{record['version']}/"
        manifests[name] = _normalize_manifest(_load_json(payload[prefix + MANIFEST_NAME], prefix + MANIFEST_NAME))
    for parent, parent_manifest in manifests.items():
        for child, spec in parent_manifest["dependencies"].items():
            expected_edges.add((parent, child, spec["path"]))
    if edge_pairs != expected_edges or len(lock["edges"]) != len(expected_edges):
        raise PackageError("package lock dependency edges do not match packaged manifests")
    if any(child not in records for _parent, child, _path in edge_pairs):
        raise PackageError("package lock references a dependency that is not bundled")
    graph: dict[str, list[str]] = {manifest["name"]: []}
    for name in records:
        graph[name] = []
    for parent, child, _path in edge_pairs:
        graph.setdefault(parent, []).append(child)
    visiting: set[str] = set()
    visited: set[str] = set()
    def visit_package(name: str) -> None:
        if name in visiting:
            raise PackageError(f"package bundle dependency cycle detected at {name}")
        if name in visited:
            return
        visiting.add(name)
        for child in graph.get(name, []):
            visit_package(child)
        visiting.remove(name)
        visited.add(name)
    visit_package(manifest["name"])
    if visited != set(graph):
        raise PackageError("package bundle contains unreachable dependency records")
    return {"manifest": manifest, "lock": lock, "payload": payload,
            "tree_sha256": root_record["tree_sha256"],
            "archive_sha256": _file_sha256(archive_path)}


def _verify_installed_tree(root: Path, verified: dict[str, Any]) -> None:
    vendor_root = root / ".reaper"
    packages_root = vendor_root / "packages"
    if vendor_root.is_symlink() or packages_root.is_symlink():
        raise PackageError("installed dependency directories may not be symlinks")
    project = inspect_project(root)
    if project.tree_sha256 != verified["tree_sha256"]:
        raise PackageError("installed package failed its root content hash")
    stored_lock = _read_lock(root)
    if stored_lock != verified["lock"]:
        raise PackageError("installed package lockfile differs from the verified bundle")
    for record in stored_lock["packages"]:
        dependency_root = packages_root / record["name"] / record["version"]
        if (packages_root / record["name"]).is_symlink() or dependency_root.is_symlink():
            raise PackageError(f"installed dependency path may not be a symlink: {record['name']}")
        dependency = inspect_project(dependency_root)
        if dependency.tree_sha256 != record["tree_sha256"] or dependency.manifest_sha256 != record["manifest_sha256"]:
            raise PackageError(f"installed dependency failed its content hash: {record['name']}")


def install_archive(path: str | Path, cache_dir: str | Path) -> dict[str, Any]:
    verified = verify_archive(path)
    manifest = verified["manifest"]
    cache_root = Path(cache_dir)
    if cache_root.is_symlink():
        raise PackageError("package cache root may not be a symlink")
    cache_root.mkdir(parents=True, exist_ok=True)
    resolved_cache = cache_root.resolve()
    name_directory = resolved_cache / manifest["name"]
    if name_directory.is_symlink():
        raise PackageError("package cache namespace may not be a symlink")
    name_directory.mkdir(exist_ok=True)
    destination_parent = name_directory / manifest["version"]
    if destination_parent.is_symlink():
        raise PackageError("package cache version directory may not be a symlink")
    destination_parent.mkdir(exist_ok=True)
    destination = destination_parent / verified["tree_sha256"]
    if destination.exists():
        if destination.is_symlink() or not destination.is_dir():
            raise PackageError("content-addressed package cache entry is not a regular directory")
        _verify_installed_tree(destination, verified)
        return {"installed": False, "reused": True, "path": str(destination),
                "name": manifest["name"], "version": manifest["version"],
                "tree_sha256": verified["tree_sha256"]}
    temporary = Path(tempfile.mkdtemp(prefix=".reaper-install-", dir=destination_parent))
    try:
        for relative, raw in verified["payload"].items():
            target = temporary.joinpath(*PurePosixPath(relative).parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            with target.open("xb") as stream:
                stream.write(raw)
        os.replace(temporary, destination)
    except Exception:
        shutil.rmtree(temporary, ignore_errors=True)
        raise
    try:
        _verify_installed_tree(destination, verified)
    except (PackageError, OSError):
        shutil.rmtree(destination, ignore_errors=True)
        raise
    return {"installed": True, "reused": False, "path": str(destination),
            "name": manifest["name"], "version": manifest["version"],
            "tree_sha256": verified["tree_sha256"]}


def _print_result(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper-package", description="Validate, lock, package and install Reaper source packages.")
    commands = parser.add_subparsers(dest="command", required=True)
    for command in ("validate", "lock", "verify", "pack"):
        sub = commands.add_parser(command)
        sub.add_argument("path", nargs="?", type=Path, default=Path("."))
        if command == "pack":
            sub.add_argument("-o", "--output", type=Path)
    install = commands.add_parser("install")
    install.add_argument("archive", type=Path)
    install.add_argument("--cache-dir", type=Path, default=Path.home() / ".cache" / "reaper" / "packages")
    args = parser.parse_args(argv)
    try:
        if args.command == "validate":
            project = inspect_project(args.path)
            _print_result({"valid": True, "name": project.manifest["name"],
                           "version": project.manifest["version"], "tree_sha256": project.tree_sha256,
                           "files": len(project.files)})
        elif args.command == "lock":
            lock = lock_project(args.path)
            _print_result({"locked": True, "lock_sha256": lock["lock_sha256"],
                           "packages": len(lock["packages"]), "path": str(args.path / LOCK_NAME)})
        elif args.command == "verify":
            project, lock, packages = verify_project(args.path)
            _print_result({"verified": True, "name": project.manifest["name"],
                           "version": project.manifest["version"], "tree_sha256": project.tree_sha256,
                           "lock_sha256": lock["lock_sha256"], "packages": len(packages)})
        elif args.command == "pack":
            _print_result(pack_project(args.path, args.output))
        else:
            _print_result(install_archive(args.archive, args.cache_dir))
        return 0
    except (PackageError, OSError, zipfile.BadZipFile) as error:
        print(f"reaper-package: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
