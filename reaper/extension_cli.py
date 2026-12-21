"""Command line interface for Reaper's multi-level source-extension system."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from .module_extensions import (
    ExtensionError,
    analyze_module,
    build_bundle,
    execute_bundle,
)


def _json_default(value: Any) -> str:
    return repr(value)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper extensions",
        description="Analyze .ne/.ka/.cp modules and synthesize executable composite Reaper source.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    analyze = commands.add_parser("analyze", help="classify source files by AST neurofunction density")
    analyze.add_argument("paths", nargs="+", type=Path)
    analyze.add_argument("--threshold", type=float, default=0.60)

    build = commands.add_parser("build", help="synthesize one executable composite .rpr module")
    build.add_argument("target", type=Path, help="target such as code.neka.rpr or code.necp.rpr")
    build.add_argument("modules", nargs="*", type=Path, help="optional explicit source set; default: target directory")
    build.add_argument("--threshold", type=float, default=0.60)

    run = commands.add_parser("run", help="execute a synthesized bundle entry function")
    run.add_argument("bundle", type=Path)
    run.add_argument("--input", required=True, help="JSON value passed to the bundle entry function")
    run.add_argument("--steps", type=int, default=1_000_000)
    return parser


def main(argv: list[str] | None = None) -> int:
    arguments = sys.argv[1:] if argv is None else argv
    parser = build_parser()
    args = parser.parse_args(arguments)

    try:
        if args.command == "analyze":
            report = [analyze_module(path, args.threshold) for path in args.paths]
            print(json.dumps(report, ensure_ascii=False, indent=2))
            return 0

        if args.command == "build":
            artifact = build_bundle(
                args.target,
                args.modules or None,
                threshold=args.threshold,
                write=True,
            )
            print(json.dumps(artifact.report(), ensure_ascii=False, indent=2))
            return 0

        if args.command == "run":
            if args.steps < 1:
                parser.error("--steps must be positive")
            try:
                input_value = json.loads(args.input)
            except json.JSONDecodeError as error:
                parser.error(f"--input must be valid JSON: {error}")
            result = execute_bundle(args.bundle, input_value, max_steps=args.steps)
            print(json.dumps({"result": result}, ensure_ascii=False, indent=2, default=_json_default))
            return 0
    except (ExtensionError, OSError, UnicodeError, ValueError, TypeError) as error:
        print(f"reaper extensions: {error}", file=sys.stderr)
        return 1

    return 2
