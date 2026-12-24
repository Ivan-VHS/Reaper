"""Integrity receipts for installed IVHS products.

Receipts attest to the current filesystem tree only. They are not signatures,
publisher identity proofs, or a substitute for verifying the downloaded archive.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import stat
import sys
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA = "ivhs.install-receipt.v1"
MAX_FILES = 100_000
MAX_TOTAL_BYTES = 8 * 1024 * 1024 * 1024
CHUNK_SIZE = 1024 * 1024


class ReceiptError(ValueError):
    """Invalid install tree or receipt."""


def _canonical(value: Any) -> bytes:
    return (json.dumps(value, ensure_ascii=False, sort_keys=True,
                       separators=(",", ":"), allow_nan=False) + "\n").encode("utf-8")


def _safe_relative(value: str) -> str:
    if not isinstance(value, str) or not value or "\\" in value or ":" in value:
        raise ReceiptError("receipt contains an invalid relative path")
    path = PurePosixPath(value)
    if path.is_absolute() or str(path) != value or any(part in {"", ".", ".."} for part in path.parts):
        raise ReceiptError(f"unsafe receipt path: {value!r}")
    return value


def _hash_file(path: Path) -> tuple[int, str]:
    flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    descriptor = os.open(path, flags)
    digest = hashlib.sha256()
    size = 0
    try:
        metadata = os.fstat(descriptor)
        if not stat.S_ISREG(metadata.st_mode):
            raise ReceiptError(f"not a regular file: {path}")
        while True:
            block = os.read(descriptor, CHUNK_SIZE)
            if not block:
                break
            size += len(block)
            if size > MAX_TOTAL_BYTES:
                raise ReceiptError("installed tree exceeds the receipt size limit")
            digest.update(block)
    finally:
        os.close(descriptor)
    return size, digest.hexdigest()


def inventory_tree(root: str | Path, *, exclude: str | Path | None = None) -> list[dict[str, Any]]:
    original_root = Path(root)
    if original_root.is_symlink():
        raise ReceiptError("installation root must not be a symbolic link")
    base = original_root.resolve(strict=True)
    if not base.is_dir() or base.is_symlink():
        raise ReceiptError("installation root must be a real directory")
    excluded = Path(exclude).absolute() if exclude is not None else None
    files: list[dict[str, Any]] = []
    total = 0

    def visit(directory: Path) -> None:
        nonlocal total
        try:
            entries = sorted(os.scandir(directory), key=lambda item: item.name)
        except OSError as error:
            raise ReceiptError(f"cannot inspect {directory}: {error}") from error
        for entry in entries:
            item_path = Path(entry.path)
            if excluded is not None and item_path.absolute() == excluded:
                continue
            if entry.is_symlink():
                raise ReceiptError(f"symbolic links are not accepted in installed trees: {item_path}")
            if entry.is_dir(follow_symlinks=False):
                visit(item_path)
                continue
            if not entry.is_file(follow_symlinks=False):
                raise ReceiptError(f"special filesystem entry is not accepted: {item_path}")
            relative = item_path.relative_to(base).as_posix()
            _safe_relative(relative)
            size, sha256 = _hash_file(item_path)
            total += size
            if total > MAX_TOTAL_BYTES:
                raise ReceiptError("installed tree exceeds the receipt size limit")
            files.append({"path": relative, "size_bytes": size, "sha256": sha256})
            if len(files) > MAX_FILES:
                raise ReceiptError("installed tree exceeds the file-count limit")

    visit(base)
    return files


def create_receipt(root: str | Path, product_id: str, version: str,
                   destination: str | Path) -> dict[str, Any]:
    if not product_id or len(product_id) > 80 or not version or len(version) > 80:
        raise ReceiptError("product_id and version must be 1..80 characters")
    output = Path(destination).absolute()
    files = inventory_tree(root, exclude=output)
    body = {
        "schema": SCHEMA,
        "product_id": product_id,
        "version": version,
        "file_count": len(files),
        "total_bytes": sum(item["size_bytes"] for item in files),
        "files": files,
    }
    body["inventory_sha256"] = hashlib.sha256(_canonical(files)).hexdigest()
    body["receipt_sha256"] = hashlib.sha256(_canonical(body)).hexdigest()
    output.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_name = tempfile.mkstemp(prefix=f".{output.name}.", suffix=".tmp",
                                                    dir=output.parent)
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(_canonical(body))
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, output)
    except OSError:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise
    return body


def verify_receipt(root: str | Path, receipt_path: str | Path) -> dict[str, Any]:
    try:
        receipt = json.loads(Path(receipt_path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ReceiptError(f"cannot read install receipt: {error}") from error
    if not isinstance(receipt, dict) or receipt.get("schema") != SCHEMA:
        raise ReceiptError(f"receipt schema must be {SCHEMA}")
    files = receipt.get("files")
    if not isinstance(files, list) or len(files) > MAX_FILES:
        raise ReceiptError("receipt file list is invalid or too large")
    seen: set[str] = set()
    for item in files:
        if not isinstance(item, dict) or set(item) != {"path", "size_bytes", "sha256"}:
            raise ReceiptError("receipt contains a malformed file record")
        path = _safe_relative(item["path"])
        if path in seen:
            raise ReceiptError(f"duplicate receipt path: {path}")
        seen.add(path)
        if (not isinstance(item["size_bytes"], int) or isinstance(item["size_bytes"], bool)
                or item["size_bytes"] < 0):
            raise ReceiptError(f"invalid size for {path}")
        if (not isinstance(item["sha256"], str) or len(item["sha256"]) != 64
                or any(char not in "0123456789abcdef" for char in item["sha256"])):
            raise ReceiptError(f"invalid SHA-256 for {path}")
    if hashlib.sha256(_canonical(files)).hexdigest() != receipt.get("inventory_sha256"):
        raise ReceiptError("receipt inventory digest does not match")
    receipt_core = dict(receipt)
    claimed_receipt_hash = receipt_core.pop("receipt_sha256", None)
    if hashlib.sha256(_canonical(receipt_core)).hexdigest() != claimed_receipt_hash:
        raise ReceiptError("receipt digest does not match")
    if receipt.get("file_count") != len(files):
        raise ReceiptError("receipt file_count does not match its inventory")
    if receipt.get("total_bytes") != sum(item["size_bytes"] for item in files):
        raise ReceiptError("receipt total_bytes does not match its inventory")
    actual = inventory_tree(root, exclude=receipt_path)
    expected_by_path = {item["path"]: item for item in files}
    actual_by_path = {item["path"]: item for item in actual}
    missing = sorted(expected_by_path.keys() - actual_by_path.keys())
    added = sorted(actual_by_path.keys() - expected_by_path.keys())
    changed = sorted(path for path in expected_by_path.keys() & actual_by_path.keys()
                     if expected_by_path[path] != actual_by_path[path])
    return {"status": "verified" if not (missing or added or changed) else "drift",
            "missing": missing, "added": added, "changed": changed,
            "checked_files": len(actual)}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    record = sub.add_parser("record")
    record.add_argument("root", type=Path)
    record.add_argument("product_id")
    record.add_argument("version")
    record.add_argument("receipt", type=Path)
    verify = sub.add_parser("verify")
    verify.add_argument("root", type=Path)
    verify.add_argument("receipt", type=Path)
    args = parser.parse_args(argv)
    try:
        result = (create_receipt(args.root, args.product_id, args.version, args.receipt)
                  if args.action == "record" else verify_receipt(args.root, args.receipt))
    except (ReceiptError, OSError) as error:
        print(f"ivhs-install-receipt: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0 if args.action == "record" or result["status"] == "verified" else 3


if __name__ == "__main__":
    raise SystemExit(main())
