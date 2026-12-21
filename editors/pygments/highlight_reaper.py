"""Render a Reaper .rpr file with the Ghost & Cable terminal palette."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys

from pygments import highlight
from pygments.formatters import Terminal256Formatter

from reaper_lexer import ReaperGhostCableLexer, ReaperGhostCableStyle


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="UTF-8 Reaper source file (.rpr)")
    args = parser.parse_args()
    try:
        source = args.source.read_text(encoding="utf-8")
    except OSError as error:
        parser.error(f"cannot read {args.source}: {error}")
    except UnicodeError as error:
        parser.error(f"{args.source} is not valid UTF-8: {error}")

    sys.stdout.write(highlight(
        source,
        ReaperGhostCableLexer(),
        Terminal256Formatter(style=ReaperGhostCableStyle),
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
