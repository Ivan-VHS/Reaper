"""Build a self-contained IVHS-Installer Python zip application."""
from __future__ import annotations

import argparse
import shutil
import tempfile
import zipapp
from pathlib import Path


def build_zipapp(output: str | Path) -> Path:
    repository_root = Path(__file__).resolve().parents[1]
    source_module = repository_root / "reaper" / "ivhs_installer.py"
    source_catalog = repository_root / "reaper" / "ivhs_installer_catalog.v1.json"
    if not source_module.is_file() or not source_catalog.is_file():
        raise FileNotFoundError("IVHS-Installer module or catalog is missing from the repository")

    target = Path(output).expanduser().resolve()
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ivhs-installer-zipapp-") as temporary:
        stage = Path(temporary)
        package = stage / "reaper"
        package.mkdir()
        (package / "__init__.py").write_text(
            '"""Minimal namespace for the standalone IVHS-Installer bundle."""\n',
            encoding="utf-8",
        )
        shutil.copyfile(source_module, package / "ivhs_installer.py")
        shutil.copyfile(source_catalog, package / "ivhs_installer_catalog.v1.json")
        (stage / "__main__.py").write_text(
            "from reaper.ivhs_installer import main\n"
            "raise SystemExit(main())\n",
            encoding="utf-8",
        )
        zipapp.create_archive(
            stage,
            target=target,
            interpreter="/usr/bin/env python3",
            compressed=True,
        )
    return target


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Build the standalone IVHS-Installer zipapp.")
    parser.add_argument("--output", required=True, help="destination .pyz path")
    args = parser.parse_args(argv)
    output = build_zipapp(args.output)
    print(f"IVHS_INSTALLER_ZIPAPP:{output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
