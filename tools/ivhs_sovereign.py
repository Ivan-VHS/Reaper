#!/usr/bin/env python3
"""Local-first repository audit, offline bundle and guarded mirror operations.

The mirror command is dry-run by default. A write requires both explicit
repository confirmation and an explicit acknowledgement that --mirror deletes
destination refs which do not exist in the source repository.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from urllib.parse import urlsplit

MANIFEST_RELATIVE = Path(".ivhs") / "sovereign.json"
REPOSITORY_RE = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")


class SovereignError(RuntimeError):
    """An expected validation or Git operation failure."""


def repository_root() -> Path:
    return Path(__file__).resolve().parents[1]


def load_manifest(root: Path) -> dict:
    path = root / MANIFEST_RELATIVE
    try:
        manifest = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise SovereignError(f"missing manifest: {MANIFEST_RELATIVE.as_posix()}") from exc
    except (OSError, json.JSONDecodeError) as exc:
        raise SovereignError(f"cannot read manifest: {MANIFEST_RELATIVE.as_posix()}") from exc

    if not isinstance(manifest, dict):
        raise SovereignError("manifest root must be a JSON object")
    required = {
        "schema_version": int,
        "repository": str,
        "primary_remote": str,
        "primary_host": str,
        "mirror_remote_env": str,
        "mirror_host_env": str,
        "mirror_mode": str,
        "backup_format": str,
    }
    for key, expected_type in required.items():
        value = manifest.get(key)
        if isinstance(value, bool) or not isinstance(value, expected_type):
            raise SovereignError(f"manifest field {key!r} has the wrong type")
    if manifest["schema_version"] != 1:
        raise SovereignError("unsupported sovereign manifest schema")
    if not REPOSITORY_RE.fullmatch(manifest["repository"]):
        raise SovereignError("manifest repository must use owner/name form")
    if manifest["primary_remote"] != "origin":
        raise SovereignError("primary_remote must be origin")
    if not re.fullmatch(r"[A-Za-z0-9.-]+", manifest["primary_host"]):
        raise SovereignError("primary_host must be a valid DNS hostname")
    if manifest["mirror_remote_env"] != "IVHS_MIRROR_URL":
        raise SovereignError("mirror_remote_env must be IVHS_MIRROR_URL")
    if manifest["mirror_host_env"] != "IVHS_MIRROR_HOST":
        raise SovereignError("mirror_host_env must be IVHS_MIRROR_HOST")
    if manifest["mirror_mode"] != "git-mirror":
        raise SovereignError("unsupported mirror mode")
    if manifest["backup_format"] != "git-bundle":
        raise SovereignError("unsupported backup format")
    return manifest


def remote_parts(remote: str) -> tuple[str, str, str]:
    """Return (host, owner/repo, scheme) without exposing credentials."""
    value = remote.strip()
    if not value:
        raise SovereignError("remote URL is empty")

    host = ""
    path = ""
    scheme = "scp"
    if "://" in value:
        parsed = urlsplit(value)
        scheme = parsed.scheme.lower()
        if scheme not in {"https", "http", "ssh", "git", "file"}:
            raise SovereignError("remote URL uses an unsupported scheme")
        if scheme in {"http", "https"} and (parsed.username or parsed.password):
            raise SovereignError("do not embed HTTP credentials in a remote URL")
        if parsed.password:
            raise SovereignError("do not embed credentials in a remote URL")
        host = (parsed.hostname or "").lower()
        path = parsed.path
    else:
        match = re.match(r"^(?:[^@/:]+@)?([^:/]+):(.+)$", value)
        if match:
            host = match.group(1).lower()
            path = match.group(2)
        else:
            path = value

    path = path.rstrip("/")
    if path.endswith(".git"):
        path = path[:-4]
    segments = [segment for segment in path.split("/") if segment]
    if len(segments) < 2:
        raise SovereignError("remote URL must identify an owner and repository")
    slug = "/".join(segments[-2:])
    return host or ("local" if scheme == "file" else "unknown"), slug, scheme


def validate_mirror_target(
    origin: str, target: str, expected_repository: str, expected_host: str
) -> str:
    origin_host, origin_slug, _ = remote_parts(origin)
    target_host, target_slug, target_scheme = remote_parts(target)
    if target_scheme not in {"https", "ssh", "scp"}:
        raise SovereignError("mirror target must use HTTPS or SSH, not plaintext/local transport")
    if not expected_host or target_host != expected_host.strip().lower():
        raise SovereignError("mirror target host does not match IVHS_MIRROR_HOST")
    if target_slug.casefold() != expected_repository.casefold():
        raise SovereignError("mirror target owner/repository does not match this repository")
    if target_host == origin_host:
        raise SovereignError("mirror target must use a different host from the primary remote")
    return target_host


def require_mirror_confirmation(
    apply: bool, confirmation: str | None, allow_deletions: bool, expected_repository: str
) -> None:
    if not apply:
        return
    if confirmation != expected_repository:
        raise SovereignError(
            "write requires --confirm-repository with the exact owner/name from the manifest"
        )
    if not allow_deletions:
        raise SovereignError(
            "git push --mirror can delete destination refs; pass --allow-destination-deletions"
        )


def run_git(root: Path, arguments: list[str], timeout: int = 120) -> str:
    env = os.environ.copy()
    env["GIT_TERMINAL_PROMPT"] = "0"
    try:
        result = subprocess.run(
            ["git", *arguments],
            cwd=root,
            env=env,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=timeout,
            check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise SovereignError(f"Git operation {arguments[0]!r} could not complete") from exc
    if result.returncode != 0:
        # Do not forward stderr: Git may echo a remote URL containing sensitive data.
        raise SovereignError(f"Git operation {arguments[0]!r} failed with exit code {result.returncode}")
    return result.stdout.strip()


def audit(root: Path) -> dict:
    manifest = load_manifest(root)
    top = Path(run_git(root, ["rev-parse", "--show-toplevel"])).resolve()
    if top != root.resolve():
        raise SovereignError("tool location does not match the Git working-tree root")
    origin = run_git(root, ["remote", "get-url", manifest["primary_remote"]])
    origin_host, origin_slug, origin_scheme = remote_parts(origin)
    if origin_scheme not in {"https", "ssh", "scp"}:
        raise SovereignError("Git origin must use HTTPS or SSH transport")
    if origin_slug.casefold() != manifest["repository"].casefold():
        raise SovereignError("Git origin identity does not match the sovereign manifest")
    if origin_host != manifest["primary_host"].lower():
        raise SovereignError("Git origin host does not match the sovereign manifest")
    shallow = run_git(root, ["rev-parse", "--is-shallow-repository"]) == "true"
    dirty = bool(run_git(root, ["status", "--porcelain", "--untracked-files=all"]))
    return {
        "schema_version": 1,
        "repository": manifest["repository"],
        "primary_host": origin_host,
        "shallow_clone": shallow,
        "working_tree_clean": not dirty,
        "mirror_remote_env": manifest["mirror_remote_env"],
        "mirror_mode": manifest["mirror_mode"],
        "backup_format": manifest["backup_format"],
    }


def create_bundle(root: Path, output: Path) -> tuple[Path, str]:
    output = output.expanduser().resolve()
    checksum_path = output.with_name(output.name + ".sha256")
    if output.exists() or checksum_path.exists():
        raise SovereignError("bundle or checksum already exists; refusing to overwrite")
    if run_git(root, ["rev-parse", "--is-shallow-repository"]) == "true":
        raise SovereignError("cannot create a full bundle from a shallow clone; fetch complete history first")
    if run_git(root, ["status", "--porcelain", "--untracked-files=all"]):
        raise SovereignError("cannot create a complete bundle from a dirty working tree; commit or move untracked work first")
    output.parent.mkdir(parents=True, exist_ok=True)
    fd, temporary_name = tempfile.mkstemp(prefix=f".{output.name}.", suffix=".tmp", dir=output.parent)
    os.close(fd)
    temporary = Path(temporary_name)
    temporary.unlink()
    checksum_temporary = checksum_path.with_name(f".{checksum_path.name}.tmp")
    try:
        run_git(root, ["bundle", "create", str(temporary), "--all"], timeout=300)
        run_git(root, ["bundle", "verify", str(temporary)], timeout=120)
        digest = hashlib.sha256()
        with temporary.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        hexdigest = digest.hexdigest()
        temporary.replace(output)
        checksum_temporary.write_text(f"{hexdigest}  {output.name}\n", encoding="ascii")
        checksum_temporary.replace(checksum_path)
        return output, hexdigest
    except Exception:
        temporary.unlink(missing_ok=True)
        checksum_temporary.unlink(missing_ok=True)
        raise


def mirror(root: Path, manifest: dict, target: str, apply: bool,
           confirmation: str | None, allow_deletions: bool) -> dict:
    origin = run_git(root, ["remote", "get-url", manifest["primary_remote"]])
    expected_host = os.environ.get(manifest["mirror_host_env"], "")
    if not expected_host:
        raise SovereignError(f"set {manifest['mirror_host_env']} to the approved internal Git hostname")
    target_host = validate_mirror_target(origin, target, manifest["repository"], expected_host)
    require_mirror_confirmation(apply, confirmation, allow_deletions, manifest["repository"])
    arguments = ["push", "--mirror"]
    if not apply:
        arguments.append("--dry-run")
    arguments.append(target)
    run_git(root, arguments, timeout=300)
    return {
        "repository": manifest["repository"],
        "target_host": target_host,
        "mode": "write" if apply else "dry-run",
        "destination_deletions_acknowledged": bool(apply and allow_deletions),
    }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Audit, snapshot and safely mirror an Ivan-VHS repository."
    )
    subparsers = parser.add_subparsers(dest="command", required=True)
    subparsers.add_parser("audit", help="validate repository identity and local metadata")

    bundle_parser = subparsers.add_parser("bundle", help="create and verify an offline Git bundle")
    bundle_parser.add_argument("--output", required=True, type=Path)

    mirror_parser = subparsers.add_parser("mirror", help="dry-run a mirror push (write requires explicit guards)")
    mirror_parser.add_argument("--remote", default=None, help="target URL; defaults to IVHS_MIRROR_URL")
    mirror_parser.add_argument("--apply", action="store_true", help="perform the mirror write")
    mirror_parser.add_argument("--confirm-repository", default=None)
    mirror_parser.add_argument("--allow-destination-deletions", action="store_true")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    root = repository_root()
    try:
        if args.command == "audit":
            result = audit(root)
        elif args.command == "bundle":
            manifest = load_manifest(root)
            output, digest = create_bundle(root, args.output)
            result = {
                "repository": manifest["repository"],
                "bundle": str(output),
                "sha256": digest,
                "checksum_file": str(output.with_name(output.name + ".sha256")),
            }
        else:
            manifest = load_manifest(root)
            target = args.remote or os.environ.get(manifest["mirror_remote_env"])
            if not target:
                raise SovereignError(
                    f"set {manifest['mirror_remote_env']} or provide --remote"
                )
            result = mirror(
                root, manifest, target, args.apply,
                args.confirm_repository, args.allow_destination_deletions
            )
        print(json.dumps({"ok": True, **result}, ensure_ascii=False, sort_keys=True))
        return 0
    except SovereignError as exc:
        print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
