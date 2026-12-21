"""Command-line entry point for Reaper source formatting."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from .formatter import format_document
from .style_profiles import list_style_profiles


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-format",
        description="Format Reaper source with a named, semantics-preserving style profile.",
    )
    parser.add_argument("source", nargs="?", type=Path, help="Reaper source file (.rpr or .ka)")
    parser.add_argument(
        "--style",
        choices=tuple(profile.profile_id for profile in list_style_profiles()),
        default="neo-modern",
        help="visual style profile (default: neo-modern)",
    )
    parser.add_argument("--indent-width", type=int, help="override profile indentation width (1-8 spaces)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true", help="write formatted output back to source")
    mode.add_argument("--check", action="store_true", help="exit 1 when the source is not formatted")
    parser.add_argument("--list-styles", action="store_true", help="list available style profiles")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    arguments = parser.parse_args(argv)

    if arguments.list_styles:
        for profile in list_style_profiles():
            print(f"{profile.profile_id:12} {profile.title}: {profile.description}")
            print(f"{'':12} traits: {', '.join(profile.characteristics)}")
        return 0

    if arguments.source is None:
        parser.error("source is required unless --list-styles is used")

    try:
        source = arguments.source.read_text(encoding="utf-8")
        formatted = format_document(
            source,
            indent_width=arguments.indent_width,
            style=arguments.style,
        )
        if arguments.check:
            if formatted != source:
                print(f"reaper-format: {arguments.source} needs formatting", file=sys.stderr)
                return 1
            return 0
        if arguments.write:
            arguments.source.write_text(formatted, encoding="utf-8", newline="\n")
            return 0
        sys.stdout.write(formatted)
        return 0
    except (OSError, UnicodeError, ValueError) as error:
        print(f"reaper-format: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
