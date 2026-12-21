"""Command line interface for Reaper UI/UX Foundry."""
from __future__ import annotations

import argparse
import json
import os
import sys
import tempfile
from pathlib import Path

from .uiux import UiUxError, catalog_summary, load_catalog, load_manifest, mount_tk, render_html, validate_manifest


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper-uiux", description="Build and validate Reaper UI/UX applications")
    commands = parser.add_subparsers(dest="command", required=True)

    catalog = commands.add_parser("catalog", help="inspect the 233-tool integration catalogue")
    catalog.add_argument("--all", action="store_true", help="include every catalogue entry")

    validate = commands.add_parser("validate", help="validate an application manifest")
    validate.add_argument("manifest", help="path to a JSON application manifest")

    preview = commands.add_parser("preview", help="export a self-contained HTML preview")
    preview.add_argument("manifest")
    preview.add_argument("--output", required=True, help="output HTML file")
    preview.add_argument("--theme", help="override the manifest theme")

    run = commands.add_parser("run", help="launch a native Tk/ttk application")
    run.add_argument("manifest")
    run.add_argument("--theme", help="override the manifest theme")
    return parser


def _write_preview(path_text: str, content: str) -> str:
    destination = Path(path_text).expanduser()
    if destination.is_symlink():
        raise UiUxError("preview output must not be a symbolic link")
    if not destination.parent.is_dir():
        raise UiUxError("preview output parent directory must already exist")
    if destination.exists() and destination.is_dir():
        raise UiUxError("preview output path must be a file")

    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{destination.name}.", suffix=".tmp", dir=str(destination.parent)
    )
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, destination)
    except BaseException:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise
    return str(destination.resolve())


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(sys.argv[1:] if argv is None else argv)
    try:
        if args.command == "catalog":
            result = {"summary": catalog_summary(), "tools": load_catalog()} if args.all else catalog_summary()
            print(json.dumps(result, ensure_ascii=False, indent=2))
            return 0

        manifest = load_manifest(args.manifest)
        if args.command == "validate":
            issues = validate_manifest(manifest)
            print(json.dumps({
                "valid": not issues,
                "issue_count": len(issues),
                "issues": issues,
            }, ensure_ascii=False, indent=2))
            return 0 if not issues else 2

        if args.command == "preview":
            destination = _write_preview(args.output, render_html(manifest, args.theme))
            print(json.dumps({"ok": True, "output": destination}, ensure_ascii=False))
            return 0

        if args.command == "run":
            import tkinter as tk
            root = tk.Tk()
            root.title(manifest["name"])
            root.geometry("1120x760")
            mount_tk(root, manifest, theme=args.theme)
            root.mainloop()
            return 0

        parser.error("unsupported UI/UX command")
        return 2
    except (UiUxError, OSError, RuntimeError, ValueError) as error:
        print(json.dumps({"ok": False, "error": str(error)}, ensure_ascii=False), file=sys.stderr)
        return 2
    except Exception as error:
        print(json.dumps({"ok": False, "error": f"native UI launch failed: {error}"}, ensure_ascii=False), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
