"""NEKO v1: verified two-part containers and controlled adapter routing.

The legacy compose API remains byte-exact concatenation. This module adds a
self-describing option for cases where the original file boundaries, names,
metadata and integrity checks must survive composition.
"""
from __future__ import annotations

import hashlib
import os
import re
import shutil
import struct
import tempfile
import uuid
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Sequence

from .neko import (
    NekoError,
    _open_regular_file,
    _safe_output_name,
    compose_extension_codes,
    extension_pair,
)

_MAGIC = b"NEKO\x00\x01\x00\x00"
_VERSION = 1
_FIXED = struct.Struct("<8sII4s6I4Q32s32s3I")
_MAX_NAME_BYTES = 1024
_MAX_EXTENSION_BYTES = 255
_MAX_HEADER_BYTES = 64 * 1024
_MAX_U64 = (1 << 64) - 1
_DEFAULT_CHUNK_SIZE = 1024 * 1024
_CRC32C_POLYNOMIAL = 0x82F63B78


def _make_crc32c_table() -> tuple[int, ...]:
    table: list[int] = []
    for value in range(256):
        current = value
        for _ in range(8):
            current = (current >> 1) ^ (
                _CRC32C_POLYNOMIAL if current & 1 else 0
            )
        table.append(current)
    return tuple(table)


_CRC32C_TABLE = _make_crc32c_table()


def crc32c(data: bytes, previous: int = 0) -> int:
    """Return CRC32C (Castagnoli), supporting incremental updates."""
    value = previous ^ 0xFFFFFFFF
    for byte in data:
        value = _CRC32C_TABLE[(value ^ byte) & 0xFF] ^ (value >> 8)
    return value ^ 0xFFFFFFFF


@dataclass(frozen=True, slots=True)
class NekoPartInfo:
    name: str
    source_extension: str
    extension_pair: str
    size: int
    sha256: str
    crc32c: int
    offset: int


@dataclass(frozen=True, slots=True)
class NekoContainerInfo:
    path: Path
    extension_code: str
    version: int
    parts: tuple[NekoPartInfo, NekoPartInfo]
    total_bytes: int


@dataclass(frozen=True, slots=True)
class NekoUnpackedArtifact:
    directory: Path
    parts: tuple[Path, Path]


@dataclass(frozen=True, slots=True)
class NekoLaunchPlan:
    container: Path
    extension_code: str
    mode: str
    part_names: tuple[str, str]
    requires_host_adapters: bool
    automatic_execution: bool = False


@dataclass(frozen=True, slots=True)
class NekoAdapterResult:
    extension: str
    capability: str
    status: str
    detail: str = ""


@dataclass(frozen=True, slots=True)
class NekoOpenResult:
    plan: NekoLaunchPlan
    unpacked: NekoUnpackedArtifact
    adapters: tuple[NekoAdapterResult, ...]


def _source_extension(name: str) -> str:
    dot = name.rfind(".")
    if dot <= 0 or dot == len(name) - 1:
        return ""
    return name[dot + 1:]


def _safe_source_name(value: str, field: str) -> str:
    if (
        not isinstance(value, str)
        or not value
        or value in {".", ".."}
        or "/" in value
        or "\\" in value
        or ":" in value
        or any(ord(char) < 32 or ord(char) == 127 for char in value)
    ):
        raise NekoError(f"container {field} is not a safe basename")
    try:
        encoded = value.encode("utf-8")
    except UnicodeError as error:
        raise NekoError(f"container {field} is not valid UTF-8") from error
    if len(encoded) > _MAX_NAME_BYTES:
        raise NekoError(f"container {field} exceeds {_MAX_NAME_BYTES} UTF-8 bytes")
    return value


def _validate_chunk_size(chunk_size: int) -> None:
    if isinstance(chunk_size, bool) or not isinstance(chunk_size, int) or chunk_size < 1:
        raise NekoError("chunk_size must be a positive integer")


def _measure_file(path: Path, chunk_size: int) -> tuple[int, str, int]:
    digest = hashlib.sha256()
    checksum = 0
    size = 0
    with path.open("rb") as stream:
        while True:
            chunk = stream.read(chunk_size)
            if not chunk:
                break
            size += len(chunk)
            if size > _MAX_U64:
                raise NekoError(f"input is too large for NEKO v1: {path}")
            digest.update(chunk)
            checksum = crc32c(chunk, checksum)
    return size, digest.hexdigest(), checksum


def _copy_and_measure(source: Path, output, chunk_size: int) -> tuple[int, str, int]:
    digest = hashlib.sha256()
    checksum = 0
    size = 0
    with source.open("rb") as stream:
        while True:
            chunk = stream.read(chunk_size)
            if not chunk:
                break
            output.write(chunk)
            size += len(chunk)
            digest.update(chunk)
            checksum = crc32c(chunk, checksum)
    return size, digest.hexdigest(), checksum


def _resolve_output_directory(
    output_dir: str | os.PathLike[str] | None,
    default: Path,
) -> Path:
    try:
        directory = (
            Path(output_dir).expanduser().resolve()
            if output_dir is not None else default
        )
    except (OSError, RuntimeError, TypeError, ValueError) as error:
        raise NekoError(f"cannot resolve output directory: {error}") from error
    if not directory.is_dir():
        raise NekoError(f"output directory does not exist: {directory}")
    return directory


def pack_files(
    first_path: str | os.PathLike[str],
    second_path: str | os.PathLike[str],
    *,
    output_dir: str | os.PathLike[str] | None = None,
    output_name: str | None = None,
    overwrite: bool = False,
    chunk_size: int = _DEFAULT_CHUNK_SIZE,
    max_bytes: int | None = None,
) -> NekoContainerInfo:
    """Create a verified, recoverable NEKO v1 container."""
    _validate_chunk_size(chunk_size)
    if max_bytes is not None and (
        isinstance(max_bytes, bool) or not isinstance(max_bytes, int) or max_bytes < 0
    ):
        raise NekoError("max_bytes must be a non-negative integer or None")

    first = _open_regular_file(first_path)
    second = _open_regular_file(second_path)
    try:
        if os.path.samefile(first, second):
            raise NekoError("the two inputs must be different files")
    except OSError as error:
        raise NekoError(f"cannot compare input file identities: {error}") from error

    first_name = _safe_source_name(first.name, "first filename")
    second_name = _safe_source_name(second.name, "second filename")
    first_extension = _source_extension(first_name)
    second_extension = _source_extension(second_name)
    for label, extension in (("first", first_extension), ("second", second_extension)):
        if len(extension.encode("utf-8")) > _MAX_EXTENSION_BYTES:
            raise NekoError(
                f"{label} source extension exceeds {_MAX_EXTENSION_BYTES} UTF-8 bytes"
            )

    first_code = extension_pair(first_name)
    second_code = extension_pair(second_name)
    extension_code = compose_extension_codes(first_code, second_code)
    first_size, first_sha, first_crc = _measure_file(first, chunk_size)
    second_size, second_sha, second_crc = _measure_file(second, chunk_size)
    total_bytes = first_size + second_size
    if total_bytes > _MAX_U64 or (max_bytes is not None and total_bytes > max_bytes):
        raise NekoError("combined input exceeds the configured byte limit")

    metadata = (
        first_name.encode("utf-8")
        + second_name.encode("utf-8")
        + first_extension.encode("utf-8")
        + second_extension.encode("utf-8")
    )
    header_size = _FIXED.size + len(metadata)
    offset_a = header_size
    offset_b = offset_a + first_size
    end_offset = offset_b + second_size
    if header_size > _MAX_HEADER_BYTES or end_offset > _MAX_U64:
        raise NekoError("NEKO v1 header or payload offsets exceed format limits")

    fields = (
        _MAGIC, header_size, _VERSION, extension_code.encode("ascii"),
        0, 2,
        len(first_name.encode("utf-8")), len(second_name.encode("utf-8")),
        len(first_extension.encode("utf-8")), len(second_extension.encode("utf-8")),
        offset_a, first_size, offset_b, second_size,
        bytes.fromhex(first_sha), bytes.fromhex(second_sha),
        first_crc, second_crc, 0,
    )
    header_crc = crc32c(_FIXED.pack(*fields) + metadata)
    fixed_header = _FIXED.pack(*fields[:-1], header_crc)

    directory = _resolve_output_directory(output_dir, first.parent)
    destination = directory / f"{_safe_output_name(output_name)}.{extension_code}"
    for source in (first, second):
        if destination == source:
            raise NekoError("NEKO container output must not overwrite an input")
        if destination.exists():
            try:
                if os.path.samefile(destination, source):
                    raise NekoError("NEKO container output must not refer to an input")
            except OSError as error:
                raise NekoError(f"cannot compare output and input identities: {error}") from error
    if destination.exists() and not overwrite:
        raise NekoError(f"NEKO container already exists: {destination}")

    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb", prefix=".neko-container-", suffix=".tmp",
            dir=directory, delete=False
        ) as output:
            temporary = Path(output.name)
            output.write(fixed_header)
            output.write(metadata)
            for source, expected in (
                (first, (first_size, first_sha, first_crc)),
                (second, (second_size, second_sha, second_crc)),
            ):
                actual = _copy_and_measure(source, output, chunk_size)
                if actual != expected:
                    raise NekoError(f"input changed while packing: {source}")
            output.flush()
            os.fsync(output.fileno())

        if overwrite:
            os.replace(temporary, destination)
            temporary = None
        else:
            os.link(temporary, destination)
        return inspect_container(destination, verify=True, chunk_size=chunk_size)
    except FileExistsError as error:
        raise NekoError(f"NEKO container already exists: {destination}") from error
    except NekoError:
        raise
    except OSError as error:
        raise NekoError(f"cannot publish NEKO container {destination}: {error}") from error
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass


def _read_exact(stream, size: int, description: str) -> bytes:
    value = stream.read(size)
    if len(value) != size:
        raise NekoError(f"truncated NEKO container while reading {description}")
    return value


def _decode_metadata(raw: bytes, description: str) -> str:
    try:
        return raw.decode("utf-8")
    except UnicodeError as error:
        raise NekoError(f"NEKO {description} is not valid UTF-8") from error


def _verify_region(
    stream,
    offset: int,
    size: int,
    expected_sha: str,
    expected_crc: int,
    chunk_size: int,
    description: str,
) -> None:
    stream.seek(offset)
    digest = hashlib.sha256()
    checksum = 0
    remaining = size
    while remaining:
        chunk = stream.read(min(chunk_size, remaining))
        if not chunk:
            raise NekoError(f"truncated NEKO payload: {description}")
        remaining -= len(chunk)
        digest.update(chunk)
        checksum = crc32c(chunk, checksum)
    if digest.hexdigest() != expected_sha or checksum != expected_crc:
        raise NekoError(f"NEKO payload integrity check failed: {description}")


def inspect_container(
    path: str | os.PathLike[str],
    *,
    verify: bool = True,
    chunk_size: int = _DEFAULT_CHUNK_SIZE,
) -> NekoContainerInfo:
    """Validate header, metadata, payload ranges and (optionally) both payload hashes."""
    _validate_chunk_size(chunk_size)
    try:
        container = Path(path).expanduser().resolve(strict=True)
        if not container.is_file():
            raise NekoError(f"NEKO container is not a regular file: {container}")
        file_size = container.stat().st_size
    except (OSError, RuntimeError, TypeError, ValueError) as error:
        if isinstance(error, NekoError):
            raise
        raise NekoError(f"cannot open NEKO container {path!s}: {error}") from error

    with container.open("rb") as stream:
        fixed = _read_exact(stream, _FIXED.size, "fixed header")
        fields = _FIXED.unpack(fixed)
        (
            magic, header_size, version, extension_raw, flags, source_count,
            name_a_len, name_b_len, ext_a_len, ext_b_len,
            offset_a, size_a, offset_b, size_b,
            sha_a_raw, sha_b_raw, crc_a, crc_b, header_crc,
        ) = fields

        if magic != _MAGIC or version != _VERSION:
            raise NekoError("unsupported NEKO container magic or version")
        if flags != 0 or source_count != 2:
            raise NekoError("unsupported NEKO v1 flags or source count")
        if not _FIXED.size <= header_size <= _MAX_HEADER_BYTES:
            raise NekoError("invalid NEKO header size")
        if (
            name_a_len < 1 or name_b_len < 1
            or name_a_len > _MAX_NAME_BYTES or name_b_len > _MAX_NAME_BYTES
            or ext_a_len > _MAX_EXTENSION_BYTES or ext_b_len > _MAX_EXTENSION_BYTES
        ):
            raise NekoError("NEKO metadata length is outside supported bounds")
        metadata_size = name_a_len + name_b_len + ext_a_len + ext_b_len
        if header_size != _FIXED.size + metadata_size:
            raise NekoError("NEKO header size does not match metadata lengths")

        metadata = _read_exact(stream, metadata_size, "metadata")
        fixed_without_crc = _FIXED.pack(*fields[:-1], 0)
        if crc32c(fixed_without_crc + metadata) != header_crc:
            raise NekoError("NEKO header CRC32C check failed")

        cursor = 0
        name_a = _decode_metadata(metadata[cursor:cursor + name_a_len], "first filename")
        cursor += name_a_len
        name_b = _decode_metadata(metadata[cursor:cursor + name_b_len], "second filename")
        cursor += name_b_len
        ext_a = _decode_metadata(metadata[cursor:cursor + ext_a_len], "first extension")
        cursor += ext_a_len
        ext_b = _decode_metadata(metadata[cursor:cursor + ext_b_len], "second extension")
        name_a = _safe_source_name(name_a, "first filename")
        name_b = _safe_source_name(name_b, "second filename")
        if _source_extension(name_a) != ext_a or _source_extension(name_b) != ext_b:
            raise NekoError("NEKO source filename and extension metadata disagree")

        try:
            extension_code = extension_raw.decode("ascii")
        except UnicodeError as error:
            raise NekoError("NEKO extension code is not ASCII") from error
        if re.fullmatch(r"[a-z]{4}", extension_code) is None:
            raise NekoError("NEKO extension code must contain four lowercase ASCII letters")
        expected_code = compose_extension_codes(extension_pair(name_a), extension_pair(name_b))
        if extension_code != expected_code:
            raise NekoError("NEKO extension code does not match source filenames")

        if (
            offset_a != header_size
            or offset_b != offset_a + size_a
            or offset_b > _MAX_U64 - size_b
            or offset_b + size_b != file_size
        ):
            raise NekoError("NEKO payload offsets or sizes are invalid")

        if verify:
            _verify_region(
                stream, offset_a, size_a, sha_a_raw.hex(), crc_a, chunk_size, "part A"
            )
            _verify_region(
                stream, offset_b, size_b, sha_b_raw.hex(), crc_b, chunk_size, "part B"
            )

    part_a = NekoPartInfo(
        name_a, ext_a, extension_pair(name_a), size_a, sha_a_raw.hex(), crc_a, offset_a
    )
    part_b = NekoPartInfo(
        name_b, ext_b, extension_pair(name_b), size_b, sha_b_raw.hex(), crc_b, offset_b
    )
    return NekoContainerInfo(
        container, extension_code, version, (part_a, part_b), size_a + size_b
    )


def _disambiguate_names(
    parts: tuple[NekoPartInfo, NekoPartInfo],
) -> tuple[str, str]:
    if parts[0].name != parts[1].name:
        return parts[0].name, parts[1].name

    def with_marker(name: str, marker: str) -> str:
        dot = name.rfind(".")
        if dot > 0:
            return f"{name[:dot]}.{marker}{name[dot:]}"
        return f"{name}.{marker}"

    return with_marker(parts[0].name, "a"), with_marker(parts[1].name, "b")


def unpack_container(
    path: str | os.PathLike[str],
    *,
    output_dir: str | os.PathLike[str] | None = None,
    overwrite: bool = False,
    chunk_size: int = _DEFAULT_CHUNK_SIZE,
) -> NekoUnpackedArtifact:
    """Verify then publish both original files into one directory atomically."""
    _validate_chunk_size(chunk_size)
    info = inspect_container(path, verify=True, chunk_size=chunk_size)
    try:
        directory = (
            Path(output_dir).expanduser().resolve()
            if output_dir is not None else info.path.parent
        )
        directory.mkdir(parents=True, exist_ok=True)
    except (OSError, RuntimeError, TypeError, ValueError) as error:
        raise NekoError(f"cannot prepare extraction directory: {error}") from error

    base_name = _safe_output_name(info.path.stem)
    destination = directory / base_name
    if destination.exists() and not overwrite:
        raise NekoError(f"NEKO extraction directory already exists: {destination}")
    if destination.exists() and not destination.is_dir():
        raise NekoError(f"NEKO extraction destination is not a directory: {destination}")

    names = _disambiguate_names(info.parts)
    stage = Path(tempfile.mkdtemp(prefix=f".{base_name}.neko-", dir=directory))
    try:
        with info.path.open("rb") as source:
            for part, name in zip(info.parts, names):
                target = stage / name
                digest = hashlib.sha256()
                checksum = 0
                remaining = part.size
                source.seek(part.offset)
                with target.open("xb") as output:
                    while remaining:
                        chunk = source.read(min(chunk_size, remaining))
                        if not chunk:
                            raise NekoError(
                                f"truncated NEKO payload while extracting {part.name}"
                            )
                        output.write(chunk)
                        remaining -= len(chunk)
                        digest.update(chunk)
                        checksum = crc32c(chunk, checksum)
                    output.flush()
                    os.fsync(output.fileno())
                if digest.hexdigest() != part.sha256 or checksum != part.crc32c:
                    raise NekoError(
                        f"NEKO payload integrity check failed while extracting {part.name}"
                    )

        backup: Path | None = None
        if destination.exists():
            backup = directory / f".{base_name}.backup-{uuid.uuid4().hex}"
            os.replace(destination, backup)
        try:
            os.replace(stage, destination)
        except OSError:
            if backup is not None and backup.exists():
                os.replace(backup, destination)
            raise
        if backup is not None:
            shutil.rmtree(backup)
        return NekoUnpackedArtifact(
            destination,
            (destination / names[0], destination / names[1]),
        )
    except NekoError:
        raise
    except OSError as error:
        raise NekoError(f"cannot extract NEKO container {info.path}: {error}") from error
    finally:
        if stage.exists():
            shutil.rmtree(stage, ignore_errors=True)


def plan_launch(info: NekoContainerInfo) -> NekoLaunchPlan:
    """Choose a stable presentation mode without executing payloads."""
    image = {"png", "jpg", "jpeg", "gif", "bmp", "webp", "tif", "tiff"}
    audio = {"wav", "mp3", "flac", "ogg", "opus", "m4a", "aac", "aiff"}
    video = {"mp4", "mkv", "mov", "avi", "webm", "m4v"}
    text = {"txt", "md", "json", "csv", "xml", "yaml", "yml", "rpr", "py", "c", "h"}
    extensions = [part.source_extension.casefold() for part in info.parts]
    extension_set = set(extensions)
    if extension_set & image and extension_set & audio:
        mode = "synchronized-image-audio"
    elif sum(extension in audio for extension in extensions) == 2:
        mode = "dual-audio-inspector"
    elif extension_set & video and extension_set & audio:
        mode = "video-audio-inspector"
    elif extension_set & text:
        mode = "document-and-payload-inspector"
    else:
        mode = "dual-payload-inspector"
    return NekoLaunchPlan(
        info.path, info.extension_code, mode,
        (info.parts[0].name, info.parts[1].name),
        requires_host_adapters=True,
        automatic_execution=False,
    )


class NekoRuntime:
    """Explicit adapter router.

    This registry is a routing boundary, not an operating-system sandbox.
    Trusted host adapters must use Reaper's existing capability authority.
    No module is discovered or executed merely because it is inside a file.
    """

    def __init__(self) -> None:
        self._handlers: dict[
            str, tuple[Callable[[Path, NekoPartInfo], object], str]
        ] = {}

    def register_handler(
        self,
        extension: str,
        handler: Callable[[Path, NekoPartInfo], object],
        *,
        capability: str = "inspect",
    ) -> None:
        if not isinstance(extension, str):
            raise NekoError("adapter extension must be text")
        normalized = extension[1:] if extension.startswith(".") else extension
        normalized = normalized.casefold()
        if re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,254}", normalized, re.ASCII) is None:
            raise NekoError("adapter extension must be a simple ASCII suffix")
        if not callable(handler):
            raise NekoError("adapter handler must be callable")
        if capability not in {"inspect", "execute"}:
            raise NekoError("adapter capability must be 'inspect' or 'execute'")
        if normalized in self._handlers:
            raise NekoError(f"adapter already registered for .{normalized}")
        self._handlers[normalized] = (handler, capability)

    def open(
        self,
        path: str | os.PathLike[str],
        *,
        output_dir: str | os.PathLike[str] | None = None,
        overwrite: bool = False,
        allow_execution: bool = False,
    ) -> NekoOpenResult:
        info = inspect_container(path)
        plan = plan_launch(info)
        unpacked = unpack_container(
            info.path, output_dir=output_dir, overwrite=overwrite
        )
        results: list[NekoAdapterResult] = []
        for part, extracted_path in zip(info.parts, unpacked.parts):
            registered = self._handlers.get(part.source_extension.casefold())
            if registered is None:
                results.append(NekoAdapterResult(
                    part.source_extension, "none", "unhandled",
                    "no adapter is registered; payload was only extracted",
                ))
                continue
            handler, capability = registered
            if capability == "execute" and not allow_execution:
                results.append(NekoAdapterResult(
                    part.source_extension, capability, "blocked",
                    "execution requires an explicit host grant",
                ))
                continue
            try:
                detail = handler(extracted_path, part)
                results.append(NekoAdapterResult(
                    part.source_extension, capability, "handled", str(detail or "")
                ))
            except Exception as error:
                results.append(NekoAdapterResult(
                    part.source_extension, capability, "error", str(error)
                ))
        return NekoOpenResult(plan, unpacked, tuple(results))


def main(argv: Sequence[str] | None = None) -> int:
    import argparse

    parser = argparse.ArgumentParser(
        prog="reaper-neko",
        description="Create, inspect, unpack and route verified NEKO containers.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    extension_parser = commands.add_parser("extension")
    extension_parser.add_argument("path")
    code_parser = commands.add_parser("combine-extension")
    code_parser.add_argument("first")
    code_parser.add_argument("second")
    compose_parser = commands.add_parser("compose")
    compose_parser.add_argument("first")
    compose_parser.add_argument("second")
    compose_parser.add_argument("--output-dir", type=Path)
    compose_parser.add_argument("--name", dest="output_name")
    compose_parser.add_argument("--overwrite", action="store_true")
    compose_parser.add_argument("--chunk-size", type=int, default=_DEFAULT_CHUNK_SIZE)
    compose_parser.add_argument("--max-bytes", type=int)

    pack_parser = commands.add_parser("pack")
    pack_parser.add_argument("first")
    pack_parser.add_argument("second")
    pack_parser.add_argument("--output-dir", type=Path)
    pack_parser.add_argument("--name", dest="output_name")
    pack_parser.add_argument("--overwrite", action="store_true")
    pack_parser.add_argument("--chunk-size", type=int, default=_DEFAULT_CHUNK_SIZE)
    pack_parser.add_argument("--max-bytes", type=int)

    inspect_parser = commands.add_parser("inspect")
    inspect_parser.add_argument("container")
    inspect_parser.add_argument("--metadata-only", action="store_true")

    unpack_parser = commands.add_parser("unpack")
    unpack_parser.add_argument("container")
    unpack_parser.add_argument("--output-dir", type=Path)
    unpack_parser.add_argument("--overwrite", action="store_true")

    open_parser = commands.add_parser("open")
    open_parser.add_argument("container")
    open_parser.add_argument("--output-dir", type=Path)
    open_parser.add_argument("--overwrite", action="store_true")

    catalog_parser = commands.add_parser("catalog")
    catalog_commands = catalog_parser.add_subparsers(dest="catalog_command", required=True)
    catalog_commands.add_parser("validate")
    catalog_list = catalog_commands.add_parser("list")
    catalog_list.add_argument("--category", choices=(
        "core-runtime", "language-adapter", "runtime-domain"
    ))
    catalog_list.add_argument("--json", action="store_true", dest="as_json")
    catalog_show = catalog_commands.add_parser("show")
    catalog_show.add_argument("module_id")
    catalog_show.add_argument("--json", action="store_true", dest="as_json")

    args = parser.parse_args(argv)
    try:
        if args.command == "extension":
            print(extension_pair(args.path))
            return 0
        if args.command == "combine-extension":
            print(compose_extension_codes(extension_pair(args.first), extension_pair(args.second)))
            return 0
        if args.command == "compose":
            from .neko import compose_files
            artifact = compose_files(
                args.first, args.second, output_dir=args.output_dir,
                output_name=args.output_name, overwrite=args.overwrite,
                chunk_size=args.chunk_size, max_bytes=args.max_bytes,
            )
            print(
                f"output={artifact.output_path} bytes={artifact.source_bytes} "
                f"extension=.{artifact.extension_code} "
                f"first_sha256={artifact.source_hashes[0]} "
                f"second_sha256={artifact.source_hashes[1]}"
            )
            return 0
        if args.command == "pack":
            info = pack_files(
                args.first, args.second, output_dir=args.output_dir,
                output_name=args.output_name, overwrite=args.overwrite,
                chunk_size=args.chunk_size, max_bytes=args.max_bytes,
            )
            print(
                f"container={info.path} extension=.{info.extension_code} "
                f"bytes={info.total_bytes} parts=2 version={info.version}"
            )
            return 0
        if args.command == "inspect":
            info = inspect_container(args.container, verify=not args.metadata_only)
            print(
                f"NEKO v{info.version} .{info.extension_code} "
                f"bytes={info.total_bytes} verified={not args.metadata_only}"
            )
            for index, part in enumerate(info.parts):
                print(
                    f"part_{index}={part.name} source_ext=.{part.source_extension} "
                    f"size={part.size} sha256={part.sha256} offset={part.offset}"
                )
            return 0
        if args.command == "unpack":
            artifact = unpack_container(
                args.container, output_dir=args.output_dir, overwrite=args.overwrite
            )
            print(f"directory={artifact.directory}")
            for part in artifact.parts:
                print(f"part={part}")
            return 0
        if args.command == "open":
            result = NekoRuntime().open(
                args.container, output_dir=args.output_dir, overwrite=args.overwrite
            )
            print(
                f"mode={result.plan.mode} automatic_execution="
                f"{str(result.plan.automatic_execution).lower()}"
            )
            for adapter in result.adapters:
                print(
                    f"adapter={adapter.extension or '(none)'} "
                    f"capability={adapter.capability} status={adapter.status}"
                )
            return 0
        if args.command == "catalog":
            from .neko_profiles import NekoProfileRegistry, NekoProfileError

            registry = NekoProfileRegistry.load()
            if args.catalog_command == "validate":
                print(
                    f"NEKO profile catalog: {len(registry.modules)} modules; "
                    f"{len(registry.adapter_modules())} adapter families catalog-only"
                )
                return 0
            if args.catalog_command == "list":
                modules = registry.list_modules(args.category)
                if args.as_json:
                    import json
                    print(json.dumps(
                        [item.as_dict() for item in modules],
                        ensure_ascii=False, indent=2
                    ))
                else:
                    for item in modules:
                        print(f"{item.id:>5} [{item.category}] {item.title}")
                return 0
            module = registry.get(args.module_id)
            if args.as_json:
                import json
                print(json.dumps(module.as_dict(), ensure_ascii=False, indent=2))
            else:
                print(f"{module.title} ({module.id})")
                print(f"Worksheet: {module.sheet}")
                print(f"Category: {module.category}")
                print(f"Vocabulary: {', '.join(module.vocabulary)}")
                print(f"Readiness: {module.adapter_readiness}")
            return 0
    except NekoError as error:
        parser.exit(2, f"reaper-neko: {error}\n")
    except Exception as error:
        if args.command == "catalog":
            parser.exit(2, f"reaper-neko catalog: {error}\n")
        raise
    return 2
