#!/usr/bin/env python3
"""Check Unicode identifier coverage against every tracked Reaper Markdown file.

This is a corpus conformance check, not a source-code generator: prose stays
prose, while every distinct XID scalar used by the documentation is verified
against the explicit .rpru identifier profile.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MARKDOWN_SUFFIXES = {".md", ".markdown", ".mdx"}
IDENTIFIER_CHUNK_SIZE = 3500


def tracked_markdown_paths(root: Path) -> list[Path]:
    result = subprocess.run(
        ["git", "-C", str(root), "ls-files", "-z"],
        check=False,
        capture_output=True,
    )
    if result.returncode:
        message = result.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"git ls-files failed: {message or result.returncode}")

    paths: list[Path] = []
    for raw_path in result.stdout.split(b"\0"):
        if not raw_path:
            continue
        relative = Path(raw_path.decode("utf-8", errors="strict"))
        if relative.suffix.casefold() in MARKDOWN_SUFFIXES:
            paths.append(root / relative)
    return sorted(paths, key=lambda item: item.as_posix())


def collect_xid_characters(paths: list[Path]) -> tuple[set[str], set[str], set[str]]:
    from reaper.unicode_xid import is_xid_continue, is_xid_start

    all_non_ascii: set[str] = set()
    starts: set[str] = set()
    continues: set[str] = set()
    for path in paths:
        try:
            source = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            raise RuntimeError(f"cannot read Markdown as UTF-8: {path}: {error}") from error
        for character in source:
            if ord(character) < 0x80:
                continue
            all_non_ascii.add(character)
            if is_xid_start(character):
                starts.add(character)
            if is_xid_continue(character):
                continues.add(character)
    return all_non_ascii, starts, continues


def verify_profile_coverage(starts: set[str], continues: set[str]) -> None:
    from reaper.errors import LexError
    from reaper.lexer import tokenize

    # Every observed XID_Start scalar must independently begin an identifier.
    ordered_starts = sorted(starts, key=ord)
    source = "".join(f"make {character}x := 1\n" for character in ordered_starts)
    try:
        tokens = tokenize(source, "markdown-start-corpus.rpru")
    except LexError as error:
        raise RuntimeError(f".rpru rejected a Markdown XID_Start scalar: {error}") from error
    actual_starts = [token.value for token in tokens if token.kind == "IDENT"]
    expected_starts = [character + "x" for character in ordered_starts]
    if actual_starts != expected_starts:
        raise RuntimeError("one or more Markdown XID_Start characters failed .rpru lexing")

    # Every observed XID_Continue scalar must survive inside an identifier.
    ordered_continues = sorted(continues, key=ord)
    for offset in range(0, len(ordered_continues), IDENTIFIER_CHUNK_SIZE):
        chunk = ordered_continues[offset:offset + IDENTIFIER_CHUNK_SIZE]
        identifier = "a" + "".join(chunk)
        try:
            tokens = tokenize(
                f"make {identifier} := 1",
                "markdown-continue-corpus.rpru",
            )
        except LexError as error:
            raise RuntimeError(
                f".rpru rejected a Markdown XID_Continue scalar near offset {offset}: {error}"
            ) from error
        actual = [token.value for token in tokens if token.kind == "IDENT"]
        if actual != [identifier]:
            raise RuntimeError(
                f"Markdown XID_Continue coverage failed in scalar chunk {offset}"
            )

    # The new profile is opt-in: the original .rpr contract stays unchanged.
    try:
        tokenize("make café := 1", "canonical-ascii.rpr")
    except LexError:
        pass
    else:
        raise RuntimeError("canonical .rpr unexpectedly accepted a Unicode identifier")

    for invalid in ("\u0301name", "😀name", "a\u200Bname"):
        try:
            tokenize(f"make {invalid} := 1", "invalid.rpru")
        except LexError:
            continue
        raise RuntimeError(f".rpru unexpectedly accepted a non-XID identifier: {invalid!r}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="Reaper repository root")
    arguments = parser.parse_args()
    root = arguments.root.resolve()

    try:
        paths = tracked_markdown_paths(root)
        if not paths:
            raise RuntimeError(f"no tracked Markdown documents found under {root}")
        all_non_ascii, starts, continues = collect_xid_characters(paths)
        verify_profile_coverage(starts, continues)
    except (RuntimeError, OSError, UnicodeError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1

    print(
        "Markdown Unicode corpus passed: "
        f"documents={len(paths)}, "
        f"non_ascii_scalars={len(all_non_ascii)}, "
        f"xid_start={len(starts)}, "
        f"xid_continue={len(continues)}, "
        "profile=reaper-unicode (.rpru)."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
