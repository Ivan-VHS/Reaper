#!/usr/bin/env python3
"""Create a deterministic ZIP containing the tracked Reaper source checkout."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

EXCLUDED = {".git", ".venv", "venv", "__pycache__", ".pytest_cache",
            ".mypy_cache", ".ruff_cache", ".tox", ".nox", "node_modules",
            "build", "dist", ".idea", ".DS_Store"}


class PackageError(RuntimeError):
    pass


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def version(root: Path) -> str:
    text = (root / "pyproject.toml").read_text(encoding="utf-8")
    match = re.search(r"""(?m)^version\s*=\s*['"]([^'"]+)['"]\s*$""", text)
    if not match:
        raise PackageError("pyproject.toml does not declare a project version")
    return match.group(1)


def source_files(root: Path) -> list[Path]:
    candidates = None
    if (root / ".git").exists():
        try:
            result = subprocess.run(
                ["git", "-C", str(root), "ls-files", "-z"],
                check=True, capture_output=True, timeout=20,
            )
            candidates = [Path(os.fsdecode(item)) for item in result.stdout.split(b"\0") if item]
        except (OSError, subprocess.SubprocessError):
            candidates = None
    if candidates is None:
        candidates = []
        for current, dirs, names in os.walk(root, followlinks=False):
            base = Path(current)
            dirs[:] = sorted(d for d in dirs if d not in EXCLUDED and not (base / d).is_symlink())
            candidates.extend((base.relative_to(root) / name) for name in sorted(names))
    files = []
    for relative in candidates:
        source = root / relative
        if any(part in EXCLUDED for part in relative.parts):
            continue
        if source.is_file() and not source.is_symlink():
            files.append(relative)
    return sorted(set(files), key=lambda item: item.as_posix())


def build(source_root: Path, output_path: Path) -> tuple[Path, Path]:
    root, output = source_root.resolve(), output_path.resolve()
    if not root.is_dir() or not (root / "pyproject.toml").is_file() or not (root / "reaper").is_dir():
        raise PackageError("source root must contain pyproject.toml and the reaper package")
    try:
        output.relative_to(root)
    except ValueError:
        pass
    else:
        raise PackageError("output path must be outside the source tree")

    files = source_files(root)
    if not files:
        raise PackageError("no source files found")
    records, total = [], 0
    for relative in files:
        source = root / relative
        size = source.stat().st_size
        total += size
        records.append({"path": relative.as_posix(), "size_bytes": size, "sha256": sha256(source)})

    try:
        commit = subprocess.run(
            ["git", "-C", str(root), "rev-parse", "HEAD"],
            check=True, capture_output=True, text=True, timeout=5,
        ).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        commit = os.environ.get("GITHUB_SHA")

    manifest = {
        "schema": "reaper.compiler-distribution.v1",
        "project": "Reaper",
        "version": version(root),
        "source_repository": "https://github.com/Ivan-VHS/Reaper",
        "source_commit": commit or None,
        "artifact_kind": "source-archive",
        "prebuilt_executable_included": False,
        "file_count": len(records),
        "source_bytes": total,
        "entry_points": {
            "check": "python -m reaper --check <source.rpr>",
            "run": "python -m reaper <source.rpr>",
            "portable_ir": "python -m reaper.compiler_cli <source.rpr>",
            "host_aot": "python -m reaper build <source.rpr> --output <executable>",
            "reaper_authored_c17": "reaper compile <source.rpr> --emit-c <output.c>",
        },
        "capability_boundary": (
            "Complete source checkout, not a prebuilt binary. Native backends are "
            "qualified subsets; this archive does not claim whole-language backend "
            "parity or a completed self-host bootstrap."
        ),
        "files": records,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    temp_path = None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent, prefix=f".{output.name}.",
                                         suffix=".tmp", delete=False) as temporary:
            temp_path = Path(temporary.name)
        with zipfile.ZipFile(temp_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for relative in files:
                info = zipfile.ZipInfo(f"Reaper/{relative.as_posix()}", (1980, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                info.create_system = 3
                info.external_attr = (stat.S_IFREG | 0o644) << 16
                archive.writestr(info, (root / relative).read_bytes())
            info = zipfile.ZipInfo("Reaper/compiler-distribution.json", (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.create_system = 3
            info.external_attr = (stat.S_IFREG | 0o644) << 16
            archive.writestr(info, json.dumps(manifest, ensure_ascii=False,
                                               sort_keys=True, indent=2) + "\n")
        os.replace(temp_path, output)
        temp_path = None
    except (OSError, zipfile.BadZipFile) as error:
        raise PackageError(f"archive creation failed: {error}") from error
    finally:
        if temp_path is not None:
            temp_path.unlink(missing_ok=True)

    checksum = output.with_suffix(output.suffix + ".sha256")
    checksum.write_text(f"{sha256(output)}  {output.name}\n", encoding="ascii")
    return output, checksum


def main() -> int:
    parser = argparse.ArgumentParser(description="Package the full tracked Reaper source tree.")
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        archive, checksum = build(args.source_root, args.output)
    except (PackageError, OSError, subprocess.SubprocessError) as error:
        print(f"package_compiler: {error}", file=sys.stderr)
        return 2
    print(f"Archive: {archive}")
    print(f"SHA-256: {checksum.read_text(encoding='ascii').split()[0]}")
    print(f"Checksum: {checksum}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
