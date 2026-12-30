"""Lossless Markdown corpus builder and Reaper-native Unicode index."""
from __future__ import annotations
import argparse, hashlib, json, os, re, sys, tempfile, unicodedata, zipfile
from collections import Counter
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA = "reaper.markdown-corpus.v1"
DEFAULT_DOCUMENTS = 5_088
SUFFIXES = {".md", ".markdown", ".mdown", ".mdx"}
VCS_DIRS = {".git", ".hg", ".svn"}
ARCHIVE, MANIFEST, MODULE = "markdown_documents.zip", "manifest.json", "markdown_corpus.rpr"
MAX_MODULE_BYTES = 1_900_000
LINE_BREAK = re.compile(r"\r\n|\r|\n")


class CorpusError(ValueError):
    """Invalid, incomplete, or unsafe Markdown corpus."""


class CorpusIntegrityError(CorpusError):
    """An existing corpus bundle failed verification."""


def _relative(root: Path, path: Path) -> str:
    name = PurePosixPath(*path.relative_to(root).parts).as_posix()
    if not name or name.startswith("/") or ".." in PurePosixPath(name).parts or "\\" in name:
        raise CorpusError(f"unsafe Markdown path: {path}")
    return name


def _discover(root: Path) -> list[Path]:
    if root.is_symlink() or not root.is_dir():
        raise CorpusError(f"input root must be a real directory: {root}")
    found: list[Path] = []

    def scan_error(error: OSError) -> None:
        raise CorpusError(f"directory scan was incomplete: {error}") from error

    for directory, names, filenames in os.walk(root, topdown=True, followlinks=False, onerror=scan_error):
        current = Path(directory)
        kept: list[str] = []
        for name in sorted(names):
            child = current / name
            if name in VCS_DIRS:
                continue
            if child.is_symlink():
                raise CorpusError(f"symbolic-link directory rejected: {child}")
            kept.append(name)
        names[:] = kept
        for filename in sorted(filenames):
            path = current / filename
            if path.suffix.casefold() not in SUFFIXES:
                continue
            if path.is_symlink() or not path.is_file():
                raise CorpusError(f"Markdown input must be a regular file: {path}")
            found.append(path)
    return sorted(found, key=lambda path: _relative(root, path))


def _letter(char: str) -> bool:
    return unicodedata.category(char)[0] in {"L", "M"}


def _line_count(source: str) -> int:
    return 0 if not source else len(LINE_BREAK.findall(source)) + 1


def _quote(value: str) -> str:
    out = ['"']
    for char in value:
        category = unicodedata.category(char)
        if char == "\\":
            out.append("\\\\")
        elif char == '"':
            out.append('\\"')
        elif char == "\n":
            out.append("\\n")
        elif char == "\r":
            out.append("\\r")
        elif char == "\t":
            out.append("\\t")
        elif category == "Cc":
            raise CorpusError(f"Reaper string cannot encode U+{ord(char):04X}")
        else:
            out.append(char)
    return "".join(out) + '"'


def _scan(root: Path) -> tuple[list[dict[str, Any]], list[dict[str, Any]], int, int]:
    documents: list[dict[str, Any]] = []
    occurrences: Counter[str] = Counter()
    document_frequency: Counter[str] = Counter()
    total_bytes = total_codepoints = 0
    for path in _discover(root):
        relative = _relative(root, path)
        try:
            raw = path.read_bytes()
            source = raw.decode("utf-8", errors="strict")
        except UnicodeDecodeError as error:
            raise CorpusError(f"invalid UTF-8 in {relative} at byte {error.start}") from error
        except OSError as error:
            raise CorpusError(f"cannot read {relative}: {error}") from error
        counts = Counter(char for char in source if _letter(char))
        digest = hashlib.sha256(raw).hexdigest()
        identity = hashlib.sha256(relative.encode("utf-8") + b"\0" + raw).hexdigest()
        documents.append({
            "id": identity, "path": relative, "sha256": digest,
            "byte_count": len(raw), "codepoint_count": len(source),
            "line_count": _line_count(source), "letter_mark_count": sum(counts.values()),
            "unique_letters": len(counts),
        })
        occurrences.update(counts)
        document_frequency.update(counts.keys())
        total_bytes += len(raw)
        total_codepoints += len(source)
    letters = [{
        "character": char, "codepoint": ord(char), "unicode": f"U+{ord(char):04X}",
        "category": unicodedata.category(char), "name": unicodedata.name(char, "UNNAMED"),
        "occurrences": occurrences[char], "documents": document_frequency[char],
    } for char in sorted(occurrences, key=ord)]
    return documents, letters, total_bytes, total_codepoints


def _render_module(documents: list[dict[str, Any]], letters: list[dict[str, Any]],
                   total_bytes: int, total_codepoints: int) -> bytes:
    total_letters = sum(item["occurrences"] for item in letters)
    lines = [
        "# Generated by reaper-markdown-corpus; do not edit.",
        f"# Schema: {SCHEMA}; Unicode database: {unicodedata.unidata_version}.",
        "# Original Markdown bytes are preserved in markdown_documents.zip.",
        'make CORPUS_SCHEMA := "reaper.markdown-corpus.v1"',
        "make CORPUS_DOCUMENTS := [",
    ]
    for index, doc in enumerate(documents):
        row = [_quote(doc["path"]), _quote(doc["id"]), _quote(doc["sha256"]),
               str(doc["byte_count"]), str(doc["codepoint_count"]), str(doc["line_count"]),
               str(doc["letter_mark_count"])]
        lines.append("    [" + ", ".join(row) + "]" + ("," if index + 1 < len(documents) else ""))
    lines.extend(["]", "make CORPUS_LETTERS := ["])
    for index, item in enumerate(letters):
        row = [_quote(item["character"]), str(item["codepoint"]), str(item["occurrences"]),
               str(item["documents"]), _quote(item["category"]), _quote(item["name"])]
        lines.append("    [" + ", ".join(row) + "]" + ("," if index + 1 < len(letters) else ""))
    lines.extend([
        "]", f"make CORPUS_TOTAL_BYTES := {total_bytes}",
        f"make CORPUS_TOTAL_CODEPOINTS := {total_codepoints}",
        f"make CORPUS_TOTAL_LETTERS := {total_letters}", "",
        "export craft document_count() { yield size(CORPUS_DOCUMENTS) }",
        "export craft total_codepoints() { yield CORPUS_TOTAL_CODEPOINTS }",
        "export craft total_letters() { yield CORPUS_TOTAL_LETTERS }",
        "export craft letters() { yield CORPUS_LETTERS }",
        "export craft documents() { yield CORPUS_DOCUMENTS }",
        "export craft letter_frequency(character) {",
        "    when size(character) != 1 { yield 0 }",
        "    each entry in CORPUS_LETTERS { when entry[0] == character { yield entry[2] } }",
        "    yield 0", "}",
        "export craft letter_document_frequency(character) {",
        "    when size(character) != 1 { yield 0 }",
        "    each entry in CORPUS_LETTERS { when entry[0] == character { yield entry[3] } }",
        "    yield 0", "}",
        "export craft letter_info(character) {",
        "    when size(character) != 1 { yield nothing }",
        "    each entry in CORPUS_LETTERS { when entry[0] == character { yield entry } }",
        "    yield nothing", "}",
        "export craft document_by_path(path) {",
        "    each entry in CORPUS_DOCUMENTS { when entry[0] == path { yield entry } }",
        "    yield nothing", "}",
        "export craft corpus_summary() {",
        "    yield {",
        '        "schema": CORPUS_SCHEMA,',
        '        "document_count": size(CORPUS_DOCUMENTS),',
        '        "unique_letters": size(CORPUS_LETTERS),',
        '        "total_letters": CORPUS_TOTAL_LETTERS,',
        '        "total_bytes": CORPUS_TOTAL_BYTES,',
        '        "total_codepoints": CORPUS_TOTAL_CODEPOINTS',
        "    }", "}", "",
    ])
    result = "\n".join(lines).encode("utf-8")
    if len(result) > MAX_MODULE_BYTES:
        raise CorpusError(f"generated .rpr module exceeds {MAX_MODULE_BYTES:,} bytes")
    return result


def _zip_info(name: str) -> zipfile.ZipInfo:
    info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
    info.compress_type = zipfile.ZIP_DEFLATED
    info.create_system = 3
    info.external_attr = (0o100644 & 0xFFFF) << 16
    return info


def build_corpus_bundle(input_root: str | Path, output_dir: str | Path, *,
                        expected_documents: int | None = DEFAULT_DOCUMENTS,
                        force: bool = False) -> dict[str, Any]:
    supplied = Path(input_root)
    if supplied.is_symlink():
        raise CorpusError("input root must not be a symbolic link")
    root = supplied.resolve(strict=True)
    destination = Path(output_dir).resolve()
    if expected_documents is not None and (
        isinstance(expected_documents, bool) or not isinstance(expected_documents, int)
        or expected_documents < 1
    ):
        raise CorpusError("expected_documents must be a positive integer")
    if destination == root or root in destination.parents:
        raise CorpusError("output directory must be outside the input tree")
    documents, letters, total_bytes, total_codepoints = _scan(root)
    if expected_documents is not None and len(documents) != expected_documents:
        raise CorpusError(f"expected exactly {expected_documents:,} Markdown documents, found {len(documents):,}; nothing written")
    if not documents:
        raise CorpusError("no Markdown documents found")
    if [_relative(root, path) for path in _discover(root)] != [doc["path"] for doc in documents]:
        raise CorpusError("Markdown file set changed during scan")
    manifest = {
        "schema": SCHEMA, "expected_document_count": expected_documents,
        "document_count": len(documents), "unicode_database_version": unicodedata.unidata_version,
        "letter_definition": "Unicode General Category L* and M*; exact case-sensitive scalar values",
        "normalization": "none", "total_bytes": total_bytes, "total_codepoints": total_codepoints,
        "total_letter_marks": sum(row["occurrences"] for row in letters),
        "unique_letter_marks": len(letters), "documents": documents, "letters": letters,
    }
    manifest_bytes = (json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8")
    module_bytes = _render_module(documents, letters, total_bytes, total_codepoints)
    destination.mkdir(parents=True, exist_ok=True)
    targets = [destination / name for name in (ARCHIVE, MANIFEST, MODULE)]
    if not force and any(path.exists() for path in targets):
        raise CorpusError("an output artifact already exists; pass --force to replace it")
    with tempfile.TemporaryDirectory(prefix="reaper-corpus-", dir=destination) as temp:
        temp_root = Path(temp)
        temp_archive, temp_manifest, temp_module = (temp_root / ARCHIVE, temp_root / MANIFEST, temp_root / MODULE)
        with zipfile.ZipFile(temp_archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            archive.writestr(_zip_info(MANIFEST), manifest_bytes)
            archive.writestr(_zip_info(MODULE), module_bytes)
            for doc in documents:
                raw = root.joinpath(*PurePosixPath(doc["path"]).parts).read_bytes()
                if hashlib.sha256(raw).hexdigest() != doc["sha256"]:
                    raise CorpusError(f"source changed during build: {doc['path']}")
                archive.writestr(_zip_info(f"documents/{doc['path']}"), raw)
        temp_manifest.write_bytes(manifest_bytes)
        temp_module.write_bytes(module_bytes)
        for temporary, target in zip((temp_archive, temp_manifest, temp_module), targets):
            os.replace(temporary, target)
    return {"document_count": len(documents), "unique_letter_marks": len(letters),
            "total_letter_marks": manifest["total_letter_marks"], "total_bytes": total_bytes,
            "total_codepoints": total_codepoints, "archive": str(targets[0]),
            "manifest": str(targets[1]), "reaper_module": str(targets[2])}


def verify_corpus_bundle(bundle_dir: str | Path, *,
                         expected_documents: int | None = DEFAULT_DOCUMENTS) -> dict[str, Any]:
    root = Path(bundle_dir).resolve(strict=True)
    archive_path, manifest_path, module_path = (root / ARCHIVE, root / MANIFEST, root / MODULE)
    try:
        manifest_bytes = manifest_path.read_bytes()
        manifest = json.loads(manifest_bytes.decode("utf-8", errors="strict"))
        module_bytes = module_path.read_bytes()
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise CorpusIntegrityError(f"cannot read bundle metadata: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("schema") != SCHEMA:
        raise CorpusIntegrityError("unsupported or malformed manifest")
    if manifest.get("unicode_database_version") != unicodedata.unidata_version:
        raise CorpusIntegrityError("Unicode database version differs from the build")
    documents, letters = manifest.get("documents"), manifest.get("letters")
    if not isinstance(documents, list) or not isinstance(letters, list):
        raise CorpusIntegrityError("manifest document and letter tables must be arrays")
    if manifest.get("document_count") != len(documents):
        raise CorpusIntegrityError("manifest document count mismatch")
    if expected_documents is not None and len(documents) != expected_documents:
        raise CorpusIntegrityError(f"expected {expected_documents:,} documents, found {len(documents):,}")
    occurrences: Counter[str] = Counter()
    document_frequency: Counter[str] = Counter()
    total_bytes = total_codepoints = 0
    expected_names, seen = {MANIFEST, MODULE}, set()
    try:
        with zipfile.ZipFile(archive_path) as archive:
            names = archive.namelist()
            if len(names) != len(set(names)):
                raise CorpusIntegrityError("duplicate ZIP member names")
            for doc in documents:
                path = doc.get("path")
                if not isinstance(path, str) or path in seen:
                    raise CorpusIntegrityError(f"invalid or duplicate document path: {path!r}")
                seen.add(path)
                posix = PurePosixPath(path)
                if posix.is_absolute() or ".." in posix.parts or "\\" in path or posix.as_posix() != path or posix.suffix.casefold() not in SUFFIXES:
                    raise CorpusIntegrityError(f"unsafe or unsupported document path: {path}")
                member = f"documents/{path}"
                expected_names.add(member)
                raw = archive.read(member)
                if len(raw) != doc.get("byte_count") or hashlib.sha256(raw).hexdigest() != doc.get("sha256"):
                    raise CorpusIntegrityError(f"size or SHA-256 mismatch: {path}")
                if hashlib.sha256(path.encode("utf-8") + b"\0" + raw).hexdigest() != doc.get("id"):
                    raise CorpusIntegrityError(f"document identity mismatch: {path}")
                try:
                    source = raw.decode("utf-8", errors="strict")
                except UnicodeDecodeError as error:
                    raise CorpusIntegrityError(f"invalid UTF-8 in archived document: {path}") from error
                counts = Counter(char for char in source if _letter(char))
                if (len(source) != doc.get("codepoint_count") or _line_count(source) != doc.get("line_count")
                        or sum(counts.values()) != doc.get("letter_mark_count") or len(counts) != doc.get("unique_letters")):
                    raise CorpusIntegrityError(f"source statistics mismatch: {path}")
                occurrences.update(counts)
                document_frequency.update(counts.keys())
                total_bytes += len(raw)
                total_codepoints += len(source)
            if set(names) != expected_names:
                raise CorpusIntegrityError("ZIP member list differs from manifest")
            if archive.read(MANIFEST) != manifest_bytes:
                raise CorpusIntegrityError("archived and adjacent manifests differ")
            archived_module = archive.read(MODULE)
    except (OSError, zipfile.BadZipFile, KeyError) as error:
        if isinstance(error, CorpusIntegrityError):
            raise
        raise CorpusIntegrityError(f"cannot verify archive: {error}") from error
    rebuilt = [{
        "character": char, "codepoint": ord(char), "unicode": f"U+{ord(char):04X}",
        "category": unicodedata.category(char), "name": unicodedata.name(char, "UNNAMED"),
        "occurrences": occurrences[char], "documents": document_frequency[char],
    } for char in sorted(occurrences, key=ord)]
    if rebuilt != letters:
        raise CorpusIntegrityError("Unicode letter index differs from archived source")
    if total_bytes != manifest.get("total_bytes") or total_codepoints != manifest.get("total_codepoints"):
        raise CorpusIntegrityError("corpus byte or codepoint totals mismatch")
    if sum(occurrences.values()) != manifest.get("total_letter_marks") or len(rebuilt) != manifest.get("unique_letter_marks"):
        raise CorpusIntegrityError("corpus letter totals mismatch")
    expected_module = _render_module(documents, rebuilt, total_bytes, total_codepoints)
    if module_bytes != expected_module or archived_module != expected_module:
        raise CorpusIntegrityError("generated Reaper module does not match source and manifest")
    return {"verified": True, "document_count": len(documents), "unique_letter_marks": len(rebuilt),
            "total_letter_marks": sum(occurrences.values()), "total_bytes": total_bytes,
            "total_codepoints": total_codepoints}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper-markdown-corpus")
    commands = parser.add_subparsers(dest="command", required=True)
    build = commands.add_parser("build")
    build.add_argument("input_root", type=Path)
    build.add_argument("output_dir", type=Path)
    build.add_argument("--expected-documents", type=int, default=DEFAULT_DOCUMENTS)
    build.add_argument("--force", action="store_true")
    verify = commands.add_parser("verify")
    verify.add_argument("bundle_dir", type=Path)
    verify.add_argument("--any-count", action="store_true")
    verify.add_argument("--expected-documents", type=int, default=DEFAULT_DOCUMENTS)
    args = parser.parse_args(argv)
    try:
        if args.command == "build":
            result = build_corpus_bundle(args.input_root, args.output_dir,
                expected_documents=args.expected_documents, force=args.force)
        else:
            result = verify_corpus_bundle(args.bundle_dir,
                expected_documents=None if args.any_count else args.expected_documents)
    except CorpusError as error:
        print(f"reaper-markdown-corpus: error: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
