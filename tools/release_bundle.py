#!/usr/bin/env python3
"""Create and verify reproducible Ivan-VHS release bundles.

The command only writes metadata into a staged package directory. It never
publishes, deletes, signs, or mutates source files.
"""
from __future__ import annotations
import argparse, hashlib, json, re, sys
from pathlib import Path, PurePosixPath
from typing import Any

MANIFEST_NAME = "RELEASE-MANIFEST.json"
CHECKSUMS_NAME = "SHA256SUMS.txt"
SCHEMA = "ivhs.release-bundle.v1"
SHA_RE = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
VERSION_RE = re.compile(r"^v?(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$")
REPOSITORY_RE = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")

class BundleError(ValueError):
    """A release bundle is unsafe, incomplete, or internally inconsistent."""

def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()

def _relative_file(root: Path, path: Path) -> str:
    if path.is_symlink():
        raise BundleError(f"symbolic links are not allowed: {path}")
    try:
        relative = path.relative_to(root).as_posix()
    except ValueError as error:
        raise BundleError(f"file escapes package directory: {path}") from error
    parsed = PurePosixPath(relative)
    if not relative or relative.startswith("/") or "\\" in relative or "\n" in relative or "\r" in relative or any(part in ("", ".", "..") for part in parsed.parts):
        raise BundleError(f"non-canonical package path: {relative!r}")
    return relative

def _payload_files(root: Path) -> list[tuple[str, Path]]:
    files = []
    for path in sorted(root.rglob("*"), key=lambda item: item.as_posix()):
        if path.is_symlink():
            raise BundleError(f"symbolic links are not allowed: {path}")
        if not path.is_file():
            continue
        relative = _relative_file(root, path)
        if relative in (MANIFEST_NAME, CHECKSUMS_NAME):
            continue
        if path.stat().st_size <= 0:
            raise BundleError(f"empty release asset: {relative}")
        files.append((relative, path))
    if not files:
        raise BundleError("release package contains no non-empty payload files")
    return files

def _atomic_write(path: Path, content: str) -> None:
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(content, encoding="utf-8", newline="\n")
    temporary.replace(path)

def create_bundle(package_dir: Path, *, repository: str, version: str, source_ref: str, source_commit: str, platform: str) -> dict[str, Any]:
    root = package_dir.resolve(strict=True)
    if not root.is_dir():
        raise BundleError("package_dir must be a directory")
    if not REPOSITORY_RE.fullmatch(repository):
        raise BundleError("repository must use owner/name format")
    if not VERSION_RE.fullmatch(version):
        raise BundleError("version must be a semantic version (optionally v-prefixed)")
    if not source_ref or "\n" in source_ref:
        raise BundleError("source_ref must be non-empty single-line text")
    if not SHA_RE.fullmatch(source_commit):
        raise BundleError("source_commit must be a full 40- or 64-character Git object ID")
    if not platform or "\n" in platform:
        raise BundleError("platform must be non-empty single-line text")
    files = _payload_files(root)
    artifacts = [{"path": relative, "size_bytes": path.stat().st_size, "sha256": _sha256(path)} for relative, path in files]
    manifest = {
        "schema": SCHEMA, "schema_version": 1, "repository": repository,
        "version": version, "source_ref": source_ref, "source_commit": source_commit.lower(),
        "platform": platform, "configuration": "Release", "artifacts": artifacts,
    }
    _atomic_write(root / MANIFEST_NAME, json.dumps(manifest, ensure_ascii=False, indent=2, sort_keys=True) + "\n")
    checksum_paths = sorted([path for _, path in files] + [root / MANIFEST_NAME], key=lambda item: item.relative_to(root).as_posix())
    _atomic_write(root / CHECKSUMS_NAME, "\n".join(f"{_sha256(path)}  {path.relative_to(root).as_posix()}" for path in checksum_paths) + "\n")
    verify_bundle(root)
    return manifest

def verify_bundle(package_dir: Path) -> dict[str, Any]:
    root = package_dir.resolve(strict=True)
    if not root.is_dir():
        raise BundleError("package_dir must be a directory")
    manifest_path, checksums_path = root / MANIFEST_NAME, root / CHECKSUMS_NAME
    if not manifest_path.is_file() or not checksums_path.is_file():
        raise BundleError("release metadata is incomplete")
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise BundleError(f"cannot read release manifest: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("schema") != SCHEMA or manifest.get("schema_version") != 1:
        raise BundleError("release manifest schema is not ivhs.release-bundle.v1")
    actual_payload = dict(_payload_files(root))
    declared = manifest.get("artifacts")
    if not isinstance(declared, list) or not declared:
        raise BundleError("manifest artifacts must be a non-empty array")
    declared_paths: set[str] = set()
    for item in declared:
        if not isinstance(item, dict):
            raise BundleError("manifest artifact entries must be objects")
        relative = item.get("path")
        if not isinstance(relative, str) or relative in declared_paths:
            raise BundleError("manifest contains a missing or duplicate artifact path")
        declared_paths.add(relative)
        candidate = root / relative
        if not candidate.is_file() or candidate.is_symlink():
            raise BundleError(f"manifest asset is missing or unsafe: {relative}")
        if _relative_file(root, candidate) != relative:
            raise BundleError(f"manifest asset path is not canonical: {relative}")
        if item.get("size_bytes") != candidate.stat().st_size:
            raise BundleError(f"size mismatch for {relative}")
        if item.get("sha256") != _sha256(candidate):
            raise BundleError(f"SHA-256 mismatch for {relative}")
    if declared_paths != set(actual_payload):
        missing, stale = sorted(set(actual_payload) - declared_paths), sorted(declared_paths - set(actual_payload))
        raise BundleError(f"payload inventory mismatch; unlisted={missing}, missing={stale}")
    expected = {relative: _sha256(path) for relative, path in actual_payload.items()}
    expected[MANIFEST_NAME] = _sha256(manifest_path)
    observed: dict[str, str] = {}
    for line_number, line in enumerate(checksums_path.read_text(encoding="utf-8").splitlines(), 1):
        if not line.strip():
            continue
        digest, separator, relative = line.partition("  ")
        if not separator or not SHA_RE.fullmatch(digest) or not relative:
            raise BundleError(f"invalid checksum line {line_number}")
        if relative in observed:
            raise BundleError(f"duplicate checksum path: {relative}")
        observed[relative] = digest
    if observed != expected:
        raise BundleError("SHA256SUMS.txt does not match the complete bundle inventory")
    return manifest

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    create = commands.add_parser("create", help="write a manifest and checksums")
    create.add_argument("--package-dir", type=Path, required=True)
    create.add_argument("--repository", required=True)
    create.add_argument("--version", required=True)
    create.add_argument("--source-ref", required=True)
    create.add_argument("--source-commit", required=True)
    create.add_argument("--platform", required=True)
    verify = commands.add_parser("verify", help="verify all files and checksums")
    verify.add_argument("--package-dir", type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        if args.command == "create":
            manifest = create_bundle(args.package_dir, repository=args.repository, version=args.version, source_ref=args.source_ref, source_commit=args.source_commit, platform=args.platform)
            print(f"Created verified bundle: {len(manifest['artifacts'])} payload file(s).")
        else:
            manifest = verify_bundle(args.package_dir)
            print(f"Verified {manifest['repository']} {manifest['version']} ({len(manifest['artifacts'])} payload file(s)).")
    except (OSError, BundleError) as error:
        print(f"release-bundle: error: {error}", file=sys.stderr)
        return 2
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
