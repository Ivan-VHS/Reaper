"""Command line entry point for Reaper Language Platform v2."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

from .core import compile_source
from .environment import Workspace
from .runtime import DEFAULT_EFFECTS, RuntimePolicy, RuntimeSession


def _print_compilation(result, as_json: bool) -> int:
    payload = result.as_dict(include_ast=as_json)
    if as_json:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    else:
        for item in result.diagnostics:
            print(
                f"{item.get('line', 1)}:{item.get('column', 1)}: "
                f"{item.get('severity', 'error')} {item.get('code')}: "
                f"{item.get('message')}"
            )
        print("Reaper Core v2: " + ("PASS" if result.ok else "FAIL"))
    return 0 if result.ok else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-core",
        description="Reaper Language Core v2 developer environment",
    )
    parser.add_argument("--version", action="version", version="Reaper Language Core 2.0.0")
    commands = parser.add_subparsers(dest="command", required=True)

    check = commands.add_parser("check", help="parse, type-check and validate effects")
    check.add_argument("source", type=Path)
    check.add_argument("--json", action="store_true")

    run = commands.add_parser("run", help="check and execute a source file")
    run.add_argument("source", type=Path)
    run.add_argument("--engine", choices=("treewalk", "vm"), default="treewalk")
    run.add_argument("--allow-effect", action="append", dest="effects")
    run.add_argument("--steps", type=int, default=1_000_000)

    formatter = commands.add_parser("format", help="format a source file")
    formatter.add_argument("source", type=Path)
    formatter.add_argument("--write", action="store_true")

    project_check = commands.add_parser("project-check", help="check a workspace entry")
    project_check.add_argument("root", type=Path, nargs="?", default=Path("."))

    project_run = commands.add_parser("project-run", help="run a workspace entry")
    project_run.add_argument("root", type=Path, nargs="?", default=Path("."))

    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "check":
            source = args.source.read_text(encoding="utf-8")
            return _print_compilation(compile_source(source, str(args.source)), args.json)

        if args.command == "run":
            source = args.source.read_text(encoding="utf-8")
            grants = DEFAULT_EFFECTS if args.effects is None else frozenset(args.effects)
            policy = RuntimePolicy(
                allowed_effects=frozenset(grants),
                engine=args.engine,
                max_steps=args.steps,
            )
            RuntimeSession(policy, output=print).execute(source, str(args.source))
            return 0

        if args.command == "format":
            from ..formatter import format_document
            original = args.source.read_text(encoding="utf-8")
            formatted = format_document(original)
            if args.write:
                args.source.write_text(formatted, encoding="utf-8")
            else:
                sys.stdout.write(formatted)
            return 0

        if args.command == "project-check":
            workspace = Workspace.open(args.root)
            return _print_compilation(workspace.check(), False)

        if args.command == "project-run":
            Workspace.open(args.root).run(output=print)
            return 0

    except (OSError, UnicodeError, ValueError, RuntimeError) as error:
        print(f"reaper-core: {error}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
