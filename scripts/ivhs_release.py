from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import zipfile
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath

PLATFORMS = {
    "windows-x64": ("windows", "x86_64"),
    "linux-x64": ("linux", "x86_64"),
    "macos-x64": ("macos", "x86_64"),
    "macos-arm64": ("macos", "arm64"),
}


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def safe_relative(value: str) -> str:
    path = PurePosixPath(value.replace("\\", "/"))
    if path.is_absolute() or not path.parts or any(part in {"", ".", ".."} for part in path.parts):
        raise SystemExit(f"Unsafe package path: {value!r}")
    return path.as_posix()


def package(args: argparse.Namespace) -> None:
    source = Path(args.source_dir).resolve()
    output = Path(args.output_dir).resolve()
    if not source.is_dir():
        raise SystemExit(f"Package source directory does not exist: {source}")
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]{1,63}", args.product_id):
        raise SystemExit("Invalid product id.")
    if args.platform not in PLATFORMS:
        raise SystemExit(f"Unsupported IVHS platform: {args.platform}")
    os_name, architecture = PLATFORMS[args.platform]
    entrypoint = safe_relative(args.entrypoint) if args.entrypoint else None
    if entrypoint and not (source / entrypoint).exists():
        raise SystemExit(f"Declared entrypoint does not exist: {entrypoint}")

    manifest = {
        "schema": "ivhs.application-release",
        "schema_version": 1,
        "publisher": "Ivan-VHS",
        "product_id": args.product_id,
        "product_name": args.name,
        "version": args.version,
        "repository": args.repository,
        "source": {"ref": args.source_ref, "commit": args.commit},
        "platform": {"os": os_name, "architecture": architecture, "id": args.platform},
        "entrypoints": {os_name: entrypoint} if entrypoint else {},
    }
    (source / "ivhs-app.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    output.mkdir(parents=True, exist_ok=True)
    archive = output / f"ivhs-{args.product_id}-{args.platform}.zip"
    if archive.exists():
        archive.unlink()
    files = sorted(path for path in source.rglob("*") if path.is_file())
    if not files:
        raise SystemExit("Refusing to publish an empty application package.")
    for path in source.rglob("*"):
        if path.is_symlink():
            raise SystemExit(f"Symlinks are not allowed in application packages: {path}")
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9, allowZip64=True) as bundle:
        for path in files:
            relative = path.relative_to(source).as_posix()
            info = zipfile.ZipInfo(relative, date_time=(1980, 1, 1, 0, 0, 0))
            mode = stat.S_IMODE(path.stat().st_mode)
            info.external_attr = ((stat.S_IFREG | mode) & 0xFFFF) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            bundle.writestr(info, path.read_bytes())
    print(f"IVHS_PACKAGE={archive}")
    print(f"IVHS_SHA256={sha256(archive)}")


def source_date_time() -> datetime:
    raw_epoch = os.environ.get("SOURCE_DATE_EPOCH", "0")
    try:
        epoch = int(raw_epoch)
    except ValueError as exc:
        raise SystemExit("SOURCE_DATE_EPOCH must be a non-negative integer.") from exc
    if epoch < 0:
        raise SystemExit("SOURCE_DATE_EPOCH must be a non-negative integer.")
    try:
        return datetime.fromtimestamp(epoch, timezone.utc).replace(microsecond=0)
    except (OverflowError, OSError, ValueError) as exc:
        raise SystemExit("SOURCE_DATE_EPOCH is outside the supported timestamp range.") from exc


def finalize(args: argparse.Namespace) -> None:
    directory = Path(args.asset_dir).resolve()
    archives = sorted(directory.glob("ivhs-*.zip"))
    if not archives:
        raise SystemExit("No IVHS application archives were found in the release asset directory.")
    entries = []
    checksums = []
    for archive in archives:
        with zipfile.ZipFile(archive) as bundle:
            try:
                manifest = json.loads(bundle.read("ivhs-app.json").decode("utf-8"))
            except (KeyError, UnicodeDecodeError, json.JSONDecodeError) as exc:
                raise SystemExit(f"Invalid IVHS package manifest in {archive.name}: {exc}")
        if manifest.get("schema") != "ivhs.application-release" or manifest.get("schema_version") != 1:
            raise SystemExit(f"Unsupported IVHS application manifest in {archive.name}")
        digest = sha256(archive)
        platform_id = manifest.get("platform", {}).get("id")
        entries.append({
            "name": archive.name,
            "product_id": manifest.get("product_id"),
            "platform": platform_id,
            "size_bytes": archive.stat().st_size,
            "sha256": digest,
        })
        checksums.append(f"{digest}  {archive.name}")
    release_manifest = {
        "schema": "ivhs.release-manifest",
        "schema_version": 1,
        "publisher": "Ivan-VHS",
        "repository": args.repository,
        "version": args.version,
        "source_commit": args.commit,
        "created_at_utc": source_date_time().isoformat(),
        "artifacts": entries,
    }
    (directory / "IVHS-RELEASE-MANIFEST.json").write_text(
        json.dumps(release_manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    (directory / "SHA256SUMS.txt").write_text("\n".join(checksums) + "\n", encoding="ascii")
    print(f"IVHS_RELEASE_ARTIFACTS={len(entries)}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Create and validate the IVHS v1 application release format.")
    sub = parser.add_subparsers(dest="command", required=True)
    pack = sub.add_parser("package")
    for name in ("source-dir", "output-dir", "product-id", "name", "version", "platform", "repository", "source-ref", "commit"):
        pack.add_argument(f"--{name}", required=True)
    pack.add_argument("--entrypoint", default="")
    pack.set_defaults(function=package)
    finish = sub.add_parser("finalize")
    finish.add_argument("--asset-dir", required=True)
    finish.add_argument("--repository", required=True)
    finish.add_argument("--version", required=True)
    finish.add_argument("--commit", required=True)
    finish.set_defaults(function=finalize)
    args = parser.parse_args()
    args.function(args)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
