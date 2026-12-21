"""Safe command-line entry point for the canonical Reaper formatter."""

from __future__ import annotations

import argparse
import difflib
import os
from pathlib import Path
import stat
import sys
import tempfile

from .formatter import MAX_SOURCE_CHARS, format_document


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper fmt",
        description="Format a Reaper .rpr source file without changing its tokens.",
    )
    parser.add_argument("source", type=Path, help="Reaper .rpr source file")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="report whether the file is formatted; never write")
    mode.add_argument("--diff", action="store_true", help="print a unified diff; never write")
    parser.add_argument(
        "--indent-width", type=int, default=4,
        help="indentation width from 1 to 8 spaces (default: 4)",
    )
    return parser


def _atomic_replace(path: Path, content: str, mode: int) -> None:
    temporary_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            prefix=f".{path.name}.",
            suffix=".reaper-fmt.tmp",
            dir=path.parent,
            delete=False,
        ) as stream:
            temporary_path = Path(stream.name)
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())

        os.chmod(temporary_path, stat.S_IMODE(mode))
        os.replace(temporary_path, path)
        temporary_path = None
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink()
            except FileNotFoundError:
                pass


def main(argv: list[str] | None = None) -> int:
    arguments = build_parser().parse_args(argv)
    path = arguments.source

    if path.suffix.lower() != ".rpr":
        print("reaper fmt: only canonical .rpr source files are supported", file=sys.stderr)
        return 2
    if path.is_symlink():
        print("reaper fmt: refusing to replace a symbolic link", file=sys.stderr)
        return 2

    try:
        metadata = path.stat()
        if not stat.S_ISREG(metadata.st_mode):
            print("reaper fmt: source must be a regular file", file=sys.stderr)
            return 2
        max_input_bytes = MAX_SOURCE_CHARS * 4
        if metadata.st_size > max_input_bytes:
            raise ValueError(
                f"source exceeds the bounded {max_input_bytes}-byte UTF-8 input limit"
            )
        with path.open("rb") as stream:
            raw_source = stream.read(max_input_bytes + 1)
        if len(raw_source) > max_input_bytes:
            raise ValueError(
                f"source exceeds the bounded {max_input_bytes}-byte UTF-8 input limit"
            )
        source = raw_source.decode("utf-8")
        formatted = format_document(source, indent_width=arguments.indent_width)
    except (OSError, UnicodeError, ValueError) as error:
        print(f"reaper fmt: {error}", file=sys.stderr)
        return 2

    if formatted == source:
        if not arguments.diff:
            print(f"{path}: already formatted")
        return 0

    if arguments.check:
        print(f"{path}: formatting required")
        return 1

    if arguments.diff:
        diff = difflib.unified_diff(
            source.splitlines(keepends=True),
            formatted.splitlines(keepends=True),
            fromfile=str(path),
            tofile=f"{path} (formatted)",
        )
        sys.stdout.writelines(diff)
        return 1

    try:
        _atomic_replace(path, formatted, metadata.st_mode)
    except OSError as error:
        print(f"reaper fmt: cannot replace {path}: {error}", file=sys.stderr)
        return 2

    print(f"{path}: formatted")
    return 0
