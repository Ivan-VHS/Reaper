"""Universal, lossless two-stream NEKO v2 container.

The filename suffix is an identity hint only. Payload bytes remain opaque and are
never decoded, executed, or transformed by this module.
"""
from __future__ import annotations

import hashlib
import json
import os
import shutil
import stat
import struct
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any

MAGIC = b"NEKO\x00\x02\x00\x00"
FOOTER_MAGIC = b"NKEND002"
HEADER_SIZE = 96
FOOTER_SIZE = 40
STREAM_COUNT = 2
IO_CHUNK_SIZE = 256 * 1024
MAX_PATH_BYTES = 4096
MAX_NAME_BYTES = 4096
MAX_EXTENSION_BYTES = 4096
MAX_MIME_BYTES = 96
MAX_INDEX_BYTES = 32768
_INDEX_FIXED = 64
_HEADER_CRC_OFFSET = 76
_INDEX_CRC_OFFSET = 72


class NekoContainerError(ValueError):
    """An invalid operation, unsafe path, or corrupt NEKO container."""


@dataclass(frozen=True, slots=True)
class NekoStreamInfo:
    name: str
    extension: str
    mime: str
    offset: int
    size: int
    sha256: str

    def to_dict(self) -> dict[str, Any]:
        return {
            "name": self.name,
            "extension": self.extension,
            "mime": self.mime,
            "offset": self.offset,
            "size": self.size,
            "sha256": self.sha256,
        }


@dataclass(frozen=True, slots=True)
class NekoContainerInfo:
    path: str
    extension: str
    compatibility_mode: str
    file_size: int
    payload_size: int
    index_size: int
    streams: tuple[NekoStreamInfo, NekoStreamInfo]
    container_sha256: str

    def to_dict(self) -> dict[str, Any]:
        return {
            "path": self.path,
            "format": "NEKO",
            "version": "2.0",
            "extension": self.extension,
            "compatibility_mode": self.compatibility_mode,
            "file_size": self.file_size,
            "payload_size": self.payload_size,
            "index_size": self.index_size,
            "container_sha256": self.container_sha256,
            "streams": [stream.to_dict() for stream in self.streams],
        }


def _crc32c(data: bytes) -> int:
    """Castagnoli CRC, reflected polynomial 0x82F63B78."""
    value = 0xFFFFFFFF
    for byte in data:
        value ^= byte
        for _ in range(8):
            value = (value >> 1) ^ (0x82F63B78 if value & 1 else 0)
    return value ^ 0xFFFFFFFF


def _sanitize_extension_part(extension: str | bytes | None) -> bytes:
    if extension is None:
        raw = b""
    elif isinstance(extension, str):
        raw = extension.encode("utf-8", errors="strict")
    elif isinstance(extension, bytes):
        raw = extension
    else:
        raise NekoContainerError("extension must be text, bytes, or None")
    result = bytearray()
    for byte in raw[:MAX_EXTENSION_BYTES]:
        if 65 <= byte <= 90:
            result.append(byte + 32)
        elif 97 <= byte <= 122 or 48 <= byte <= 57 or byte == 95:
            result.append(byte)
        else:
            result.append(95)
        if len(result) == 2:
            break
    while len(result) < 2:
        result.append(95)
    return bytes(result)


def resolve_extension(ext_a: str | bytes | None, ext_b: str | bytes | None) -> str:
    """Return the canonical 2+2 ASCII extension, including underscores for gaps."""
    return (_sanitize_extension_part(ext_a) + _sanitize_extension_part(ext_b)).decode("ascii")


def extension_from_path(path: str | os.PathLike[str]) -> str:
    raw = os.fspath(path)
    if not isinstance(raw, str) or not raw or "\x00" in raw:
        raise NekoContainerError("file path must be non-empty text without NUL")
    filename = raw.replace("\\", "/").rsplit("/", 1)[-1]
    dot = filename.rfind(".")
    if dot < 0 or dot == len(filename) - 1:
        return "__"
    extension = filename[dot + 1:]
    return _sanitize_extension_part(extension).decode("ascii")


def _origin_extension(path: Path) -> str:
    name = path.name
    dot = name.rfind(".")
    if dot < 0 or dot == len(name) - 1:
        return ""
    return name[dot + 1:]


def _safe_leaf_name(name: str) -> bool:
    if not isinstance(name, str) or not name or name in {".", ".."}:
        return False
    if "\x00" in name or "/" in name or "\\" in name:
        return False
    if any(ord(char) < 32 or ord(char) == 127 for char in name):
        return False
    try:
        encoded = name.encode("utf-8", errors="strict")
    except UnicodeEncodeError:
        return False
    return len(encoded) <= MAX_NAME_BYTES


def _input_file(path: str | os.PathLike[str]) -> tuple[Path, os.stat_result]:
    raw = os.fspath(path)
    if not isinstance(raw, str) or not raw or "\x00" in raw:
        raise NekoContainerError("input path must be non-empty text without NUL")
    if len(os.fsencode(raw)) > MAX_PATH_BYTES:
        raise NekoContainerError(f"input path exceeds {MAX_PATH_BYTES} bytes")
    try:
        resolved = Path(raw).expanduser().resolve(strict=True)
        details = resolved.stat()
    except (OSError, RuntimeError, ValueError) as error:
        raise NekoContainerError(f"cannot open input {raw!r}: {error}") from error
    if not stat.S_ISREG(details.st_mode):
        raise NekoContainerError(f"input is not a regular file: {raw}")
    if not _safe_leaf_name(resolved.name):
        raise NekoContainerError(f"input filename is not safe for a NEKO index: {resolved.name!r}")
    return resolved, details


def _mime_hint(path: Path, stream) -> str:
    head = stream.read(64)
    stream.seek(0)
    if head.startswith(b"\x89PNG\r\n\x1a\n"):
        return "image/png"
    if head.startswith(b"\xff\xd8\xff"):
        return "image/jpeg"
    if head.startswith((b"GIF87a", b"GIF89a")):
        return "image/gif"
    if head.startswith(b"RIFF") and head[8:12] == b"WAVE":
        return "audio/wav"
    if head.startswith(b"ID3") or (len(head) >= 2 and head[0] == 0xFF and head[1] & 0xE0 == 0xE0):
        return "audio/mpeg"
    if len(head) >= 12 and head[4:8] == b"ftyp":
        return "video/mp4"
    if head.startswith(b"%PDF-"):
        return "application/pdf"
    if head.startswith(b"PK\x03\x04"):
        return "application/zip"
    if head.startswith(b"\x7fELF"):
        return "application/x-elf"
    if head.startswith(b"MZ"):
        return "application/vnd.microsoft.portable-executable"
    extension = _origin_extension(path).lower()
    # Keep this table in source control: the same input must not produce
    # different container bytes because the host OS has a different MIME database.
    return {
        "jpg": "image/jpeg", "jpeg": "image/jpeg", "png": "image/png",
        "gif": "image/gif", "bmp": "image/bmp", "webp": "image/webp",
        "svg": "image/svg+xml", "tif": "image/tiff", "tiff": "image/tiff",
        "wav": "audio/wav", "mp3": "audio/mpeg", "flac": "audio/flac",
        "ogg": "audio/ogg", "opus": "audio/opus", "aac": "audio/aac",
        "m4a": "audio/mp4", "mp4": "video/mp4", "mkv": "video/x-matroska",
        "avi": "video/x-msvideo", "mov": "video/quicktime", "webm": "video/webm",
        "srt": "text/plain", "txt": "text/plain", "md": "text/markdown",
        "csv": "text/csv", "json": "application/json", "xml": "application/xml",
        "html": "text/html", "htm": "text/html", "css": "text/css",
        "js": "text/javascript", "py": "text/x-python", "c": "text/x-c",
        "h": "text/x-c", "rpr": "text/x-reaper", "yaml": "text/yaml",
        "yml": "text/yaml", "pdf": "application/pdf", "zip": "application/zip",
        "gz": "application/gzip", "tar": "application/x-tar", "wasm": "application/wasm",
        "exe": "application/vnd.microsoft.portable-executable",
        "dll": "application/vnd.microsoft.portable-executable",
    }.get(extension, "application/octet-stream")


def _compatibility_mode(mime_a: str, mime_b: str) -> str:
    a, b = mime_a.split("/", 1)[0], mime_b.split("/", 1)[0]
    if a == "image" and b == "audio":
        return "IMAGE_WITH_AUDIO"
    if a == "video" and b in {"text", "application"}:
        return "VIDEO_WITH_TEXT"
    if a == "audio" and b == "audio":
        return "AUDIO_PAIR"
    if a == "image" and b == "image":
        return "IMAGE_PAIR"
    return "DUAL_INSPECT"


def _encode_index(records: tuple[dict[str, Any], dict[str, Any]]) -> bytes:
    output = bytearray()
    for item in records:
        name = item["name"].encode("utf-8")
        extension = item["extension"].encode("utf-8")
        mime = item["mime"].encode("utf-8")
        if len(name) > MAX_NAME_BYTES or len(extension) > MAX_EXTENSION_BYTES or len(mime) > MAX_MIME_BYTES:
            raise NekoContainerError("metadata field exceeds the NEKO v2 size limit")
        fixed = bytearray(_INDEX_FIXED)
        struct.pack_into("<IIIIQQ", fixed, 0, len(name), len(extension), len(mime), 0,
                         item["offset"], item["size"])
        fixed[32:64] = item["sha256"]
        output.extend(fixed)
        output.extend(name)
        output.extend(extension)
        output.extend(mime)
    if len(output) > MAX_INDEX_BYTES:
        raise NekoContainerError(f"index exceeds {MAX_INDEX_BYTES} bytes")
    return bytes(output)


def _build_header(extension: str, index_size: int, payload_offset: int,
                  payload_size: int, index_crc: int) -> bytes:
    header = bytearray(HEADER_SIZE)
    header[0:8] = MAGIC
    struct.pack_into("<II", header, 8, HEADER_SIZE, 0)
    header[16:20] = extension.encode("ascii")
    struct.pack_into("<I", header, 20, STREAM_COUNT)
    struct.pack_into("<QQQQQQ", header, 24, HEADER_SIZE, index_size,
                     payload_offset, payload_size, 0, 0)
    struct.pack_into("<II", header, _INDEX_CRC_OFFSET, index_crc, 0)
    header[_HEADER_CRC_OFFSET + 4:HEADER_SIZE] = bytes(HEADER_SIZE - (_HEADER_CRC_OFFSET + 4))
    header_crc = _crc32c(bytes(header))
    struct.pack_into("<I", header, _HEADER_CRC_OFFSET, header_crc)
    return bytes(header)


def pack_files(path_a: str | os.PathLike[str], path_b: str | os.PathLike[str],
               output_path: str | os.PathLike[str] | None = None, *,
               overwrite: bool = False, chunk_size: int = IO_CHUNK_SIZE,
               max_bytes: int | None = None) -> NekoContainerInfo:
    """Pack any two files into one deterministic, atomic NEKO container."""
    first, first_stat = _input_file(path_a)
    second, second_stat = _input_file(path_b)
    if isinstance(chunk_size, bool) or not isinstance(chunk_size, int) or chunk_size < 1:
        raise NekoContainerError("chunk_size must be a positive integer")
    if max_bytes is not None and (
        isinstance(max_bytes, bool) or not isinstance(max_bytes, int) or max_bytes < 0
    ):
        raise NekoContainerError("max_bytes must be a non-negative integer or None")
    total_payload = first_stat.st_size + second_stat.st_size
    if total_payload < first_stat.st_size or total_payload > 0xFFFFFFFFFFFFFFFF:
        raise NekoContainerError("input sizes overflow the NEKO v2 size field")
    if max_bytes is not None and total_payload > max_bytes:
        raise NekoContainerError(f"combined input exceeds the {max_bytes}-byte limit")

    ext_a, ext_b = _origin_extension(first), _origin_extension(second)
    extension = resolve_extension(ext_a, ext_b)
    if output_path is None:
        destination = first.parent / f"combined.{extension}"
    else:
        raw_destination = os.fspath(output_path)
        if not isinstance(raw_destination, str) or not raw_destination or "\x00" in raw_destination:
            raise NekoContainerError("output path must be non-empty text without NUL")
        if len(os.fsencode(raw_destination)) > MAX_PATH_BYTES:
            raise NekoContainerError(f"output path exceeds {MAX_PATH_BYTES} bytes")
        destination = Path(raw_destination).expanduser().absolute()
    parent = destination.parent
    if not parent.is_dir():
        raise NekoContainerError(f"output directory does not exist: {parent}")
    destination = parent / destination.name
    if not _safe_leaf_name(destination.name):
        raise NekoContainerError("output filename must be a safe leaf name")
    expected_suffix = f".{extension}"
    if not destination.suffix:
        destination = destination.with_name(destination.name + expected_suffix)
    elif destination.suffix.lower() != expected_suffix:
        raise NekoContainerError(
            f"output filename must use the derived extension {expected_suffix}"
        )
    for source in (first, second):
        try:
            if destination.resolve(strict=False) == source or (
                destination.exists() and os.path.samefile(destination, source)
            ):
                raise NekoContainerError("output must not overwrite either input")
        except OSError as error:
            raise NekoContainerError(f"cannot compare output and input identity: {error}") from error
    if destination.exists() and not overwrite:
        raise NekoContainerError(f"output already exists: {destination}")

    stream_data: list[dict[str, Any]] = []
    with first.open("rb") as stream_a, second.open("rb") as stream_b:
        mime_a = _mime_hint(first, stream_a)
        mime_b = _mime_hint(second, stream_b)
    names = (first.name, second.name)
    origins = (ext_a, ext_b)
    mime_hints = (mime_a, mime_b)
    offsets = (HEADER_SIZE, HEADER_SIZE + _INDEX_FIXED * STREAM_COUNT)
    # Compute metadata lengths first so payload offsets are fixed before streaming.
    skeleton = tuple({
        "name": names[index], "extension": origins[index], "mime": mime_hints[index],
        "offset": 0, "size": (first_stat.st_size, second_stat.st_size)[index],
        "sha256": bytes(32),
    } for index in range(STREAM_COUNT))
    index_size = len(_encode_index(skeleton))
    payload_offset = HEADER_SIZE + index_size
    temp_path: Path | None = None
    try:
        with tempfile.NamedTemporaryFile("w+b", prefix=".neko-", suffix=".tmp",
                                         dir=parent, delete=False) as output:
            temp_path = Path(output.name)
            output.write(bytes(HEADER_SIZE + index_size))
            total_written = 0
            for index, (source, before_stat) in enumerate(((first, first_stat), (second, second_stat))):
                digest = hashlib.sha256()
                source_written = 0
                with source.open("rb") as input_stream:
                    opened_stat = os.fstat(input_stream.fileno())
                    if (opened_stat.st_size, opened_stat.st_mtime_ns, opened_stat.st_ino) != (
                        before_stat.st_size, before_stat.st_mtime_ns, before_stat.st_ino
                    ):
                        raise NekoContainerError(f"input changed before it could be packed: {source}")
                    while True:
                        chunk = input_stream.read(chunk_size)
                        if not chunk:
                            break
                        source_written += len(chunk)
                        total_written += len(chunk)
                        if max_bytes is not None and total_written > max_bytes:
                            raise NekoContainerError(f"combined input exceeds the {max_bytes}-byte limit")
                        digest.update(chunk)
                        output.write(chunk)
                    after_stat = os.fstat(input_stream.fileno())
                    if source_written != before_stat.st_size or (
                        after_stat.st_size, after_stat.st_mtime_ns, after_stat.st_ino
                    ) != (before_stat.st_size, before_stat.st_mtime_ns, before_stat.st_ino):
                        raise NekoContainerError(f"input changed while it was being packed: {source}")
                stream_data.append({
                    "name": names[index],
                    "extension": origins[index],
                    "mime": mime_hints[index],
                    "offset": payload_offset + (0 if index == 0 else first_stat.st_size),
                    "size": source_written,
                    "sha256": digest.digest(),
                })
            if total_written != total_payload:
                raise NekoContainerError("input sizes changed during packing")
            index_bytes = _encode_index((stream_data[0], stream_data[1]))
            header = _build_header(extension, len(index_bytes), payload_offset,
                                   total_payload, _crc32c(index_bytes))
            output.seek(0)
            output.write(header)
            output.write(index_bytes)
            output.flush()
            os.fsync(output.fileno())

            # The footer covers the finalized header, index and both payload streams.
            output.seek(0)
            container_hash = hashlib.sha256()
            remaining = output.seek(0, os.SEEK_END)
            output.seek(0)
            while remaining:
                chunk = output.read(min(chunk_size, remaining))
                if not chunk:
                    raise NekoContainerError("short read while sealing the container")
                container_hash.update(chunk)
                remaining -= len(chunk)
            output.seek(0, os.SEEK_END)
            output.write(container_hash.digest() + FOOTER_MAGIC)
            output.flush()
            os.fsync(output.fileno())

        if overwrite:
            os.replace(temp_path, destination)
            temp_path = None
        else:
            # Hard-link publication is atomic and fails rather than replacing an existing file.
            os.link(temp_path, destination)
        return verify_file(destination)
    except FileExistsError as error:
        raise NekoContainerError(f"output already exists: {destination}") from error
    except NekoContainerError:
        raise
    except OSError as error:
        raise NekoContainerError(f"cannot create NEKO container {destination}: {error}") from error
    finally:
        if temp_path is not None:
            try:
                temp_path.unlink(missing_ok=True)
            except OSError:
                pass


def _read_index(index: bytes) -> tuple[dict[str, Any], dict[str, Any]]:
    records: list[dict[str, Any]] = []
    cursor = 0
    for _ in range(STREAM_COUNT):
        if len(index) - cursor < _INDEX_FIXED:
            raise NekoContainerError("truncated NEKO index record")
        name_length, ext_length, mime_length, flags, offset, size = struct.unpack_from(
            "<IIIIQQ", index, cursor
        )
        digest = index[cursor + 32:cursor + 64]
        cursor += _INDEX_FIXED
        if flags != 0:
            raise NekoContainerError("unsupported flags in NEKO index")
        if (name_length > MAX_NAME_BYTES or ext_length > MAX_EXTENSION_BYTES or
                mime_length > MAX_MIME_BYTES):
            raise NekoContainerError("NEKO index field exceeds its format limit")
        total = name_length + ext_length + mime_length
        if total > len(index) - cursor:
            raise NekoContainerError("NEKO index field lengths exceed the index boundary")
        try:
            name = index[cursor:cursor + name_length].decode("utf-8", errors="strict")
            cursor += name_length
            extension = index[cursor:cursor + ext_length].decode("utf-8", errors="strict")
            cursor += ext_length
            mime = index[cursor:cursor + mime_length].decode("utf-8", errors="strict")
            cursor += mime_length
        except UnicodeDecodeError as error:
            raise NekoContainerError("NEKO index contains invalid UTF-8 metadata") from error
        if not _safe_leaf_name(name):
            raise NekoContainerError("NEKO index contains an unsafe original filename")
        if "\x00" in extension or "\x00" in mime:
            raise NekoContainerError("NEKO index contains NUL metadata")
        records.append({
            "name": name, "extension": extension, "mime": mime,
            "offset": offset, "size": size, "sha256": digest,
        })
    if cursor != len(index):
        raise NekoContainerError("unexpected trailing bytes in NEKO index")
    return records[0], records[1]


def verify_file(container_path: str | os.PathLike[str],
                chunk_size: int = IO_CHUNK_SIZE) -> NekoContainerInfo:
    raw = os.fspath(container_path)
    if not isinstance(raw, str) or not raw or "\x00" in raw:
        raise NekoContainerError("container path must be non-empty text without NUL")
    if isinstance(chunk_size, bool) or not isinstance(chunk_size, int) or chunk_size < 1:
        raise NekoContainerError("chunk_size must be a positive integer")
    try:
        path = Path(raw).expanduser().resolve(strict=True)
        if not path.is_file():
            raise NekoContainerError(f"container is not a regular file: {raw}")
        file_size = path.stat().st_size
        if file_size < HEADER_SIZE + FOOTER_SIZE:
            raise NekoContainerError("file is too small to be a NEKO container")
        with path.open("rb") as stream:
            header = stream.read(HEADER_SIZE)
            if len(header) != HEADER_SIZE or header[:8] != MAGIC:
                raise NekoContainerError("NEKO magic/version mismatch")
            header_size, flags = struct.unpack_from("<II", header, 8)
            extension_bytes = header[16:20]
            stream_count = struct.unpack_from("<I", header, 20)[0]
            index_offset, index_size, payload_offset, payload_size, meta_offset, meta_size = struct.unpack_from(
                "<QQQQQQ", header, 24
            )
            index_crc, header_crc = struct.unpack_from("<II", header, 72)
            check_header = bytearray(header)
            struct.pack_into("<I", check_header, _HEADER_CRC_OFFSET, 0)
            if _crc32c(bytes(check_header)) != header_crc:
                raise NekoContainerError("NEKO header CRC32C mismatch")
            if header_size != HEADER_SIZE or flags != 0 or stream_count != STREAM_COUNT:
                raise NekoContainerError("unsupported NEKO header configuration")
            try:
                extension = extension_bytes.decode("ascii")
            except UnicodeDecodeError as error:
                raise NekoContainerError("NEKO derived extension is not ASCII") from error
            if len(extension) != 4 or any(char not in "abcdefghijklmnopqrstuvwxyz0123456789_" for char in extension):
                raise NekoContainerError("NEKO derived extension is not canonical")
            if index_offset != HEADER_SIZE or index_size > MAX_INDEX_BYTES:
                raise NekoContainerError("NEKO index offset or size is invalid")
            if payload_offset != index_offset + index_size or meta_offset != 0 or meta_size != 0:
                raise NekoContainerError("NEKO section offsets are inconsistent")
            if payload_size > 0xFFFFFFFFFFFFFFFF - payload_offset:
                raise NekoContainerError("NEKO payload offset overflows")
            if payload_offset + payload_size + FOOTER_SIZE != file_size:
                raise NekoContainerError("NEKO payload/footer boundaries do not match file size")
            index = stream.read(index_size)
            if len(index) != index_size or _crc32c(index) != index_crc:
                raise NekoContainerError("NEKO index CRC32C mismatch")
            first, second = _read_index(index)
            if first["offset"] != payload_offset:
                raise NekoContainerError("NEKO stream A offset is invalid")
            if first["size"] > payload_size or second["offset"] != first["offset"] + first["size"]:
                raise NekoContainerError("NEKO stream B offset overlaps or leaves a gap")
            if second["size"] != payload_size - first["size"]:
                raise NekoContainerError("NEKO stream sizes do not cover the payload")
            expected_extension = resolve_extension(first["extension"], second["extension"])
            if expected_extension != extension:
                raise NekoContainerError("NEKO derived extension does not match source metadata")

            streams: list[NekoStreamInfo] = []
            for record in (first, second):
                stream.seek(record["offset"])
                digest = hashlib.sha256()
                remaining = record["size"]
                while remaining:
                    chunk = stream.read(min(chunk_size, remaining))
                    if not chunk:
                        raise NekoContainerError("truncated NEKO payload")
                    digest.update(chunk)
                    remaining -= len(chunk)
                if digest.digest() != record["sha256"]:
                    raise NekoContainerError(f"SHA-256 mismatch for stream {record['name']!r}")
                streams.append(NekoStreamInfo(
                    record["name"], record["extension"], record["mime"], record["offset"],
                    record["size"], record["sha256"].hex()
                ))

            stream.seek(0)
            container_hash = hashlib.sha256()
            remaining = file_size - FOOTER_SIZE
            while remaining:
                chunk = stream.read(min(chunk_size, remaining))
                if not chunk:
                    raise NekoContainerError("truncated NEKO container while checking footer")
                container_hash.update(chunk)
                remaining -= len(chunk)
            footer = stream.read(FOOTER_SIZE)
            if len(footer) != FOOTER_SIZE or footer[32:] != FOOTER_MAGIC:
                raise NekoContainerError("NEKO footer marker mismatch")
            if container_hash.digest() != footer[:32]:
                raise NekoContainerError("NEKO full-container SHA-256 mismatch")

        return NekoContainerInfo(
            str(path), extension,
            _compatibility_mode(streams[0].mime, streams[1].mime),
            file_size, payload_size, index_size, (streams[0], streams[1]),
            container_hash.hexdigest(),
        )
    except NekoContainerError:
        raise
    except (OSError, OverflowError, struct.error, ValueError) as error:
        raise NekoContainerError(f"cannot verify NEKO container: {error}") from error


def inspect_file(container_path: str | os.PathLike[str]) -> dict[str, Any]:
    """Return a bounded, fully verified structural report."""
    return verify_file(container_path).to_dict()


def unpack_file(container_path: str | os.PathLike[str],
                output_directory: str | os.PathLike[str], *,
                overwrite: bool = False,
                chunk_size: int = IO_CHUNK_SIZE) -> dict[str, Any]:
    """Verify then atomically extract both source streams into a new directory."""
    info = verify_file(container_path, chunk_size=chunk_size)
    raw_target = os.fspath(output_directory)
    if not isinstance(raw_target, str) or not raw_target or "\x00" in raw_target:
        raise NekoContainerError("output directory must be non-empty text without NUL")
    destination = Path(raw_target).expanduser().absolute()
    parent = destination.parent
    if not parent.is_dir():
        raise NekoContainerError(f"output parent directory does not exist: {parent}")
    if destination.exists() and not overwrite:
        raise NekoContainerError(f"output directory already exists: {destination}")
    if destination.exists() and not destination.is_dir():
        raise NekoContainerError("output directory target exists and is not a directory")

    staging = Path(tempfile.mkdtemp(prefix=".neko-unpack-", dir=parent))
    outputs: list[str] = []
    try:
        with Path(info.path).open("rb") as source:
            for index, item in enumerate(info.streams):
                safe_name = item.name.replace("\\", "/").rsplit("/", 1)[-1]
                if not _safe_leaf_name(safe_name):
                    raise NekoContainerError("unsafe stream filename during extraction")
                output_name = f"stream_{index}_{safe_name}"
                target = staging / output_name
                digest = hashlib.sha256()
                source.seek(item.offset)
                remaining = item.size
                with target.open("xb") as output:
                    while remaining:
                        chunk = source.read(min(chunk_size, remaining))
                        if not chunk:
                            raise NekoContainerError("truncated stream during extraction")
                        output.write(chunk)
                        digest.update(chunk)
                        remaining -= len(chunk)
                    output.flush()
                    os.fsync(output.fileno())
                if digest.hexdigest() != item.sha256:
                    raise NekoContainerError(f"stream hash mismatch during extraction: {item.name}")
                outputs.append(output_name)
        manifest = {
            "format": "NEKO",
            "version": "2.0",
            "extension": info.extension,
            "container_sha256": info.container_sha256,
            "files": outputs,
        }
        manifest_path = staging / "neko-manifest.json"
        with manifest_path.open("x", encoding="utf-8", newline="\n") as manifest_file:
            json.dump(manifest, manifest_file, ensure_ascii=False, sort_keys=True, indent=2)
            manifest_file.write("\n")
            manifest_file.flush()
            os.fsync(manifest_file.fileno())
        if destination.exists():
            # Overwrite is an explicit directory replacement, never an in-place merge.
            backup = parent / (destination.name + ".neko-backup")
            if backup.exists():
                raise NekoContainerError(f"refusing to replace existing backup path: {backup}")
            os.replace(destination, backup)
            try:
                os.replace(staging, destination)
                staging = None  # type: ignore[assignment]
                shutil.rmtree(backup)
            except OSError:
                if not destination.exists() and backup.exists():
                    os.replace(backup, destination)
                raise
        else:
            os.replace(staging, destination)
            staging = None  # type: ignore[assignment]
        return {
            "output_directory": str(destination),
            "files": [str(destination / name) for name in outputs],
            "manifest": str(destination / "neko-manifest.json"),
            "container_sha256": info.container_sha256,
        }
    except NekoContainerError:
        raise
    except OSError as error:
        raise NekoContainerError(f"cannot extract NEKO container: {error}") from error
    finally:
        if staging is not None:
            shutil.rmtree(staging, ignore_errors=True)
