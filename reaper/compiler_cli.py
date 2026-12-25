"""Command-line entry point for the portable Reaper compiler front end."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from .compile_session import compile_session
from .errors import ReaperError


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaperc",
        description="Compile Reaper source into verified portable Quarry IR.",
    )
    parser.add_argument("source", help="path to a .rpr source file")
    parser.add_argument("--optimize", action="store_true", help="fold safe literal expressions")
    parser.add_argument(
        "--allow-type-errors",
        action="store_true",
        help="emit IR with diagnostics instead of rejecting type errors",
    )
    args = parser.parse_args(argv)
    path = Path(args.source)
    try:
        source = path.read_text(encoding="utf-8")
        session = compile_session(
            source,
            str(path),
            strict=not args.allow_type_errors,
            optimize_literals=args.optimize,
        )
        print(json.dumps(session.as_dict(), ensure_ascii=False, sort_keys=True, indent=2))
        return 0
    except (OSError, UnicodeError) as error:
        print(f"reaperc: cannot read {path}: {error}", file=sys.stderr)
        return 2
    except (ReaperError, ValueError) as error:
        print(f"reaperc: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
