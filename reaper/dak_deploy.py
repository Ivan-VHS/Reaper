"""DAK Deploy: discover and verify official DAK / DAK ANTHEM release artifacts.

This is a download and verification tool, not a firmware flasher. It never
unlocks bootloaders, writes removable media, executes downloaded content or
installs an operating system without a separate qualified device installer.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

CATALOG_SCHEMA = "dak.device-distribution.targets.v1"
MAX_CATALOG_BYTES = 256 * 1024
MAX_RELEASES_BYTES = 8 * 1024 * 1024
NETWORK_TIMEOUT_SECONDS = 45
CHUNK_BYTES = 1024 * 1024
MAX_TARGETS = 16
_ID_RE = re.compile(r"^[a-z][a-z0-9-]{1,63}$")
_VERSION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9.+_-]{0,127}$")
_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
_REPOSITORY_RE = re.compile(r"^Ivan-VHS/DAK$")


class DeployError(ValueError):
    """A catalog, release, integrity or filesystem contract was violated."""


@dataclass(frozen=True)
class ArtifactPlan:
    target_id: str
    product: str
    name: str
    target: str
    kind: str
    status: str
    reason: str
    version: str = ""
    asset_name: str = ""
    download_url: str = ""
    sha256: str = ""
    size_bytes: int = 0
    release_id: int = 0
    prerelease: bool = False
    used_older_release: bool = False
    maturity: str = ""
    platforms: tuple[str, ...] = ()
    install_hint: str = ""

    @property
    def available(self) -> bool:
        return self.status == "available"


def load_targets(path: str | Path | None = None) -> list[dict[str, Any]]:
    catalog_path = Path(path) if path is not None else Path(__file__).with_name("dak_deploy_targets.v1.json")
    try:
        raw = catalog_path.read_bytes()
    except OSError as error:
        raise DeployError(f"cannot read DAK deployment catalog: {error}") from error
    if len(raw) > MAX_CATALOG_BYTES:
        raise DeployError("DAK deployment catalog exceeds its size limit")
    try:
        catalog = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise DeployError("DAK deployment catalog is not valid UTF-8 JSON") from error

    if not isinstance(catalog, dict) or set(catalog) != {"schema", "version", "publisher", "targets"}:
        raise DeployError("DAK deployment catalog has an invalid top-level shape")
    if catalog.get("schema") != CATALOG_SCHEMA or catalog.get("version") != "1.0.0":
        raise DeployError("unsupported DAK deployment catalog schema or version")
    if catalog.get("publisher") != "Ivan-VHS":
        raise DeployError("DAK deployment catalog publisher is not trusted")

    rows = catalog.get("targets")
    if not isinstance(rows, list) or not 1 <= len(rows) <= MAX_TARGETS:
        raise DeployError("DAK deployment catalog must contain 1..16 targets")

    required = {
        "id", "product", "name", "repository", "release_api", "target",
        "artifact", "kind", "max_size_bytes", "platforms", "maturity",
        "install_hint", "notes",
    }
    seen: set[str] = set()
    for index, row in enumerate(rows):
        label = f"targets[{index}]"
        if not isinstance(row, dict) or set(row) != required:
            raise DeployError(f"{label} has missing or unsupported fields")
        target_id = row.get("id")
        if not isinstance(target_id, str) or not _ID_RE.fullmatch(target_id) or target_id in seen:
            raise DeployError(f"{label}.id is invalid or duplicated")
        seen.add(target_id)
        if row.get("repository") != "Ivan-VHS/DAK":
            raise DeployError(f"{label}.repository is outside the DAK repository allowlist")
        expected_api = "https://api.github.com/repos/Ivan-VHS/DAK/releases"
        if row.get("release_api") != expected_api:
            raise DeployError(f"{label}.release_api does not match the allowlisted repository")
        for key in ("product", "name", "target", "kind", "maturity", "install_hint", "notes"):
            value = row.get(key)
            if not isinstance(value, str) or not value.strip() or len(value) > 600:
                raise DeployError(f"{label}.{key} is invalid")
        if row["kind"] not in {"boot-iso", "pwa-bundle", "android-apk"}:
            raise DeployError(f"{label}.kind is unsupported")
        artifact = row.get("artifact")
        if not isinstance(artifact, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]{0,127}", artifact):
            raise DeployError(f"{label}.artifact must be a safe basename")
        size_limit = row.get("max_size_bytes")
        if isinstance(size_limit, bool) or not isinstance(size_limit, int) or not 1 <= size_limit <= 8 * 1024**3:
            raise DeployError(f"{label}.max_size_bytes is outside the supported bound")
        platforms = row.get("platforms")
        if not isinstance(platforms, list) or not platforms or len(platforms) > 16:
            raise DeployError(f"{label}.platforms must be a bounded non-empty array")
        if any(not isinstance(item, str) or not re.fullmatch(r"[a-z0-9][a-z0-9-]{1,63}", item) for item in platforms):
            raise DeployError(f"{label}.platforms contains an invalid platform id")
        if len(set(platforms)) != len(platforms):
            raise DeployError(f"{label}.platforms contains duplicate platform ids")
    return rows


def _fetch_releases(release_api: str) -> list[dict[str, Any]]:
    if release_api != "https://api.github.com/repos/Ivan-VHS/DAK/releases":
        raise DeployError("refusing a release endpoint outside the DAK allowlist")
    request = urllib.request.Request(
        release_api + "?per_page=100",
        headers={
            "Accept": "application/vnd.github+json",
            "User-Agent": "DAK-Deploy/1.0 (+https://github.com/Ivan-VHS/Reaper)",
            "X-GitHub-Api-Version": "2022-11-28",
        },
    )
    try:
        with urllib.request.urlopen(request, timeout=NETWORK_TIMEOUT_SECONDS) as response:
            payload = response.read(MAX_RELEASES_BYTES + 1)
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return []
        if error.code == 403:
            raise DeployError("GitHub API rate limit or access restriction; retry later or authenticate with GH_TOKEN") from error
        raise DeployError(f"GitHub Releases request failed with HTTP {error.code}") from error
    except (OSError, TimeoutError, urllib.error.URLError) as error:
        raise DeployError(f"cannot reach the DAK release service: {error}") from error
    if len(payload) > MAX_RELEASES_BYTES:
        raise DeployError("GitHub release metadata exceeds the configured limit")
    try:
        data = json.loads(payload.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise DeployError("GitHub Releases returned invalid JSON") from error
    if not isinstance(data, list):
        raise DeployError("GitHub Releases returned an unexpected response")
    return data


def _safe_version(value: Any) -> str:
    if not isinstance(value, str) or not _VERSION_RE.fullmatch(value) or value in {".", ".."}:
        raise DeployError("release tag is not a safe version identifier")
    return value


def _sha256_digest(value: Any) -> str:
    if not isinstance(value, str):
        return ""
    digest = value.removeprefix("sha256:").lower()
    return digest if _SHA256_RE.fullmatch(digest) else ""


def _unavailable(target: dict[str, Any], reason: str) -> ArtifactPlan:
    return ArtifactPlan(
        target_id=target["id"],
        product=target["product"],
        name=target["name"],
        target=target["target"],
        kind=target["kind"],
        status="unavailable",
        reason=reason,
        maturity=target["maturity"],
        platforms=tuple(target["platforms"]),
        install_hint=target["install_hint"],
    )


def resolve_target(
    target_id: str,
    *,
    include_prerelease: bool = False,
    targets: list[dict[str, Any]] | None = None,
    releases: list[dict[str, Any]] | None = None,
) -> ArtifactPlan:
    rows = load_targets() if targets is None else targets
    target = next((row for row in rows if row["id"] == target_id), None)
    if target is None:
        raise DeployError(f"unknown target id: {target_id}")
    if (
        target.get("repository") != "Ivan-VHS/DAK"
        or target.get("release_api") != "https://api.github.com/repos/Ivan-VHS/DAK/releases"
    ):
        raise DeployError("target repository or release endpoint is outside the DAK allowlist")

    release_rows = _fetch_releases(target["release_api"]) if releases is None else releases
    if not isinstance(release_rows, list):
        raise DeployError("release metadata must be an array")
    eligible = [
        row for row in release_rows
        if isinstance(row, dict)
        and row.get("draft") is not True
        and (include_prerelease or row.get("prerelease") is not True)
    ]
    eligible.sort(
        key=lambda row: str(row.get("published_at") or row.get("created_at") or ""),
        reverse=True,
    )
    if not eligible:
        return _unavailable(target, "no-stable-release" if release_rows else "no-release")

    for release_index, release in enumerate(eligible):
        try:
            version = _safe_version(release.get("tag_name"))
        except DeployError:
            continue
        assets = release.get("assets", [])
        if not isinstance(assets, list):
            continue
        matching = [asset for asset in assets if isinstance(asset, dict) and asset.get("name") == target["artifact"]]
        if not matching:
            continue
        if len(matching) != 1:
            return _unavailable(target, "duplicate-artifact-name-in-release")

        asset = matching[0]
        digest = _sha256_digest(asset.get("digest"))
        if not digest:
            return _unavailable(target, "publisher-sha256-unavailable")
        size = asset.get("size")
        if isinstance(size, bool) or not isinstance(size, int) or not 1 <= size <= target["max_size_bytes"]:
            return _unavailable(target, "artifact-size-invalid")
        url = asset.get("browser_download_url")
        expected_prefix = f"https://github.com/{target['repository']}/releases/download/"
        if not isinstance(url, str) or not url.startswith(expected_prefix):
            return _unavailable(target, "artifact-url-outside-trusted-release")
        try:
            _validate_download_url(url, target["repository"])
        except DeployError:
            return _unavailable(target, "artifact-url-outside-trusted-release")
        release_id = release.get("id")
        if isinstance(release_id, bool) or not isinstance(release_id, int) or release_id <= 0:
            return _unavailable(target, "release-id-invalid")

        return ArtifactPlan(
            target_id=target["id"],
            product=target["product"],
            name=target["name"],
            target=target["target"],
            kind=target["kind"],
            status="available",
            reason="publisher-digest-verified-in-release-metadata",
            version=version,
            asset_name=target["artifact"],
            download_url=url,
            sha256=digest,
            size_bytes=size,
            release_id=release_id,
            prerelease=release.get("prerelease") is True,
            used_older_release=release_index > 0,
            maturity=target["maturity"],
            platforms=tuple(target["platforms"]),
            install_hint=target["install_hint"],
        )
    return _unavailable(target, "no-compatible-artifact-in-release-history")


def _validate_download_url(url: str, repository: str) -> None:
    parsed = urllib.parse.urlsplit(url)
    prefix = f"/{repository}/releases/download/"
    if (
        parsed.scheme != "https"
        or parsed.hostname != "github.com"
        or parsed.username
        or parsed.password
        or not parsed.path.startswith(prefix)
        or parsed.fragment
    ):
        raise DeployError("download URL must be an HTTPS asset from the declared DAK release")


def _trusted_final_url(url: str) -> bool:
    parsed = urllib.parse.urlsplit(url)
    host = (parsed.hostname or "").lower()
    allowed = (
        host == "github.com"
        or host == "release-assets.githubusercontent.com"
        or host == "objects.githubusercontent.com"
        or host.endswith(".githubusercontent.com")
    )
    return parsed.scheme == "https" and allowed and not parsed.username and not parsed.password


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(CHUNK_BYTES), b""):
            digest.update(block)
    return digest.hexdigest()


def download_artifact(plan: ArtifactPlan, output_dir: str | Path) -> dict[str, Any]:
    if not plan.available:
        raise DeployError(f"target {plan.target_id} is unavailable: {plan.reason}")
    _validate_download_url(plan.download_url, "Ivan-VHS/DAK")

    directory = Path(output_dir).expanduser()
    if directory.exists() and directory.is_symlink():
        raise DeployError("download directory must not be a symbolic link")
    directory.mkdir(parents=True, exist_ok=True)
    directory = directory.resolve()
    destination = directory / plan.asset_name
    partial = directory / (plan.asset_name + ".part")
    metadata_path = directory / (plan.asset_name + ".ivhs-download.json")
    if destination.exists() or destination.is_symlink():
        raise DeployError(f"refusing to overwrite an existing artifact: {destination}")
    if partial.exists() or partial.is_symlink():
        raise DeployError(f"partial download already exists; inspect or remove it manually: {partial}")

    request = urllib.request.Request(
        plan.download_url,
        headers={
            "Accept": "application/octet-stream",
            "User-Agent": "DAK-Deploy/1.0 (+https://github.com/Ivan-VHS/Reaper)",
        },
    )
    digest = hashlib.sha256()
    downloaded = 0
    partial_created = False
    try:
        with urllib.request.urlopen(request, timeout=NETWORK_TIMEOUT_SECONDS) as response:
            if not _trusted_final_url(response.geturl()):
                raise DeployError("GitHub redirected the artifact outside trusted HTTPS download hosts")
            with partial.open("xb") as output:
                partial_created = True
                while True:
                    block = response.read(CHUNK_BYTES)
                    if not block:
                        break
                    downloaded += len(block)
                    if downloaded > plan.size_bytes or downloaded > 8 * 1024**3:
                        raise DeployError("download exceeded the size published by GitHub")
                    digest.update(block)
                    output.write(block)
                output.flush()
                os.fsync(output.fileno())
        if downloaded != plan.size_bytes:
            raise DeployError("download size does not match GitHub release metadata")
        actual_digest = digest.hexdigest()
        if actual_digest != plan.sha256:
            raise DeployError("download SHA-256 does not match the publisher digest")
        metadata = {
            "schema": "ivhs.verified-device-artifact.v1",
            "publisher": "Ivan-VHS",
            "product": plan.product,
            "target_id": plan.target_id,
            "target": plan.target,
            "kind": plan.kind,
            "version": plan.version,
            "asset": plan.asset_name,
            "size_bytes": downloaded,
            "sha256": actual_digest,
            "release_id": plan.release_id,
            "prerelease": plan.prerelease,
            "verified_at": datetime.now(timezone.utc).isoformat(),
            "install_hint": plan.install_hint,
        }
        temporary_metadata = metadata_path.with_name(metadata_path.name + ".tmp")
        with temporary_metadata.open("x", encoding="utf-8") as output:
            output.write(json.dumps(metadata, ensure_ascii=False, sort_keys=True, indent=2) + "\n")
            output.flush()
            os.fsync(output.fileno())
        partial.replace(destination)
        temporary_metadata.replace(metadata_path)
        return {
            "status": "downloaded-and-verified",
            "path": str(destination),
            "metadata_path": str(metadata_path),
            "size_bytes": downloaded,
            "sha256": actual_digest,
            "publisher_digest_verified": True,
            "install_hint": plan.install_hint,
        }
    except (OSError, urllib.error.URLError, TimeoutError) as error:
        if partial_created:
            partial.unlink(missing_ok=True)
        raise DeployError(f"artifact download failed: {error}") from error
    except DeployError:
        if partial_created:
            partial.unlink(missing_ok=True)
        raise


def _emit(value: Any, as_json: bool) -> None:
    if as_json:
        print(json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2))
        return
    rows = value if isinstance(value, list) else [value]
    for row in rows:
        if isinstance(row, dict):
            status = row.get("status", "catalog")
            identity = row.get("target_id", row.get("id", "target"))
            detail = row.get("version") or row.get("reason") or row.get("name", "")
            print(f"[{status}] {identity}: {detail}")
            if row.get("asset_name"):
                print(f"  Artifact: {row['asset_name']} ({row.get('size_bytes', 0):,} bytes)")
            if row.get("install_hint"):
                print(f"  Next step: {row['install_hint']}")
        else:
            print(row)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dak-deploy",
        description="Download and verify DAK and DAK ANTHEM release artifacts for explicitly supported targets.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    catalog = commands.add_parser("catalog", help="list declared DAK and DAK ANTHEM delivery targets")
    catalog.add_argument("--json", action="store_true")

    plan = commands.add_parser("plan", help="check release availability for one or all targets")
    selection = plan.add_mutually_exclusive_group(required=True)
    selection.add_argument("--target", help="target id from dak-deploy catalog")
    selection.add_argument("--all", action="store_true")
    plan.add_argument("--prerelease", action="store_true", help="include experimental and preview releases")
    plan.add_argument("--json", action="store_true")

    download = commands.add_parser("download", help="download one allowlisted artifact and verify SHA-256")
    download.add_argument("--target", required=True, help="target id from dak-deploy catalog")
    download.add_argument("--output-dir", default="downloads/DAK", help="destination folder (no overwrite)")
    download.add_argument("--prerelease", action="store_true", help="include experimental and preview releases")
    download.add_argument("--json", action="store_true")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "catalog":
            _emit(load_targets(), args.json)
            return 0
        if args.command == "plan":
            rows = load_targets()
            if args.all:
                selected = [
                    asdict(resolve_target(row["id"], include_prerelease=args.prerelease, targets=rows))
                    for row in rows
                ]
            else:
                selected = [asdict(resolve_target(args.target, include_prerelease=args.prerelease, targets=rows))]
            _emit(selected, args.json)
            return 0 if all(row["status"] == "available" for row in selected) else 2
        if args.command == "download":
            plan = resolve_target(args.target, include_prerelease=args.prerelease)
            if not plan.available:
                _emit(asdict(plan), args.json)
                return 2
            _emit(download_artifact(plan, args.output_dir), args.json)
            return 0
    except DeployError as error:
        print(f"dak-deploy: {error}", file=sys.stderr)
        return 1
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
