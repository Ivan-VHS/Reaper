"""Executable catalog and verification tools for the Ivan-VHS Reaper federation.

The catalog records source ownership and adapter maturity. Verification proves
that the catalog and checked-in Reaper contract modules are well-formed; it does
not claim that foreign native engines have been rewritten or invoked.
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from pathlib import Path
from typing import Any

from .parser import parse
from .runtime import Interpreter

SCHEMA = "reaper.ecosystem-catalog.v1"
MAX_CATALOG_BYTES = 4 * 1024 * 1024
MAX_SOURCE_BYTES = 2 * 1024 * 1024
EXPECTED_REPOSITORIES = {
    "reaper", "pytyliki", "oplague", "ventusample", "dak",
    "kaskad", "ynifed", "memento", "sam",
}


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise ValueError(f"non-finite JSON value is not permitted: {value}")


def _read_catalog(path: Path) -> dict[str, Any]:
    if path.is_symlink() or not path.is_file():
        raise ValueError(f"catalog must be a regular non-symlink file: {path}")
    if path.stat().st_size > MAX_CATALOG_BYTES:
        raise ValueError(f"catalog exceeds {MAX_CATALOG_BYTES} bytes")
    try:
        value = json.loads(
            path.read_text(encoding="utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except (UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"invalid UTF-8 JSON catalog: {error}") from error
    if not isinstance(value, dict):
        raise ValueError("catalog root must be an object")
    return value


def default_catalog_path() -> Path:
    return Path(__file__).resolve().parent.parent / "ecosystem" / "catalog.v1.json"


def load_catalog(path: str | os.PathLike[str] | None = None) -> dict[str, Any]:
    """Load and structurally validate the versioned ecosystem catalog."""
    catalog_path = Path(path) if path is not None else default_catalog_path()
    data = _read_catalog(catalog_path)
    if data.get("schema") != SCHEMA:
        raise ValueError(f"catalog schema must be {SCHEMA}")
    if data.get("language", {}).get("name") != "Reaper":
        raise ValueError("the ecosystem must use Reaper as its canonical language")
    if data.get("language", {}).get("source_extension") != ".rpr":
        raise ValueError("canonical Reaper source extension must be .rpr")
    repositories = data.get("repositories")
    if not isinstance(repositories, list):
        raise ValueError("catalog.repositories must be a list")

    identifiers: set[str] = set()
    total_files = 0
    total_reaper_sources = 0
    adapter_paths: set[str] = set()
    for entry in repositories:
        if not isinstance(entry, dict):
            raise ValueError("every repository entry must be an object")
        repository_id = entry.get("id")
        if not isinstance(repository_id, str) or not repository_id or repository_id in identifiers:
            raise ValueError(f"invalid or duplicate repository id: {repository_id!r}")
        identifiers.add(repository_id)
        if entry.get("repository") != f"Ivan-VHS/{entry.get('name')}":
            raise ValueError(f"repository identity mismatch for {repository_id}")
        if entry.get("adapter_maturity") not in {"implemented", "partial", "contract-only", "planned"}:
            raise ValueError(f"unknown adapter maturity for {repository_id}")
        count = entry.get("file_count")
        reaper_count = entry.get("reaper_source_count")
        if not isinstance(count, int) or isinstance(count, bool) or count < 0:
            raise ValueError(f"invalid file_count for {repository_id}")
        if not isinstance(reaper_count, int) or isinstance(reaper_count, bool) or not 0 <= reaper_count <= count:
            raise ValueError(f"invalid reaper_source_count for {repository_id}")
        total_files += count
        total_reaper_sources += reaper_count
        adapters = entry.get("adapters")
        if not isinstance(adapters, list) or not adapters:
            raise ValueError(f"repository {repository_id} must declare at least one Reaper adapter")
        for adapter in adapters:
            if not isinstance(adapter, dict):
                raise ValueError(f"invalid adapter entry in {repository_id}")
            module_path = adapter.get("module")
            if not isinstance(module_path, str) or not module_path.endswith(".rpr"):
                raise ValueError(f"adapter module must be a .rpr path in {repository_id}")
            if module_path.startswith("/") or ".." in Path(module_path).parts or "\\" in module_path:
                raise ValueError(f"unsafe adapter module path: {module_path}")
            if module_path in adapter_paths:
                raise ValueError(f"adapter module is assigned more than once: {module_path}")
            adapter_paths.add(module_path)
            if adapter.get("maturity") not in {"implemented", "partial", "contract-only", "planned"}:
                raise ValueError(f"unknown module maturity: {module_path}")
    if identifiers != EXPECTED_REPOSITORIES:
        missing = sorted(EXPECTED_REPOSITORIES - identifiers)
        unexpected = sorted(identifiers - EXPECTED_REPOSITORIES)
        raise ValueError(f"repository set mismatch; missing={missing}, unexpected={unexpected}")
    if data.get("repository_count") != len(repositories):
        raise ValueError("repository_count does not match catalog entries")
    if data.get("total_file_count") != total_files:
        raise ValueError("total_file_count does not match repository file counts")
    if data.get("total_reaper_source_count") != total_reaper_sources:
        raise ValueError("total_reaper_source_count does not match repository .rpr counts")
    return data


def default_catalog_path() -> Path:
    return Path(__file__).resolve().parent.parent / "ecosystem" / "catalog.v1.json"


def verify_modules(catalog: dict[str, Any], root: Path | None = None) -> dict[str, Any]:
    """Parse all catalogued Reaper modules without executing foreign code."""
    project_root = root or default_catalog_path().parent.parent
    verified: list[str] = []
    for entry in catalog["repositories"]:
        for adapter in entry["adapters"]:
            relative = Path(adapter["module"])
            candidate = project_root / relative
            if candidate.is_symlink():
                raise ValueError(f"adapter module cannot be a symbolic link: {relative}")
            path = candidate.resolve()
            try:
                path.relative_to(project_root.resolve())
            except ValueError as error:
                raise ValueError(f"adapter escapes project root: {relative}") from error
            if not path.is_file():
                raise ValueError(f"missing adapter module: {relative}")
            raw = path.read_bytes()
            if len(raw) > MAX_SOURCE_BYTES:
                raise ValueError(f"adapter exceeds {MAX_SOURCE_BYTES} bytes: {relative}")
            source = raw.decode("utf-8")
            parse(source, str(path))
            verified.append(relative.as_posix())
    return {"module_count": len(verified), "modules": verified}


def run_smoke(root: Path | None = None) -> list[str]:
    """Execute the pure Reaper conformance program through the reference runtime."""
    project_root = root or default_catalog_path().parent.parent
    smoke_path = project_root / "ecosystem" / "smoke.rpr"
    if smoke_path.is_symlink() or not smoke_path.is_file():
        raise ValueError(f"missing ecosystem smoke program: {smoke_path}")
    raw = smoke_path.read_bytes()
    if len(raw) > MAX_SOURCE_BYTES:
        raise ValueError("ecosystem smoke program exceeds source size limit")
    output: list[str] = []
    interpreter = Interpreter(output=output.append)
    interpreter.run(raw.decode("utf-8"), filename=str(smoke_path))
    return output


def _render_repository(entry: dict[str, Any]) -> str:
    module_names = ", ".join(adapter["namespace"] for adapter in entry["adapters"])
    return (
        f"{entry['id']:<12} {entry['file_count']:>5} files  "
        f"{entry['reaper_source_count']:>3} .rpr  "
        f"{entry['adapter_maturity']:<13} {module_names}"
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper ecosystem",
        description="Inspect and verify the executable Reaper adapter catalog.",
    )
    parser.add_argument("action", choices=("list", "show", "verify", "smoke"), nargs="?", default="list")
    parser.add_argument("repository", nargs="?", help="repository id for the show action")
    parser.add_argument("--json", action="store_true", help="emit machine-readable JSON")
    args = parser.parse_args(argv)

    try:
        catalog = load_catalog()
        if args.action == "list":
            if args.json:
                print(json.dumps(catalog, ensure_ascii=False, indent=2))
            else:
                print(f"Reaper ecosystem catalog {catalog['version']} — {catalog['repository_count']} repositories")
                print(f"Indexed source files: {catalog['total_file_count']}")
                for entry in catalog["repositories"]:
                    print(_render_repository(entry))
            return 0

        if args.action == "show":
            if not args.repository:
                parser.error("show requires a repository id")
            entry = next((item for item in catalog["repositories"] if item["id"] == args.repository), None)
            if entry is None:
                raise ValueError(f"unknown repository id: {args.repository}")
            print(json.dumps(entry, ensure_ascii=False, indent=2) if args.json else _render_repository(entry))
            return 0

        if args.action == "verify":
            modules = verify_modules(catalog)
            result = {
                "ok": True,
                "schema": SCHEMA,
                "repository_count": catalog["repository_count"],
                "total_file_count": catalog["total_file_count"],
                **modules,
            }
            print(json.dumps(result, ensure_ascii=False, indent=2) if args.json else
                  f"PASS: {result['repository_count']} repositories, {result['total_file_count']} indexed files, {result['module_count']} Reaper modules parsed")
            return 0

        output = run_smoke()
        result = {"ok": True, "output": output}
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json else "\n".join(output))
        return 0
    except (OSError, UnicodeError, ValueError, RuntimeError) as error:
        print(f"reaper ecosystem: FAIL: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())