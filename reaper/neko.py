"""NEKO: one owner for extension-code composition and arbitrary file joining."""
from __future__ import annotations
import argparse
import hashlib
import os
import re
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Sequence

_PAIR = re.compile(r"[A-Za-z]{2}", re.ASCII)
_CHAIN = re.compile(r"(?:[A-Za-z]{2})+", re.ASCII)
_BASE_NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,127}", re.ASCII)
_MAX_CODE_LENGTH = 64
_DEFAULT_CHUNK_SIZE = 1024 * 1024

class NekoError(ValueError):
    """A filename, extension-code or file-composition operation failed."""

@dataclass(frozen=True, slots=True)
class NekoArtifact:
    output_path: Path
    extension_code: str
    first_extension_code: str
    second_extension_code: str
    source_hashes: tuple[str, str]
    source_bytes: int

def normalize_pair(code: str) -> str:
    if not isinstance(code, str) or _PAIR.fullmatch(code) is None:
        raise NekoError(f"expected exactly two ASCII letters, got {code!r}")
    return code.lower()

def validate_code_chain(code: str) -> str:
    if not isinstance(code, str) or _CHAIN.fullmatch(code) is None:
        raise NekoError(f"invalid role-code chain: {code!r}")
    normalized = code.lower()
    if len(normalized) > _MAX_CODE_LENGTH:
        raise NekoError(f"role-code chain exceeds {_MAX_CODE_LENGTH} letters")
    return normalized

def compose_extension_codes(*codes: str) -> str:
    if len(codes) < 2:
        raise NekoError("composition requires at least two role-code chains")
    normalized = [validate_code_chain(code) for code in codes]
    combined = "".join(normalized)
    if len(combined) > _MAX_CODE_LENGTH:
        raise NekoError(f"role-code chain exceeds {_MAX_CODE_LENGTH} letters")
    return combined

def _extension_text(path: str | os.PathLike[str]) -> str:
    raw_path = os.fspath(path)
    if not isinstance(raw_path, str) or not raw_path:
        raise NekoError("file path must be a non-empty string")
    filename = re.split(r"[/\\]", raw_path)[-1]
    dot = filename.rfind(".")
    if dot <= 0 or dot == len(filename) - 1:
        return ""
    return filename[dot + 1:]

def extension_pair(path: str | os.PathLike[str]) -> str:
    extension = _extension_text(path)
    encoded = bytes(byte + 32 if 65 <= byte <= 90 else byte for byte in extension.encode("utf-8"))
    letters = [
        chr(byte + 32 if 65 <= byte <= 90 else byte)
        for byte in encoded if (65 <= byte <= 90) or (97 <= byte <= 122)
    ]
    if len(letters) >= 2:
        return "".join(letters[:2])
    value = 2166136261
    for byte in encoded:
        value ^= byte
        value = (value * 16777619) & 0xFFFFFFFF
    if len(letters) == 1:
        return letters[0] + chr(ord("a") + value % 26)
    return chr(ord("a") + value % 26) + chr(ord("a") + (value // 26) % 26)

def compose_file_extension(first_path: str | os.PathLike[str], second_path: str | os.PathLike[str]) -> str:
    return compose_extension_codes(extension_pair(first_path), extension_pair(second_path))

def extract_rpr_code(filename: str | os.PathLike[str]) -> str | None:
    raw_path = os.fspath(filename)
    if not isinstance(raw_path, str) or not raw_path:
        return None
    name = re.split(r"[/\\]", raw_path)[-1]
    if not name.lower().endswith(".rpr"):
        return None
    stem = name[:-4]
    base, dot, code = stem.rpartition(".")
    if not dot or not base:
        return None
    try:
        return validate_code_chain(code)
    except NekoError:
        return None

def _safe_output_name(value: str | None) -> str:
    if value is None:
        return "combined"
    if not isinstance(value, str) or _BASE_NAME.fullmatch(value) is None or value in {".", ".."}:
        raise NekoError("output name must be 1..128 ASCII letters, digits, '.', '_' or '-' and start with a letter or digit")
    return value

def _open_regular_file(path: str | os.PathLike[str]) -> Path:
    try:
        candidate = Path(path).expanduser()
        resolved = candidate.resolve(strict=True)
        if not resolved.is_file():
            raise NekoError(f"input is not a regular file: {candidate}")
        return resolved
    except (OSError, RuntimeError, TypeError, ValueError) as error:
        if isinstance(error, NekoError):
            raise
        raise NekoError(f"cannot resolve input file {path!s}: {error}") from error

def compose_files(
    first_path: str | os.PathLike[str],
    second_path: str | os.PathLike[str],
    *,
    output_dir: str | os.PathLike[str] | None = None,
    output_name: str | None = None,
    overwrite: bool = False,
    chunk_size: int = _DEFAULT_CHUNK_SIZE,
    max_bytes: int | None = None,
) -> NekoArtifact:
    """Stream any two distinct files into one byte-exact output in argument order."""
    first = _open_regular_file(first_path)
    second = _open_regular_file(second_path)
    try:
        if os.path.samefile(first, second):
            raise NekoError("the two inputs must be different files")
    except OSError as error:
        raise NekoError(f"cannot compare input file identities: {error}") from error
    if isinstance(chunk_size, bool) or not isinstance(chunk_size, int) or chunk_size < 1:
        raise NekoError("chunk_size must be a positive integer")
    if max_bytes is not None and (
        isinstance(max_bytes, bool) or not isinstance(max_bytes, int) or max_bytes < 0
    ):
        raise NekoError("max_bytes must be a non-negative integer or None")

    first_code, second_code = extension_pair(first), extension_pair(second)
    extension_code = compose_extension_codes(first_code, second_code)
    directory = Path(output_dir).expanduser().resolve() if output_dir is not None else first.parent
    if not directory.is_dir():
        raise NekoError(f"output directory does not exist: {directory}")
    destination = directory / f"{_safe_output_name(output_name)}.{extension_code}"
    for source in (first, second):
        if destination == source:
            raise NekoError("composition output must not overwrite an input")
        if destination.exists():
            try:
                if os.path.samefile(destination, source):
                    raise NekoError("composition output must not refer to an input file")
            except OSError as error:
                raise NekoError(f"cannot compare output and input identities: {error}") from error
    if destination.exists() and not overwrite:
        raise NekoError(f"composition output already exists: {destination}")

    temporary: Path | None = None
    first_hash, second_hash = hashlib.sha256(), hashlib.sha256()
    total_bytes = 0
    try:
        with tempfile.NamedTemporaryFile(mode="wb", prefix=".neko-", suffix=".tmp",
                                         dir=directory, delete=False) as output:
            temporary = Path(output.name)
            for source, digest in ((first, first_hash), (second, second_hash)):
                with source.open("rb") as input_stream:
                    while True:
                        chunk = input_stream.read(chunk_size)
                        if not chunk:
                            break
                        total_bytes += len(chunk)
                        if max_bytes is not None and total_bytes > max_bytes:
                            raise NekoError(f"combined input exceeds the {max_bytes}-byte limit")
                        digest.update(chunk)
                        output.write(chunk)
            output.flush()
            os.fsync(output.fileno())
        if overwrite:
            os.replace(temporary, destination)
            temporary = None
        else:
            os.link(temporary, destination)
        return NekoArtifact(destination, extension_code, first_code, second_code,
                            (first_hash.hexdigest(), second_hash.hexdigest()), total_bytes)
    except FileExistsError as error:
        raise NekoError(f"composition output already exists: {destination}") from error
    except NekoError:
        raise
    except OSError as error:
        raise NekoError(f"cannot create composed file {destination}: {error}") from error
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass

def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-neko",
        description="NEKO — join any two files and compose their two-letter extension codes.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    extension_parser = commands.add_parser("extension", help="show one file's two-letter extension code")
    extension_parser.add_argument("path")
    code_parser = commands.add_parser("combine-extension", help="show the four-letter code for two files")
    code_parser.add_argument("first")
    code_parser.add_argument("second")
    compose_parser = commands.add_parser("compose", help="join two arbitrary files byte-for-byte")
    compose_parser.add_argument("first")
    compose_parser.add_argument("second")
    compose_parser.add_argument("--output-dir", type=Path)
    compose_parser.add_argument("--name", dest="output_name")
    compose_parser.add_argument("--overwrite", action="store_true")
    compose_parser.add_argument("--chunk-size", type=int, default=_DEFAULT_CHUNK_SIZE)
    compose_parser.add_argument("--max-bytes", type=int)
    pack_parser = commands.add_parser("pack", help="create one lossless NEKO v2 container")
    pack_parser.add_argument("first")
    pack_parser.add_argument("second")
    pack_parser.add_argument("-o", "--output", dest="output_path")
    pack_parser.add_argument("--overwrite", action="store_true")
    pack_parser.add_argument("--max-bytes", type=int)

    inspect_parser = commands.add_parser("inspect", help="verify and inspect a NEKO v2 container")
    inspect_parser.add_argument("container")

    verify_parser = commands.add_parser("verify", help="verify a NEKO v2 container and every stream hash")
    verify_parser.add_argument("container")

    unpack_parser = commands.add_parser("unpack", help="verify and extract both original streams")
    unpack_parser.add_argument("container")
    unpack_parser.add_argument("output_directory")
    unpack_parser.add_argument("--overwrite", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.command == "extension":
            print(extension_pair(args.path))
            return 0
        if args.command == "combine-extension":
            print(compose_file_extension(args.first, args.second))
            return 0
        if args.command == "pack":
            from .neko_container import NekoContainerError, pack_files
            info = pack_files(args.first, args.second, args.output_path,
                              overwrite=args.overwrite, max_bytes=args.max_bytes)
            print(f"output={info.path} bytes={info.payload_size} extension=.{info.extension} "
                  f"mode={info.compatibility_mode} sha256={info.container_sha256}")
            return 0
        if args.command in {"inspect", "verify"}:
            from .neko_container import verify_file
            info = verify_file(args.container)
            if args.command == "verify":
                print(f"valid=true streams=2 bytes={info.file_size} sha256={info.container_sha256}")
            else:
                import json
                print(json.dumps(info.to_dict(), ensure_ascii=False, indent=2, sort_keys=True))
            return 0
        if args.command == "unpack":
            from .neko_container import unpack_file
            result = unpack_file(args.container, args.output_directory, overwrite=args.overwrite)
            print(f"output_directory={result['output_directory']}")
            for item in result["files"]:
                print(f"extracted={item}")
            print(f"manifest={result['manifest']}")
            return 0
        artifact = compose_files(args.first, args.second, output_dir=args.output_dir,
            output_name=args.output_name, overwrite=args.overwrite,
            chunk_size=args.chunk_size, max_bytes=args.max_bytes)
        print(f"output={artifact.output_path} bytes={artifact.source_bytes} "
              f"extension=.{artifact.extension_code} first_sha256={artifact.source_hashes[0]} "
              f"second_sha256={artifact.source_hashes[1]}")
        return 0
    except (NekoError, ValueError, OSError) as error:
        parser.exit(1, f"reaper-neko: {error}\n")

if __name__ == "__main__":
    raise SystemExit(main())
