"""IVHS-Installer: verified, transactional user-space application installs.

The module is the current Reaper host-I/O compatibility adapter. Reaper owns
catalog, dependency and release policy; the C17 host probe is a separate native
boundary. No downloaded package is ever executed by this module.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from importlib import resources
import os
import platform
import re
import shutil
import stat
import struct
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from dataclasses import asdict, dataclass
from pathlib import Path, PurePosixPath
from typing import Any, BinaryIO

CATALOG_SCHEMA = "ivhs.installer.catalog.v1"
PACKAGE_STATE_SCHEMA = "ivhs.installed-package.v1"
HOST_SCHEMA = "ivhs.host.v1"
MAX_CATALOG_BYTES = 1024 * 1024
MAX_DOWNLOAD_BYTES = 1024 * 1024 * 1024
MAX_UNPACKED_BYTES = 2 * 1024 * 1024 * 1024
MAX_ENTRY_BYTES = 512 * 1024 * 1024
MAX_ARCHIVE_ENTRIES = 100_000
NETWORK_TIMEOUT_SECONDS = 30
CHUNK_BYTES = 1024 * 1024
_ID_RE = re.compile(r"^[a-z][a-z0-9.-]{0,63}$")
_VERSION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9.+_-]{0,127}$")
_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
_REPOSITORY_RE = re.compile(r"^Ivan-VHS/[A-Za-z0-9._-]+$")


class InstallerError(ValueError):
    """A package, host, trust or installation contract was violated."""


@dataclass(frozen=True)
class HostProfile:
    schema: str
    os: str
    arch: str
    target: str
    pointer_bits: int
    endianness: str
    supported: bool
    detection: str = "python-fallback"


@dataclass(frozen=True)
class InstallPlan:
    package_id: str
    name: str
    target: str
    status: str
    reason: str
    version: str = ""
    asset_name: str = ""
    download_url: str = ""
    sha256: str = ""
    archive_format: str = ""
    size_bytes: int = 0
    release_sequence: int = 0
    security_epoch: int = 0
    entrypoint: str = ""
    arguments: tuple[str, ...] = ()

    @property
    def available(self) -> bool:
        return self.status == "available"


def _normalise_os(value: str) -> str:
    raw = value.strip().lower()
    if raw.startswith("win"):
        return "windows"
    if raw in {"darwin", "mac", "macos"}:
        return "macos"
    if raw.startswith("linux") or raw == "android":
        return "linux" if raw != "android" else "android"
    if raw.startswith("freebsd"):
        return "freebsd"
    if raw.startswith("openbsd"):
        return "openbsd"
    if raw.startswith("netbsd"):
        return "netbsd"
    if raw.startswith("dragonfly"):
        return "dragonfly"
    if raw in {"sunos", "solaris"}:
        return "solaris"
    if raw == "haiku":
        return "haiku"
    if raw in {"aix", "os400"}:
        return raw
    return "unknown"


def _normalise_arch(value: str) -> str:
    raw = value.strip().lower().replace("-", "_")
    aliases = {
        "amd64": "x86_64",
        "x64": "x86_64",
        "x86_64": "x86_64",
        "i386": "x86",
        "i486": "x86",
        "i586": "x86",
        "i686": "x86",
        "x86": "x86",
        "arm64": "aarch64",
        "aarch64": "aarch64",
        "armv7l": "armv7",
        "armv7": "armv7",
        "armv6l": "armv6",
        "armv6": "armv6",
        "ppc64le": "ppc64le",
        "powerpc64le": "ppc64le",
        "ppc64": "ppc64",
        "s390x": "s390x",
        "riscv64": "riscv64",
        "riscv32": "riscv32",
        "loongarch64": "loongarch64",
        "e2k": "e2k",
        "wasm32": "wasm32",
        "wasm64": "wasm64",
    }
    return aliases.get(raw, "unknown")


def _python_host_profile() -> HostProfile:
    host_os = _normalise_os(platform.system())
    arch = _normalise_arch(platform.machine())
    target = f"{host_os}-{arch}"
    supported = host_os != "unknown" and arch != "unknown"
    return HostProfile(
        schema=HOST_SCHEMA,
        os=host_os,
        arch=arch,
        target=target,
        pointer_bits=8 * struct.calcsize("P"),
        endianness=sys.byteorder,
        supported=supported,
    )


def detect_host(*, use_native_probe: bool = True) -> HostProfile:
    """Prefer the installed C17 host probe; fall back to the Python host facts."""
    probe = os.environ.get("IVHS_INSTALLER_HOST_PROBE")
    if not probe and use_native_probe:
        probe = shutil.which("ivhs-installer-host")
        if os.name == "nt" and not probe:
            probe = shutil.which("ivhs-installer-host.exe")
        if not probe:
            invoked = Path(sys.argv[0]).expanduser()
            if invoked.exists():
                siblings = (
                    ("ivhs-installer-host.exe", "ivhs-installer-host")
                    if os.name == "nt"
                    else ("ivhs-installer-host",)
                )
                for executable_name in siblings:
                    candidate = invoked.resolve().parent / executable_name
                    if candidate.is_file():
                        probe = str(candidate)
                        break
    if not probe or not use_native_probe:
        return _python_host_profile()

    executable = Path(probe).expanduser()
    if not executable.is_file():
        raise InstallerError("IVHS_INSTALLER_HOST_PROBE points to a missing executable")
    try:
        completed = subprocess.run(
            [str(executable), "--json"],
            check=False,
            capture_output=True,
            text=True,
            timeout=5,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise InstallerError(f"native host probe failed: {error}") from error
    if completed.returncode != 0:
        raise InstallerError("native host probe returned a failure status")
    try:
        data = json.loads(completed.stdout)
    except json.JSONDecodeError as error:
        raise InstallerError("native host probe returned invalid JSON") from error
    required = {"schema", "os", "arch", "target", "pointer_bits", "endianness", "supported"}
    if not isinstance(data, dict) or not required.issubset(data):
        raise InstallerError("native host probe is missing required fields")
    if data["schema"] != HOST_SCHEMA:
        raise InstallerError("native host probe schema is not supported")
    if not all(isinstance(data[key], str) and data[key] for key in ("os", "arch", "target")):
        raise InstallerError("native host probe returned invalid target identifiers")
    if data["target"] != f"{data['os']}-{data['arch']}":
        raise InstallerError("native host probe target does not match its OS and architecture")
    if isinstance(data["pointer_bits"], bool) or data["pointer_bits"] not in {16, 32, 64, 128}:
        raise InstallerError("native host probe returned an invalid pointer width")
    if data["endianness"] not in {"little", "big"} or not isinstance(data["supported"], bool):
        raise InstallerError("native host probe returned invalid machine facts")
    return HostProfile(
        schema=HOST_SCHEMA,
        os=data["os"],
        arch=data["arch"],
        target=data["target"],
        pointer_bits=data["pointer_bits"],
        endianness=data["endianness"],
        supported=data["supported"],
        detection="c17-native",
    )


def load_catalog(path: str | Path | None = None) -> dict[str, Any]:
    try:
        if path is None:
            raw = resources.files("reaper").joinpath("ivhs_installer_catalog.v1.json").read_bytes()
        else:
            raw = Path(path).expanduser().read_bytes()
    except (OSError, ModuleNotFoundError, TypeError) as error:
        raise InstallerError(f"cannot read IVHS catalog: {error}") from error
    if len(raw) > MAX_CATALOG_BYTES:
        raise InstallerError("IVHS catalog exceeds the configured size limit")
    try:
        catalog = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise InstallerError("IVHS catalog is not valid UTF-8 JSON") from error
    validate_catalog(catalog)
    return catalog


def validate_catalog(catalog: Any) -> None:
    if not isinstance(catalog, dict) or catalog.get("schema") != CATALOG_SCHEMA:
        raise InstallerError("catalog schema must be ivhs.installer.catalog.v1")
    allowed_catalog_keys = {"schema", "version", "publisher", "platforms", "projects"}
    if set(catalog) != allowed_catalog_keys:
        raise InstallerError("catalog contains missing or unsupported top-level fields")
    if catalog.get("version") != "1.0.0":
        raise InstallerError("unsupported IVHS catalog version")
    if catalog.get("publisher") != "Ivan-VHS":
        raise InstallerError("catalog publisher is not trusted")
    platforms = catalog.get("platforms")
    if not isinstance(platforms, dict) or len(platforms) > 32:
        raise InstallerError("catalog platforms must be a bounded object")
    for platform_id, adapter in platforms.items():
        if not isinstance(platform_id, str) or not _ID_RE.fullmatch(platform_id):
            raise InstallerError("catalog contains an invalid platform adapter id")
        if not isinstance(adapter, dict):
            raise InstallerError(f"platform adapter {platform_id} must be an object")
        if not isinstance(adapter.get("repository"), str) or not _REPOSITORY_RE.fullmatch(adapter["repository"]):
            raise InstallerError(f"platform adapter {platform_id} has an invalid repository")
        if not isinstance(adapter.get("role"), str) or not adapter["role"].strip() or len(adapter["role"]) > 160:
            raise InstallerError(f"platform adapter {platform_id} has an invalid role")
        if adapter.get("status") not in {"adapter-contract-pending", "implemented", "verified"}:
            raise InstallerError(f"platform adapter {platform_id} has an unsupported status")

    projects = catalog.get("projects")
    if not isinstance(projects, list) or not projects or len(projects) > 256:
        raise InstallerError("catalog projects must contain 1..256 entries")
    seen: set[str] = set()
    allowed_project_keys = {"id", "name", "repository", "release_api", "security_epoch", "dependencies", "artifacts"}
    for index, project in enumerate(projects):
        label = f"projects[{index}]"
        if not isinstance(project, dict) or set(project) != allowed_project_keys:
            raise InstallerError(f"{label} has missing or unsupported fields")
        package_id = project.get("id")
        name = project.get("name")
        repository = project.get("repository")
        if not isinstance(package_id, str) or not _ID_RE.fullmatch(package_id):
            raise InstallerError(f"{label}.id is invalid")
        if package_id in seen:
            raise InstallerError(f"duplicate package id: {package_id}")
        seen.add(package_id)
        if not isinstance(name, str) or not name.strip() or len(name) > 160:
            raise InstallerError(f"{label}.name is invalid")
        if not isinstance(repository, str) or not _REPOSITORY_RE.fullmatch(repository):
            raise InstallerError(f"{label}.repository is invalid")
        expected_api = f"https://api.github.com/repos/{repository}/releases"
        if project.get("release_api") != expected_api:
            raise InstallerError(f"{label}.release_api must match its declared GitHub repository")
        security_epoch = project.get("security_epoch")
        if isinstance(security_epoch, bool) or not isinstance(security_epoch, int) or not 0 <= security_epoch <= 0xFFFFFFFF:
            raise InstallerError(f"{label}.security_epoch must be an unsigned 32-bit integer")
        dependencies = project.get("dependencies")
        if not isinstance(dependencies, list) or len(dependencies) > 64:
            raise InstallerError(f"{label}.dependencies must be a bounded array")
        if any(not isinstance(item, str) or not _ID_RE.fullmatch(item) for item in dependencies):
            raise InstallerError(f"{label}.dependencies contains an invalid package id")
        if len(set(dependencies)) != len(dependencies):
            raise InstallerError(f"{label}.dependencies contains a duplicate")
        artifacts = project.get("artifacts")
        if not isinstance(artifacts, list) or len(artifacts) > 32:
            raise InstallerError(f"{label}.artifacts must be a bounded array")
        artifact_targets: set[str] = set()
        for artifact_index, artifact in enumerate(artifacts):
            artifact_label = f"{label}.artifacts[{artifact_index}]"
            if not isinstance(artifact, dict) or set(artifact) != {"target", "pattern", "format", "entrypoint", "arguments"}:
                raise InstallerError(f"{artifact_label} has missing or unsupported fields")
            target = artifact.get("target")
            pattern = artifact.get("pattern")
            archive_format = artifact.get("format")
            if not isinstance(target, str) or not re.fullmatch(r"[a-z0-9]+-[a-z0-9_]+", target):
                raise InstallerError(f"{artifact_label}.target is invalid")
            if target in artifact_targets:
                raise InstallerError(f"{label} contains duplicate artifact target {target}")
            artifact_targets.add(target)
            if not isinstance(pattern, str) or not pattern or len(pattern) > 256:
                raise InstallerError(f"{artifact_label}.pattern is invalid")
            try:
                re.compile(pattern)
            except re.error as error:
                raise InstallerError(f"{artifact_label}.pattern is not a valid regular expression") from error
            if archive_format not in {"zip", "tar.gz", "tar.xz", "tar.bz2"}:
                raise InstallerError(f"{artifact_label}.format is unsupported")
            entrypoint = artifact.get("entrypoint")
            if not isinstance(entrypoint, str) or len(entrypoint) > 512:
                raise InstallerError(f"{artifact_label}.entrypoint is invalid")
            _safe_relative_path(entrypoint)
            arguments = artifact.get("arguments")
            if not isinstance(arguments, list) or len(arguments) > 32:
                raise InstallerError(f"{artifact_label}.arguments must be a bounded array")
            if any(not isinstance(argument, str) or not argument or len(argument) > 512 for argument in arguments):
                raise InstallerError(f"{artifact_label}.arguments contains an invalid value")
    dependency_graph = {item["id"]: item["dependencies"] for item in projects}
    _dependency_order(dependency_graph, [item["id"] for item in projects])

def _dependency_order(graph: dict[str, list[str]], selected: list[str]) -> list[str]:
    if len(set(selected)) != len(selected):
        raise InstallerError("package selection contains duplicates")

    closure: set[str] = set()
    pending_ids = list(selected)
    while pending_ids:
        package_id = pending_ids.pop()
        if package_id not in graph:
            raise InstallerError(f"unknown package: {package_id}")
        if package_id in closure:
            continue
        closure.add(package_id)
        dependencies = graph[package_id]
        if not isinstance(dependencies, list):
            raise InstallerError(f"{package_id} has an invalid dependency declaration")
        for dependency in dependencies:
            if not isinstance(dependency, str) or dependency not in graph:
                raise InstallerError(f"{package_id} depends on unknown package: {dependency}")
            pending_ids.append(dependency)

    remaining = {package_id: set(graph[package_id]) for package_id in closure}
    order: list[str] = []
    while remaining:
        ready = sorted(package_id for package_id, dependencies in remaining.items() if not dependencies)
        if not ready:
            raise InstallerError(f"package dependency cycle: {', '.join(sorted(remaining))}")
        for package_id in ready:
            order.append(package_id)
            del remaining[package_id]
        for dependencies in remaining.values():
            dependencies.difference_update(ready)
    return order


def dependency_order(catalog: dict[str, Any], selected_ids: list[str] | None = None) -> list[dict[str, Any]]:
    validate_catalog(catalog)
    projects = {item["id"]: item for item in catalog["projects"]}
    selection = selected_ids if selected_ids is not None else list(projects)
    ids = _dependency_order(
        {key: value.get("dependencies", []) for key, value in projects.items()},
        selection,
    )
    return [projects[package_id] for package_id in ids]


def _fetch_releases(project: dict[str, Any]) -> list[dict[str, Any]]:
    request = urllib.request.Request(
        project["release_api"] + "?per_page=20",
        headers={
            "Accept": "application/vnd.github+json",
            "User-Agent": "IVHS-Installer/1.0",
            "X-GitHub-Api-Version": "2022-11-28",
        },
    )
    try:
        with urllib.request.urlopen(request, timeout=NETWORK_TIMEOUT_SECONDS) as response:
            data = json.loads(response.read(MAX_CATALOG_BYTES + 1).decode("utf-8"))
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return []
        raise InstallerError(f"GitHub Releases request failed with HTTP {error.code}") from error
    except (OSError, TimeoutError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise InstallerError(f"cannot read GitHub Releases metadata: {error}") from error
    if not isinstance(data, list):
        raise InstallerError("GitHub Releases returned an unexpected response")
    return data


def _safe_version(value: Any) -> str:
    if not isinstance(value, str) or not _VERSION_RE.fullmatch(value) or value in {".", ".."}:
        raise InstallerError("release tag is not a safe package version identifier")
    return value


def _normalise_sha256(value: Any) -> str:
    if not isinstance(value, str):
        return ""
    digest = value.removeprefix("sha256:").lower()
    return digest if _SHA256_RE.fullmatch(digest) else ""


def _unavailable(project: dict[str, Any], target: str, reason: str) -> InstallPlan:
    return InstallPlan(
        package_id=project["id"],
        name=project["name"],
        target=target,
        status="unavailable",
        reason=reason,
    )


def resolve_release(
    project: dict[str, Any],
    target: str,
    *,
    include_prerelease: bool = False,
    releases: list[dict[str, Any]] | None = None,
) -> InstallPlan:
    selectors = [item for item in project.get("artifacts", []) if item["target"] == target]
    if not selectors:
        return _unavailable(project, target, "target-not-packaged")

    release_rows = _fetch_releases(project) if releases is None else releases
    if not isinstance(release_rows, list):
        raise InstallerError("release metadata must be an array")
    eligible = [
        row for row in release_rows
        if isinstance(row, dict)
        and row.get("draft") is not True
        and (include_prerelease or row.get("prerelease") is not True)
    ]
    if not eligible:
        reason = "no-release" if not release_rows else "no-stable-release"
        return _unavailable(project, target, reason)

    release = eligible[0]
    version = _safe_version(release.get("tag_name"))
    assets = release.get("assets", [])
    if not isinstance(assets, list):
        raise InstallerError("release assets must be an array")

    for selector in selectors:
        pattern = re.compile(selector["pattern"])
        for asset in assets:
            if not isinstance(asset, dict):
                continue
            asset_name = asset.get("name")
            if not isinstance(asset_name, str) or not pattern.fullmatch(asset_name):
                continue
            digest = _normalise_sha256(asset.get("digest"))
            if not digest:
                return _unavailable(project, target, "sha256-digest-unavailable")
            url = asset.get("browser_download_url")
            expected_prefix = (
                f"https://github.com/{project['repository']}/releases/download/"
            )
            if not isinstance(url, str) or not url.startswith(expected_prefix):
                return _unavailable(project, target, "asset-url-outside-trusted-release")
            parsed = urllib.parse.urlsplit(url)
            if parsed.scheme != "https" or parsed.hostname != "github.com" or parsed.username or parsed.password:
                return _unavailable(project, target, "asset-url-outside-trusted-release")
            size = asset.get("size", 0)
            if isinstance(size, bool) or not isinstance(size, int) or size < 0 or size > MAX_DOWNLOAD_BYTES:
                return _unavailable(project, target, "asset-size-invalid")
            sequence = release.get("id")
            if isinstance(sequence, bool) or not isinstance(sequence, int) or sequence <= 0:
                return _unavailable(project, target, "release-sequence-unavailable")
            entrypoint = selector.get("entrypoint")
            if not isinstance(entrypoint, str) or not entrypoint.strip():
                return _unavailable(project, target, "entrypoint-not-declared")
            try:
                entrypoint = _safe_relative_path(entrypoint)
            except InstallerError:
                return _unavailable(project, target, "entrypoint-invalid")
            arguments = selector.get("arguments", [])
            if not isinstance(arguments, list) or len(arguments) > 32 or any(
                not isinstance(argument, str) or not argument or len(argument) > 512
                or any(ord(char) < 32 for char in argument)
                for argument in arguments
            ):
                return _unavailable(project, target, "launch-arguments-invalid")
            security_epoch = project.get("security_epoch", 1)
            if isinstance(security_epoch, bool) or not isinstance(security_epoch, int) or not 0 <= security_epoch <= 0xFFFFFFFF:
                return _unavailable(project, target, "security-epoch-invalid")
            return InstallPlan(
                package_id=project["id"],
                name=project["name"],
                target=target,
                status="available",
                reason="verified-release-asset",
                version=version,
                asset_name=asset_name,
                download_url=url,
                sha256=digest,
                archive_format=selector["format"],
                size_bytes=size,
                release_sequence=sequence,
                security_epoch=security_epoch,
                entrypoint=entrypoint,
                arguments=tuple(arguments),
            )
    return _unavailable(project, target, "no-compatible-asset-in-release")


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(CHUNK_BYTES), b""):
            digest.update(block)
    return digest.hexdigest()


def _validate_download_url(url: str, repository: str) -> None:
    parsed = urllib.parse.urlsplit(url)
    prefix = f"/{repository}/releases/download/"
    if (
        parsed.scheme != "https"
        or parsed.hostname != "github.com"
        or parsed.username
        or parsed.password
        or not parsed.path.startswith(prefix)
    ):
        raise InstallerError("download URL is not an HTTPS asset from the declared GitHub release")


def _download_asset(url: str, repository: str, destination: Path, expected_size: int) -> int:
    _validate_download_url(url, repository)
    request = urllib.request.Request(
        url,
        headers={"User-Agent": "IVHS-Installer/1.0", "Accept": "application/octet-stream"},
    )
    downloaded = 0
    try:
        with urllib.request.urlopen(request, timeout=NETWORK_TIMEOUT_SECONDS) as response:
            final_url = urllib.parse.urlsplit(response.geturl())
            allowed_redirect_host = (
                final_url.hostname == "github.com"
                or final_url.hostname == "release-assets.githubusercontent.com"
                or (final_url.hostname or "").endswith(".githubusercontent.com")
            )
            if final_url.scheme != "https" or not allowed_redirect_host:
                raise InstallerError("GitHub release redirected outside the trusted download hosts")
            with destination.open("xb") as output:
                while True:
                    block = response.read(CHUNK_BYTES)
                    if not block:
                        break
                    downloaded += len(block)
                    if downloaded > MAX_DOWNLOAD_BYTES:
                        raise InstallerError("download exceeds the configured 1 GiB limit")
                    if expected_size and downloaded > expected_size:
                        raise InstallerError("download exceeded the size reported by GitHub")
                    output.write(block)
    except InstallerError:
        raise
    except (OSError, TimeoutError, urllib.error.URLError) as error:
        raise InstallerError(f"package download failed: {error}") from error
    if expected_size and downloaded != expected_size:
        raise InstallerError("download size does not match GitHub release metadata")
    if downloaded == 0:
        raise InstallerError("downloaded package is empty")
    return downloaded


def _safe_archive_parts(name: str) -> tuple[str, ...]:
    if not isinstance(name, str) or not name or "\x00" in name or "\\" in name:
        raise InstallerError("archive entry has an invalid path")
    if name.startswith("/") or name.startswith("//") or re.match(r"^[A-Za-z]:", name):
        raise InstallerError("archive entry uses an absolute path")
    cleaned = name[:-1] if name.endswith("/") else name
    parts = tuple(cleaned.split("/"))
    if not parts or any(part in {"", ".", ".."} for part in parts):
        raise InstallerError("archive entry contains an unsafe path component")
    if PurePosixPath(cleaned).is_absolute():
        raise InstallerError("archive entry uses an absolute path")
    return parts


def _archive_destination(root: Path, parts: tuple[str, ...]) -> Path:
    destination = root.joinpath(*parts)
    try:
        resolved_parent = destination.parent.resolve()
        resolved_root = root.resolve()
        resolved_parent.relative_to(resolved_root)
    except (OSError, ValueError) as error:
        raise InstallerError("archive entry escapes the staging directory") from error
    return destination


def _copy_member(stream: BinaryIO, destination: Path, expected_size: int) -> None:
    if expected_size < 0 or expected_size > MAX_ENTRY_BYTES:
        raise InstallerError("archive entry exceeds the per-file size limit")
    destination.parent.mkdir(parents=True, exist_ok=True)
    copied = 0
    try:
        with destination.open("xb") as output:
            while True:
                block = stream.read(CHUNK_BYTES)
                if not block:
                    break
                copied += len(block)
                if copied > expected_size or copied > MAX_ENTRY_BYTES:
                    raise InstallerError("archive entry expanded beyond its declared size")
                output.write(block)
    except OSError as error:
        raise InstallerError(f"cannot write archive entry: {error}") from error
    if copied != expected_size:
        raise InstallerError("archive entry size does not match its declared size")


def extract_archive(archive_path: str | Path, destination: str | Path, archive_format: str) -> int:
    """Extract regular files/directories only, with strict path and size bounds."""
    archive = Path(archive_path)
    root = Path(destination)
    if archive.is_symlink() or not archive.is_file():
        raise InstallerError("archive must be a regular local file")
    if archive.stat().st_size > MAX_DOWNLOAD_BYTES:
        raise InstallerError("archive exceeds the configured download size limit")
    root.mkdir(parents=True, exist_ok=False)
    entries = 0
    total_bytes = 0
    written_files = 0
    seen: set[str] = set()

    def register(name: str, is_directory: bool, size: int) -> tuple[Path, tuple[str, ...]]:
        nonlocal entries, total_bytes
        entries += 1
        if entries > MAX_ARCHIVE_ENTRIES:
            raise InstallerError("archive contains too many entries")
        parts = _safe_archive_parts(name)
        key = "/".join(parts)
        if key in seen:
            raise InstallerError(f"archive contains duplicate entry: {key}")
        seen.add(key)
        if key == ".ivhs-package.json":
            raise InstallerError("archive contains a reserved IVHS metadata path")
        if not is_directory:
            if size < 0 or size > MAX_ENTRY_BYTES:
                raise InstallerError("archive entry exceeds the per-file size limit")
            total_bytes += size
            if total_bytes > MAX_UNPACKED_BYTES:
                raise InstallerError("archive exceeds the total unpacked size limit")
        return _archive_destination(root, parts), parts

    if archive_format == "zip":
        try:
            with zipfile.ZipFile(archive, "r") as package:
                infos = package.infolist()
                if len(infos) > MAX_ARCHIVE_ENTRIES:
                    raise InstallerError("archive contains too many entries")
                for info in infos:
                    is_directory = info.is_dir()
                    mode = (info.external_attr >> 16) & 0xFFFF
                    file_type = stat.S_IFMT(mode)
                    if file_type not in {0, stat.S_IFREG, stat.S_IFDIR}:
                        raise InstallerError("ZIP archive contains a link or special file")
                    if info.file_size > MAX_ENTRY_BYTES:
                        raise InstallerError("ZIP entry exceeds the per-file size limit")
                    if info.file_size and (info.compress_size == 0 or info.file_size > max(info.compress_size, 1) * 1000):
                        raise InstallerError("ZIP entry exceeds the compression-ratio limit")
                    target, parts = register(info.filename, is_directory, info.file_size)
                    if is_directory:
                        target.mkdir(parents=True, exist_ok=True)
                        continue
                    with package.open(info, "r") as source:
                        _copy_member(source, target, info.file_size)
                    if file_type == stat.S_IFREG:
                        permissions = mode & 0o777
                        if permissions:
                            target.chmod(permissions & 0o755)
                    written_files += 1
        except zipfile.BadZipFile as error:
            raise InstallerError("package is not a valid ZIP archive") from error
    elif archive_format in {"tar.gz", "tar.xz", "tar.bz2"}:
        try:
            with tarfile.open(archive, mode="r:*") as package:
                members = package.getmembers()
                if len(members) > MAX_ARCHIVE_ENTRIES:
                    raise InstallerError("archive contains too many entries")
                for member in members:
                    if not (member.isdir() or member.isfile()):
                        raise InstallerError("TAR archive contains a link or special file")
                    target, parts = register(member.name, member.isdir(), member.size)
                    if member.isdir():
                        target.mkdir(parents=True, exist_ok=True)
                        continue
                    source = package.extractfile(member)
                    if source is None:
                        raise InstallerError("TAR archive contains an unreadable file entry")
                    with source:
                        _copy_member(source, target, member.size)
                    permissions = member.mode & 0o777
                    if permissions:
                        target.chmod(permissions & 0o755)
                    written_files += 1
        except tarfile.TarError as error:
            raise InstallerError("package is not a valid TAR archive") from error
    else:
        raise InstallerError(f"unsupported archive format: {archive_format}")

    if written_files == 0:
        raise InstallerError("package archive contains no regular files")
    return written_files


def _prepare_install_root(value: str | Path | None) -> Path:
    if value is None:
        root = default_install_root()
    else:
        root = Path(value).expanduser()
    try:
        root.mkdir(parents=True, exist_ok=True)
        resolved = root.resolve(strict=True)
        (resolved / ".ivhs" / "installed").mkdir(parents=True, exist_ok=True)
        (resolved / ".staging").mkdir(parents=True, exist_ok=True)
        (resolved / "apps").mkdir(parents=True, exist_ok=True)
    except OSError as error:
        raise InstallerError(f"cannot prepare installation root: {error}") from error
    return resolved


def default_install_root() -> Path:
    host_os = _normalise_os(platform.system())
    if host_os == "windows":
        base = os.environ.get("LOCALAPPDATA") or str(Path.home() / "AppData" / "Local")
        return Path(base) / "IVHS"
    if host_os == "macos":
        return Path.home() / "Library" / "Application Support" / "IVHS"
    xdg = os.environ.get("XDG_DATA_HOME")
    if xdg and Path(xdg).is_absolute():
        return Path(xdg) / "ivhs"
    return Path.home() / ".local" / "share" / "ivhs"


def _read_state(root: Path, package_id: str) -> dict[str, Any]:
    state_path = root / ".ivhs" / "installed" / f"{package_id}.json"
    if not state_path.exists():
        return {
            "schema": PACKAGE_STATE_SCHEMA,
            "package_id": package_id,
            "current": "",
            "history": [],
            "versions": [],
        }
    try:
        state = json.loads(state_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise InstallerError(f"installed state for {package_id} is unreadable") from error
    if (
        not isinstance(state, dict)
        or state.get("schema") != PACKAGE_STATE_SCHEMA
        or state.get("package_id") != package_id
        or not isinstance(state.get("history"), list)
        or not isinstance(state.get("versions"), list)
    ):
        raise InstallerError(f"installed state for {package_id} has an unsupported format")
    return state


def _atomic_json(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.{os.getpid()}.{time.time_ns()}.tmp")
    payload = json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2).encode("utf-8") + b"\n"
    try:
        with temporary.open("xb") as stream:
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    except OSError as error:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass
        raise InstallerError(f"cannot commit installation state: {error}") from error


def _acquire_lock(root: Path, package_id: str) -> Path:
    lock_dir = root / ".ivhs" / "locks"
    lock_dir.mkdir(parents=True, exist_ok=True)
    lock_path = lock_dir / f"{package_id}.lock"
    try:
        descriptor = os.open(lock_path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as stream:
            stream.write(f"pid={os.getpid()}\n")
    except FileExistsError as error:
        raise InstallerError(f"another install or rollback is active for {package_id}") from error
    except OSError as error:
        raise InstallerError(f"cannot acquire package lock for {package_id}: {error}") from error
    return lock_path


def install_verified_archive(
    project: dict[str, Any],
    archive_path: str | Path,
    *,
    root: str | Path | None,
    target: str,
    version: str,
    expected_sha256: str,
    archive_format: str,
) -> dict[str, Any]:
    """Verify and install a local archive; useful for trusted offline mirrors too."""
    package_id = project.get("id")
    if not isinstance(package_id, str) or not _ID_RE.fullmatch(package_id):
        raise InstallerError("package id is invalid")
    version = _safe_version(version)
    if not re.fullmatch(r"[a-z0-9]+-[a-z0-9_]+", target):
        raise InstallerError("target identifier is invalid")
    expected_digest = _normalise_sha256(expected_sha256)
    if not expected_digest:
        raise InstallerError("a valid SHA-256 digest is required before installation")
    source_archive = Path(archive_path).expanduser()
    if source_archive.is_symlink() or not source_archive.is_file():
        raise InstallerError("package archive must be a regular local file")
    actual_digest = _sha256_file(source_archive)
    if actual_digest != expected_digest:
        raise InstallerError("package SHA-256 digest does not match trusted release metadata")

    install_root = _prepare_install_root(root)
    lock_path = _acquire_lock(install_root, package_id)
    stage_path: Path | None = None
    final_path = install_root / "apps" / package_id / "versions" / version
    committed = False
    try:
        state = _read_state(install_root, package_id)
        if final_path.exists():
            raise InstallerError(f"{package_id} version {version} is already installed")
        stage_path = Path(tempfile.mkdtemp(prefix=f"{package_id}-", dir=install_root / ".staging"))
        payload_path = stage_path / "payload"
        files_written = extract_archive(source_archive, payload_path, archive_format)
        marker = {
            "schema": "ivhs.package-install.v1",
            "package_id": package_id,
            "name": str(project.get("name", package_id)),
            "version": version,
            "target": target,
            "sha256": actual_digest,
            "archive_format": archive_format,
            "files": files_written,
        }
        _atomic_json(payload_path / ".ivhs-package.json", marker)
        final_path.parent.mkdir(parents=True, exist_ok=True)
        os.replace(payload_path, final_path)
        previous = state.get("current", "")
        versions = list(state.get("versions", []))
        if version not in versions:
            versions.append(version)
        history = list(state.get("history", []))
        if previous and previous != version:
            history.append(previous)
        state.update({
            "current": version,
            "history": history,
            "versions": versions,
            "updated_at": int(time.time()),
            "target": target,
        })
        _atomic_json(install_root / ".ivhs" / "installed" / f"{package_id}.json", state)
        committed = True
        return {
            "package_id": package_id,
            "name": marker["name"],
            "version": version,
            "target": target,
            "install_path": str(final_path),
            "sha256": actual_digest,
            "files": files_written,
            "status": "installed",
        }
    except OSError as error:
        raise InstallerError(f"installation transaction failed: {error}") from error
    finally:
        if stage_path is not None:
            shutil.rmtree(stage_path, ignore_errors=True)
        if not committed and final_path.exists():
            shutil.rmtree(final_path, ignore_errors=True)
        try:
            lock_path.unlink(missing_ok=True)
        except OSError:
            pass


def build_dak_install_request(project: dict[str, Any], plan: InstallPlan) -> dict[str, Any]:
    if not plan.available:
        raise InstallerError("cannot create a DAK request for an unavailable release")
    return {
        "schema": "dak.ivhs.app-install-request.v1",
        "package_id": plan.package_id,
        "name": plan.name,
        "version": plan.version,
        "repository": project["repository"],
        "target": plan.target,
        "sha256": plan.sha256,
        "release_sequence": plan.release_sequence,
        "security_epoch": plan.security_epoch,
        "archive_format": plan.archive_format,
        "entrypoint": plan.entrypoint,
        "arguments": list(plan.arguments),
    }


def install_with_dak(
    project: dict[str, Any],
    plan: InstallPlan,
    *,
    root: str | Path | None,
) -> dict[str, Any]:
    if not plan.available:
        raise InstallerError(f"{plan.name} is unavailable for {plan.target}: {plan.reason}")
    command = shutil.which("dak-app")
    if not command and os.name == "nt":
        command = shutil.which("dak-app.exe")
    if not command:
        raise InstallerError(
            "DAK application broker is not installed; install the DAK host tools "
            "and build dak_app_install_policy before installing applications"
        )
    with tempfile.TemporaryDirectory(prefix="ivhs-dak-install-") as temporary:
        stage = Path(temporary)
        archive_path = stage / plan.asset_name
        request_path = stage / "dak-install-request.json"
        _download_asset(
            plan.download_url,
            project["repository"],
            archive_path,
            plan.size_bytes,
        )
        request = build_dak_install_request(project, plan)
        request_path.write_text(
            json.dumps(request, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
            encoding="utf-8",
        )
        args = [command, "install", "--request", str(request_path), "--archive", str(archive_path)]
        if root is not None:
            args.extend(["--root", str(Path(root).expanduser())])
        try:
            completed = subprocess.run(args, check=False, timeout=15 * 60)
        except (OSError, subprocess.TimeoutExpired) as error:
            raise InstallerError(f"DAK host installation broker could not complete: {error}") from error
        if completed.returncode != 0:
            raise InstallerError(
                f"DAK refused or failed to install {plan.package_id}@{plan.version} "
                f"(exit {completed.returncode}); see DAK broker diagnostics"
            )
    return {
        "status": "installed",
        "backend": "dak",
        "package_id": plan.package_id,
        "name": plan.name,
        "version": plan.version,
        "target": plan.target,
        "sha256": plan.sha256,
        "provenance": "github-attestation-required-by-dak",
    }


def install_from_plan(
    project: dict[str, Any],
    plan: InstallPlan,
    *,
    root: str | Path | None,
    backend: str = "dak",
) -> dict[str, Any]:
    if backend == "dak":
        return install_with_dak(project, plan, root=root)
    if backend != "portable":
        raise InstallerError(f"unsupported install backend: {backend}")
    if not plan.available:
        raise InstallerError(f"{plan.name} is unavailable for {plan.target}: {plan.reason}")
    install_root = _prepare_install_root(root)
    stage = Path(tempfile.mkdtemp(prefix=f"{plan.package_id}-download-", dir=install_root / ".staging"))
    archive_path = stage / "package.archive"
    try:
        _download_asset(plan.download_url, project["repository"], archive_path, plan.size_bytes)
        return install_verified_archive(
            project, archive_path, root=install_root, target=plan.target, version=plan.version,
            expected_sha256=plan.sha256, archive_format=plan.archive_format,
        )
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def list_installed(root: str | Path | None = None) -> list[dict[str, Any]]:
    install_root = _prepare_install_root(root)
    state_dir = install_root / ".ivhs" / "installed"
    result: list[dict[str, Any]] = []
    for state_path in sorted(state_dir.glob("*.json")):
        package_id = state_path.stem
        state = _read_state(install_root, package_id)
        current = state.get("current", "")
        version_path = install_root / "apps" / package_id / "versions" / current
        result.append({
            "package_id": package_id,
            "current": current,
            "history": list(state.get("history", [])),
            "installed": version_path.is_dir(),
            "install_path": str(version_path) if current else "",
            "target": state.get("target", ""),
        })
    return result


def rollback_package(package_id: str, root: str | Path | None = None) -> dict[str, Any]:
    if not _ID_RE.fullmatch(package_id):
        raise InstallerError("package id is invalid")
    install_root = _prepare_install_root(root)
    lock_path = _acquire_lock(install_root, package_id)
    try:
        state = _read_state(install_root, package_id)
        history = list(state.get("history", []))
        if not history:
            raise InstallerError(f"{package_id} has no previous version to restore")
        previous = _safe_version(history[-1])
        current = state.get("current", "")
        previous_path = install_root / "apps" / package_id / "versions" / previous
        marker_path = previous_path / ".ivhs-package.json"
        if not previous_path.is_dir() or not marker_path.is_file():
            raise InstallerError(f"previous package version {previous} is missing or incomplete")
        marker = json.loads(marker_path.read_text(encoding="utf-8"))
        if marker.get("package_id") != package_id or marker.get("version") != previous:
            raise InstallerError("previous package metadata does not match the requested rollback")
        history.pop()
        if current:
            history.append(current)
        state.update({"current": previous, "history": history, "updated_at": int(time.time())})
        _atomic_json(install_root / ".ivhs" / "installed" / f"{package_id}.json", state)
        return {
            "package_id": package_id,
            "previous": current,
            "current": previous,
            "install_path": str(previous_path),
            "status": "rolled-back",
        }
    except (OSError, json.JSONDecodeError) as error:
        raise InstallerError(f"rollback transaction failed: {error}") from error
    finally:
        try:
            lock_path.unlink(missing_ok=True)
        except OSError:
            pass


def _selected_projects(catalog: dict[str, Any], package_id: str | None, select_all: bool) -> list[dict[str, Any]]:
    projects = {item["id"]: item for item in catalog["projects"]}
    if select_all == (package_id is not None):
        raise InstallerError("choose exactly one of --app PACKAGE_ID or --all")
    selected = list(projects) if select_all else [package_id or ""]
    return dependency_order(catalog, selected)


def _emit(value: Any, as_json: bool) -> None:
    if as_json:
        print(json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2))
    else:
        if isinstance(value, list):
            for item in value:
                if isinstance(item, dict):
                    print(" | ".join(f"{key}={item[key]}" for key in item))
                else:
                    print(item)
        elif isinstance(value, dict):
            for key, item in value.items():
                print(f"{key}: {item}")
        else:
            print(value)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="ivhs-installer",
        description="Discover, verify and install first-party IVHS application releases.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    host = commands.add_parser("host", help="show the current OS and architecture")
    host.add_argument("--json", action="store_true")

    catalog = commands.add_parser("catalog", help="list first-party application packages")
    catalog.add_argument("--json", action="store_true")

    plan = commands.add_parser("plan", help="check compatible release artifacts without installing")
    selection = plan.add_mutually_exclusive_group(required=True)
    selection.add_argument("--app", help="one package id")
    selection.add_argument("--all", action="store_true", help="all catalog packages")
    plan.add_argument("--target", help="override host target for inspection only")
    plan.add_argument("--prerelease", action="store_true", help="include preview releases")
    plan.add_argument("--json", action="store_true")

    install = commands.add_parser("install", help="download, verify and install packages")
    selection = install.add_mutually_exclusive_group(required=True)
    selection.add_argument("--app", help="one package id")
    selection.add_argument("--all", action="store_true", help="all catalog packages")
    install.add_argument("--root", help="user-space installation root")
    install.add_argument("--prerelease", action="store_true", help="include preview releases")
    install.add_argument("--backend", choices=("dak", "portable"), default="dak", help="use the DAK host broker (default) or the development-only Reaper file store")
    install.add_argument("--json", action="store_true")

    installed = commands.add_parser("list", help="list installed packages and active versions")
    installed.add_argument("--root", help="user-space installation root")
    installed.add_argument("--json", action="store_true")

    rollback = commands.add_parser("rollback", help="switch to the previous installed version")
    rollback.add_argument("app", help="package id")
    rollback.add_argument("--root", help="user-space installation root")
    rollback.add_argument("--json", action="store_true")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "host":
            profile = asdict(detect_host())
            _emit(profile, args.json)
            return 0 if profile["supported"] else 2

        if args.command == "catalog":
            catalog = load_catalog()
            _emit(catalog, args.json)
            return 0

        if args.command in {"plan", "install"}:
            catalog = load_catalog()
            projects = _selected_projects(catalog, args.app, args.all)
            if args.command == "plan":
                target = args.target or detect_host().target
                plans = [
                    asdict(resolve_release(project, target, include_prerelease=args.prerelease))
                    for project in projects
                ]
                _emit(plans, args.json)
                return 0 if all(item["status"] == "available" for item in plans) else 2

            host = detect_host()
            if not host.supported:
                raise InstallerError(f"unsupported host target: {host.target}")
            results: list[dict[str, Any]] = []
            failed = False
            for project in projects:
                plan = resolve_release(project, host.target, include_prerelease=args.prerelease)
                if not plan.available:
                    failed = True
                    results.append({
                        "package_id": plan.package_id,
                        "name": plan.name,
                        "target": plan.target,
                        "status": "unavailable",
                        "reason": plan.reason,
                    })
                    continue
                try:
                    results.append(install_from_plan(project, plan, root=args.root, backend=args.backend))
                except InstallerError as error:
                    failed = True
                    results.append({
                        "package_id": plan.package_id,
                        "name": plan.name,
                        "status": "failed",
                        "reason": str(error),
                    })
            _emit(results, args.json)
            return 2 if failed else 0

        if args.command == "list":
            _emit(list_installed(args.root), args.json)
            return 0

        if args.command == "rollback":
            _emit(rollback_package(args.app, args.root), args.json)
            return 0
    except InstallerError as error:
        print(f"ivhs-installer: {error}", file=sys.stderr)
        return 1
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
