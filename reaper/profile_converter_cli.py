"""Command-line wrapper for safe Reaper syntax-profile conversion."""
from __future__ import annotations
import argparse
from pathlib import Path
import sys
from .profile_converter import ProfileConversionError, convert_source

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Convert .rpr/.ka using canonical Reaper AST parity")
    parser.add_argument("source")
    parser.add_argument("--target", choices=("reaper", "ka"), required=True)
    parser.add_argument("--output")
    parser.add_argument("--force", action="store_true")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args(argv)
    source_path = Path(args.source)
    try:
        text = source_path.read_text(encoding="utf-8")
        result = convert_source(text, str(source_path), args.target)
        if args.check:
            print(f"OK {result.semantic_sha256} changed_tokens={result.changed_tokens}")
            return 0
        if args.output:
            destination = Path(args.output)
            if destination.exists() and not args.force:
                raise ProfileConversionError(f"refusing to overwrite {destination}; pass --force explicitly")
            destination.parent.mkdir(parents=True, exist_ok=True)
            with destination.open("w", encoding="utf-8", newline="") as handle:
                handle.write(result.converted)
        else:
            sys.stdout.write(result.converted)
        return 0
    except (OSError, UnicodeError, ValueError) as error:
        print(f"profile conversion failed: {error}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
