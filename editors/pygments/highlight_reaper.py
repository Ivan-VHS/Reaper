"""Render Reaper source in the MORA terminal palette."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys

from pygments import highlight
from pygments.formatters import Terminal256Formatter

from reaper_lexer import ReaperMoraDarkStyle, ReaperMoraLexer, ReaperMoraLightStyle


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="UTF-8 Reaper source file (.rpr or .most)")
    parser.add_argument("--theme", choices=("dark", "light"), default="dark")
    args = parser.parse_args()
    try:
        source = args.source.read_text(encoding="utf-8")
    except OSError as error:
        parser.error(f"cannot read {args.source}: {error}")
    except UnicodeError as error:
        parser.error(f"{args.source} is not valid UTF-8: {error}")

    selected_style = ReaperMoraLightStyle if args.theme == "light" else ReaperMoraDarkStyle
    sys.stdout.write(highlight(
        source,
        ReaperMoraLexer(),
        Terminal256Formatter(style=selected_style),
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
