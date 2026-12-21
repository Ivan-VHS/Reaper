"""Convenient command-line entry point for native Reaper builds."""

from __future__ import annotations

import argparse
import os
from pathlib import Path


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper build",
        description="Compile the supported Reaper AOT subset into a native executable.",
        epilog=(
            "Examples:\n"
            "  reaper build app.rpr\n"
            "  reaper build app.rpr --target windows-x64 -o build/app.exe\n"
            "  reaper build app.rpr --target windows-x64 --cc x86_64-w64-mingw32-gcc"
        ),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("source", type=Path, help="Reaper source file (.rpr)")
    parser.add_argument("-o", "--output", type=Path, help="output executable path")
    parser.add_argument(
        "--target",
        choices=("host", "windows-x64"),
        default="host",
        help="host executable or Windows x64 PE32+ executable (MinGW-w64 required)",
    )
    parser.add_argument("--cc", metavar="COMPILER", help="explicit GCC/Clang or MinGW-w64 compiler")
    parser.add_argument(
        "-O", "--optimization",
        choices=("0", "1", "2", "3", "s"),
        default="2",
        help="optimization level (default: 2)",
    )
    parser.add_argument("--syntax", help="explicit Reaper source syntax profile")
    parser.add_argument("--cache-dir", type=Path, help="verified native build cache directory")
    parser.add_argument("--json", action="store_true", help="emit the build result as JSON")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if args.output is not None:
        output = args.output
    elif args.target == "windows-x64" or os.name == "nt":
        output = args.source.with_suffix(".exe")
    else:
        output = args.source.with_suffix("")

    from .cli import main as cli_main

    delegated = [
        str(args.source),
        "--native", str(output),
        "--target", args.target,
        "--optimization", args.optimization,
    ]
    if args.cc is not None:
        delegated.extend(["--cc", args.cc])
    if args.syntax is not None:
        delegated.extend(["--syntax", args.syntax])
    if args.cache_dir is not None:
        delegated.extend(["--cache-dir", str(args.cache_dir)])
    if args.json:
        delegated.append("--json")
    return cli_main(delegated)
