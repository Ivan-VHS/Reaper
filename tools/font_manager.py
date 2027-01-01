#!/usr/bin/env python3
"""Safe current-user font installer for DAK and Reaper.

Only manager-owned font files can be replaced or removed. No network access,
font binaries, elevated privileges, or third-party package dependencies.
"""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import os
import platform
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

DEFAULT_VENDOR = "Reaper"
MANIFEST = ".font-install-manifest.v1.json"
LOCK = ".font-manager.lock"
EXTENSIONS = {".ttf", ".otf", ".ttc", ".otc"}
MAX_FONT_BYTES = 128 * 1024 * 1024


class FontManagerError(RuntimeError):
    """A bounded, actionable font-management error."""


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def default_destination(vendor: str = DEFAULT_VENDOR) -> Path:
    home = Path.home()
    system = platform.system()
    if system == "Windows":
        root = Path(os.environ.get("LOCALAPPDATA", str(home)))
        return root / "Microsoft" / "Windows" / "Fonts" / vendor
    if system == "Darwin":
        return home / "Library" / "Fonts" / vendor
    if system == "Linux":
        return home / ".local" / "share" / "fonts" / vendor.lower()
    raise FontManagerError(f"Unsupported operating system: {system}")


def _manifest(destination: Path, vendor: str) -> dict[str, Any]:
    path = destination / MANIFEST
    if not path.exists():
        return {"schema_version": 1, "vendor": vendor, "files": []}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise FontManagerError(f"Cannot read font manifest: {exc}") from exc
    if (not isinstance(data, dict) or data.get("schema_version") != 1
            or not isinstance(data.get("files"), list)):
        raise FontManagerError("Font manifest has an unsupported or invalid schema")
    for record in data["files"]:
        name, digest = record.get("filename"), record.get("sha256")
        if (not isinstance(name, str) or Path(name).name != name
                or not isinstance(digest, str) or len(digest) != 64
                or any(ch not in "0123456789abcdef" for ch in digest)):
            raise FontManagerError("Font manifest contains an unsafe record")
    return data


def _write_manifest(destination: Path, data: dict[str, Any]) -> None:
    temporary = destination / (MANIFEST + ".tmp")
    with temporary.open("w", encoding="utf-8", newline="\n") as stream:
        json.dump(data, stream, ensure_ascii=False, indent=2)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temporary, destination / MANIFEST)


def _scan(source: Path) -> list[Path]:
    if not source.is_dir():
        raise FontManagerError(f"Font source is not a directory: {source}")
    result: list[Path] = []
    names: set[str] = set()
    for item in sorted(source.iterdir(), key=lambda p: p.name.casefold()):
        if item.is_symlink():
            raise FontManagerError(f"Symbolic links are not accepted: {item.name}")
        if not item.is_file() or item.suffix.lower() not in EXTENSIONS:
            continue
        if item.name in {".", ".."} or any(ch in item.name for ch in "/\\\\\0"):
            raise FontManagerError(f"Unsafe font filename: {item.name!r}")
        folded = item.name.casefold()
        if folded in names:
            raise FontManagerError(f"Duplicate filename ignoring case: {item.name}")
        names.add(folded)
        size = item.stat().st_size
        if size < 1 or size > MAX_FONT_BYTES:
            raise FontManagerError(f"Font size is outside 1..128 MiB: {item.name}")
        result.append(item)
    if not result:
        raise FontManagerError("No TTF, OTF, TTC or OTC files were found")
    return result


def _lock(destination: Path) -> int:
    try:
        return os.open(destination / LOCK, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    except FileExistsError as exc:
        raise FontManagerError("Another font operation is already active") from exc


def _registry_name(path: Path) -> str:
    kind = "OpenType" if path.suffix.lower() in {".otf", ".otc"} else "TrueType"
    return f"{path.stem} ({kind})"


def _register_windows(destination: Path, filenames: list[str]) -> list[str]:
    if platform.system() != "Windows":
        return []
    import winreg  # type: ignore[import-not-found]
    key_path = r"Software\Microsoft\Windows NT\CurrentVersion\Fonts"
    key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, key_path)
    created: list[str] = []
    try:
        for filename in filenames:
            path = destination / filename
            name = _registry_name(path)
            try:
                current, _ = winreg.QueryValueEx(key, name)
            except FileNotFoundError:
                current = None
            if current is not None and Path(current).resolve() != path.resolve():
                raise FontManagerError(f"Windows already registers another font as {name}")
            if current is None:
                winreg.SetValueEx(key, name, 0, winreg.REG_SZ, str(path))
                created.append(name)
    except Exception:
        for name in reversed(created):
            try:
                winreg.DeleteValue(key, name)
            except FileNotFoundError:
                pass
        raise
    finally:
        winreg.CloseKey(key)
    try:
        for filename in filenames:
            ctypes.windll.gdi32.AddFontResourceExW(str(destination / filename), 0, None)
        ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001D, 0, 0, 0x0002, 1000, None)
    except (AttributeError, OSError):
        pass
    return created


def _unregister_windows(destination: Path, records: list[dict[str, Any]]) -> None:
    if platform.system() != "Windows":
        return
    import winreg  # type: ignore[import-not-found]
    key_path = r"Software\Microsoft\Windows NT\CurrentVersion\Fonts"
    try:
        key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, key_path, 0, winreg.KEY_SET_VALUE | winreg.KEY_QUERY_VALUE)
    except FileNotFoundError:
        return
    try:
        for record in records:
            name, filename = record.get("registry_value"), record.get("filename")
            if not name or not filename:
                continue
            try:
                current, _ = winreg.QueryValueEx(key, name)
                if Path(current).resolve() == (destination / filename).resolve():
                    winreg.DeleteValue(key, name)
            except FileNotFoundError:
                continue
    finally:
        winreg.CloseKey(key)
    try:
        ctypes.windll.user32.SendMessageTimeoutW(0xFFFF, 0x001D, 0, 0, 0x0002, 1000, None)
    except (AttributeError, OSError):
        pass


def _refresh(destination: Path) -> None:
    system = platform.system()
    if system == "Linux":
        tool = shutil.which("fc-cache")
        if tool:
            subprocess.run([tool, "-f", str(destination)], check=False,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    elif system == "Darwin":
        tool = shutil.which("atsutil")
        if tool:
            subprocess.run([tool, "databases", "-removeUser"], check=False,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def install(source: Path, destination: Path, *, replace: bool = False,
            dry_run: bool = False, refresh: bool = True, vendor: str = DEFAULT_VENDOR) -> dict[str, Any]:
    source = source.expanduser().resolve()
    destination = destination.expanduser()
    if destination.is_symlink():
        raise FontManagerError("Destination must not be a symbolic link")
    fonts = _scan(source)
    if dry_run:
        old = _manifest(destination, vendor) if destination.exists() else {"files": []}
        owned = {r["filename"]: r for r in old["files"]}
        plan = []
        for font in fonts:
            target = destination / font.name
            digest = sha256_file(font)
            record = owned.get(font.name)
            if target.exists():
                if not record or not target.is_file() or target.is_symlink():
                    raise FontManagerError(f"Refusing to overwrite unmanaged file: {font.name}")
                if sha256_file(target) != record["sha256"]:
                    raise FontManagerError(f"Managed font was edited outside the manager: {font.name}")
                if sha256_file(target) != digest and not replace:
                    raise FontManagerError(f"{font.name} exists; use replace")
            plan.append({"filename": font.name, "action": "replace" if target.exists() and digest != sha256_file(target)
                         else ("unchanged" if target.exists() else "install"), "sha256": digest})
        return {"dry_run": True, "destination": str(destination), "planned": plan}

    destination.mkdir(parents=True, exist_ok=True)
    if destination.is_symlink():
        raise FontManagerError("Destination must not be a symbolic link")
    lock_fd = _lock(destination)
    stage = Path(tempfile.mkdtemp(prefix=".font-stage-", dir=destination))
    backups: dict[str, Path] = {}
    changed: list[str] = []
    manifest_path = destination / MANIFEST
    manifest_before = manifest_path.read_bytes() if manifest_path.is_file() else None
    windows_created: list[str] = []
    try:
        os.write(lock_fd, f"pid={os.getpid()} time={int(time.time())}\n".encode())
        previous = _manifest(destination, vendor)
        owned = {r["filename"]: r for r in previous["files"]}
        plan: list[dict[str, Any]] = []
        for font in fonts:
            target = destination / font.name
            digest = sha256_file(font)
            record = owned.get(font.name)
            if target.exists():
                if not record or not target.is_file() or target.is_symlink():
                    raise FontManagerError(f"Refusing to overwrite unmanaged file: {font.name}")
                if sha256_file(target) != record["sha256"]:
                    raise FontManagerError(f"Managed font was edited outside the manager: {font.name}")
                if digest != record["sha256"] and not replace:
                    raise FontManagerError(f"{font.name} exists; use replace")
            plan.append({"source": font, "filename": font.name, "sha256": digest,
                         "action": "replace" if target.exists() and digest != sha256_file(target)
                         else ("unchanged" if target.exists() else "install")})

        staged: dict[str, Path] = {}
        for item in plan:
            if item["action"] == "unchanged":
                continue
            tmp = stage / item["filename"]
            shutil.copyfile(item["source"], tmp)
            if sha256_file(tmp) != item["sha256"]:
                raise FontManagerError(f"SHA-256 mismatch after copying {item['filename']}")
            staged[item["filename"]] = tmp

        for filename, tmp in staged.items():
            target = destination / filename
            if target.exists():
                backup = stage / (filename + ".backup")
                os.replace(target, backup)
                backups[filename] = backup
            os.replace(tmp, target)
            changed.append(filename)

        records = {r["filename"]: r for r in previous["files"]}
        for item in plan:
            name = item["filename"]
            records[name] = {"filename": name, "sha256": item["sha256"],
                             "size_bytes": (destination / name).stat().st_size,
                             "registry_value": _registry_name(Path(name))}
        data = {"schema_version": 1, "vendor": vendor,
                "files": [records[k] for k in sorted(records)],
                "updated_at_unix": int(time.time())}
        _write_manifest(destination, data)
        windows_created = _register_windows(destination, [x["filename"] for x in plan])
        if refresh:
            _refresh(destination)
        return {"dry_run": False, "destination": str(destination),
                "installed": [x["filename"] for x in plan if x["action"] == "install"],
                "replaced": [x["filename"] for x in plan if x["action"] == "replace"],
                "unchanged": [x["filename"] for x in plan if x["action"] == "unchanged"],
                "manifest": str(manifest_path)}
    except Exception:
        if windows_created:
            import winreg  # type: ignore[import-not-found]
            key = winreg.OpenKey(winreg.HKEY_CURRENT_USER,
                r"Software\Microsoft\Windows NT\CurrentVersion\Fonts", 0, winreg.KEY_SET_VALUE)
            try:
                for name in windows_created:
                    try:
                        winreg.DeleteValue(key, name)
                    except FileNotFoundError:
                        pass
            finally:
                winreg.CloseKey(key)
        if manifest_before is None:
            manifest_path.unlink(missing_ok=True)
        else:
            restore = destination / (MANIFEST + ".restore")
            restore.write_bytes(manifest_before)
            os.replace(restore, manifest_path)
        for filename in reversed(changed):
            (destination / filename).unlink(missing_ok=True)
        for filename, backup in backups.items():
            os.replace(backup, destination / filename)
        raise
    finally:
        shutil.rmtree(stage, ignore_errors=True)
        os.close(lock_fd)
        (destination / LOCK).unlink(missing_ok=True)


def uninstall(destination: Path, *, dry_run: bool = False,
              refresh: bool = True, vendor: str = DEFAULT_VENDOR) -> dict[str, Any]:
    destination = destination.expanduser()
    if destination.is_symlink():
        raise FontManagerError("Destination must not be a symbolic link")
    if not destination.exists():
        return {"removed": [], "protected": [], "destination": str(destination)}
    lock_fd = _lock(destination)
    try:
        data = _manifest(destination, vendor)
        removable, protected = [], []
        for record in data["files"]:
            target = destination / record["filename"]
            if target.is_file() and not target.is_symlink() and sha256_file(target) == record["sha256"]:
                removable.append(record)
            else:
                protected.append(record["filename"])
        if dry_run:
            return {"dry_run": True, "planned_remove": [r["filename"] for r in removable],
                    "protected": protected, "destination": str(destination)}
        _unregister_windows(destination, removable)
        for record in removable:
            (destination / record["filename"]).unlink(missing_ok=True)
        if protected:
            data["files"] = [r for r in data["files"] if r not in removable]
            _write_manifest(destination, data)
        else:
            (destination / MANIFEST).unlink(missing_ok=True)
        if refresh and removable:
            _refresh(destination)
        return {"dry_run": False, "removed": [r["filename"] for r in removable],
                "protected": protected, "destination": str(destination)}
    finally:
        os.close(lock_fd)
        (destination / LOCK).unlink(missing_ok=True)
        try:
            destination.rmdir()
        except OSError:
            pass


def status(destination: Path, vendor: str = DEFAULT_VENDOR) -> dict[str, Any]:
    destination = destination.expanduser()
    if destination.is_symlink():
        raise FontManagerError("Destination must not be a symbolic link")
    if not destination.exists():
        return {"destination": str(destination), "files": []}
    data = _manifest(destination, vendor)
    files = []
    for record in data["files"]:
        target = destination / record["filename"]
        present = target.is_file() and not target.is_symlink()
        actual = sha256_file(target) if present else None
        files.append({"filename": record["filename"], "installed": present,
                      "verified": present and actual == record["sha256"],
                      "sha256": actual})
    return {"destination": str(destination), "files": files}


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Manage current-user DAK/Reaper fonts safely.")
    parser.add_argument("--vendor", default=DEFAULT_VENDOR)
    parser.add_argument("--destination", type=Path, help="Override the platform font directory.")
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("install", "replace"):
        cmd = commands.add_parser(name)
        cmd.add_argument("source", type=Path)
        cmd.add_argument("--dry-run", action="store_true")
    remove = commands.add_parser("uninstall")
    remove.add_argument("--dry-run", action="store_true")
    commands.add_parser("status")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = _parser().parse_args(argv)
    try:
        if (not args.vendor or Path(args.vendor).name != args.vendor
                or args.vendor in {".", ".."} or any(c in args.vendor for c in "\\/\0")):
            raise FontManagerError("Vendor must be one safe directory name")
        destination = args.destination or default_destination(args.vendor)
        if args.command in {"install", "replace"}:
            result = install(args.source, destination, replace=args.command == "replace",
                             dry_run=args.dry_run, vendor=args.vendor)
        elif args.command == "uninstall":
            result = uninstall(destination, dry_run=args.dry_run, vendor=args.vendor)
        else:
            result = status(destination, args.vendor)
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    except (FontManagerError, OSError) as exc:
        print(f"font-manager: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
