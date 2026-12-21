#!/usr/bin/env python3
"""Install the centrally published VHS Type Foundry 150 package.

The DAK release ZIP is published after the central DAK pull request is merged
and its Build VHS Type Foundry workflow completes.
"""
from __future__ import annotations

import argparse
import io
import json
import sys
import urllib.error
import urllib.request
import zipfile
from pathlib import Path, PurePosixPath

PACKAGE_URL = (
    "https://raw.githubusercontent.com/Ivan-VHS/DAK/main/"
    "assets/type-foundry/VHS-Type-Foundry-150.zip"
)
USER_AGENT = "VHS-Type-Foundry-Installer/1.0"


def safe_member_path(root: Path, member_name: str) -> Path:
    member = PurePosixPath(member_name)
    if member.is_absolute() or ".." in member.parts:
        raise ValueError(f"Unsafe archive member: {member_name}")
    target = (root / Path(*member.parts)).resolve()
    if root.resolve() not in target.parents and target != root.resolve():
        raise ValueError(f"Archive member escapes destination: {member_name}")
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description="Install VHS Type Foundry 150")
    parser.add_argument(
        "--destination",
        type=Path,
        default=Path("assets/type-foundry"),
        help="destination directory (default: assets/type-foundry)",
    )
    args = parser.parse_args()

    request = urllib.request.Request(
        PACKAGE_URL,
        headers={"User-Agent": USER_AGENT, "Accept": "application/zip"},
    )
    try:
        with urllib.request.urlopen(request, timeout=90) as response:
            payload = response.read()
    except urllib.error.HTTPError as exc:
        if exc.code == 404:
            print(
                "The central DAK package is not published yet. Merge "
                "Ivan-VHS/DAK#563 and wait for the Build VHS Type Foundry "
                "workflow to complete, then rerun this command.",
                file=sys.stderr,
            )
            return 2
        print(f"Download failed: HTTP {exc.code}", file=sys.stderr)
        return 2
    except (urllib.error.URLError, TimeoutError) as exc:
        print(f"Download failed: {exc}", file=sys.stderr)
        return 2

    root = args.destination
    try:
        with zipfile.ZipFile(io.BytesIO(payload)) as archive:
            names = archive.namelist()
            catalog_info = next(
                (name for name in names if PurePosixPath(name).name == "catalog.json"),
                None,
            )
            if catalog_info is None:
                raise ValueError("catalog.json is missing from the package")
            catalog = json.loads(archive.read(catalog_info).decode("utf-8"))
            ttf_count = sum(name.lower().endswith(".ttf") for name in names)
            woff2_count = sum(name.lower().endswith(".woff2") for name in names)
            if len(catalog) != 150 or ttf_count != 150 or woff2_count != 150:
                raise ValueError(
                    "Package validation failed: expected 150 catalog entries, "
                    f"150 TTF and 150 WOFF2; got {len(catalog)}, "
                    f"{ttf_count}, {woff2_count}"
                )
            root.mkdir(parents=True, exist_ok=True)
            for name in names:
                target = safe_member_path(root, name)
                if name.endswith("/"):
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(archive.read(name))
    except (zipfile.BadZipFile, UnicodeDecodeError, json.JSONDecodeError, ValueError) as exc:
        print(f"Package validation failed: {exc}", file=sys.stderr)
        return 3

    print(
        f"Installed 150 families (150 TTF + 150 WOFF2) to {root}. "
        "See INTEGRATION.md for web, Qt and Win32 usage."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
