"""Safe, in-memory access to Reaper Studio's packaged UI workbench templates."""
from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path, PurePosixPath
import tarfile

CATALOG_SCHEMA = "reaper.ui-workbench-catalog.v1"
CATALOG_VERSION = 1
MAX_TEMPLATES = 32
MAX_ARCHIVE_BYTES = 2_000_000
MAX_ARCHIVE_MEMBERS = MAX_TEMPLATES + 1
MAX_TOTAL_UNCOMPRESSED_BYTES = 16_000_000
MAX_MANIFEST_BYTES = 64_000
MAX_TEMPLATE_BYTES = 1_000_000


class UIWorkbenchCatalogError(ValueError):
    """The UI workbench archive or one of its Reaper designs is invalid."""


@dataclass(frozen=True, slots=True)
class UIWorkbenchTemplate:
    id: str
    name: str
    category: str
    description: str
    source_archive: str
    file: str
    source: str


def _default_archive_path() -> Path:
    return (
        Path(__file__).resolve().parents[1]
        / "examples" / "ui-workbenches" / "ui-workbenches-pack.tar.gz"
    )


def _read_member(archive: tarfile.TarFile, member: tarfile.TarInfo, limit: int) -> bytes:
    if member.size > limit:
        raise UIWorkbenchCatalogError(f"archive member {member.name!r} exceeds its size limit")
    stream = archive.extractfile(member)
    if stream is None:
        raise UIWorkbenchCatalogError(f"cannot read archive member {member.name!r}")
    payload = stream.read(limit + 1)
    if len(payload) > limit:
        raise UIWorkbenchCatalogError(f"archive member {member.name!r} exceeds its size limit")
    return payload


def load_workbench_catalog(
    archive_path: str | Path | None = None,
) -> tuple[UIWorkbenchTemplate, ...]:
    """Read and validate all catalogued Reaper source templates without extraction."""
    path = Path(archive_path) if archive_path is not None else _default_archive_path()
    try:
        if path.stat().st_size > MAX_ARCHIVE_BYTES:
            raise UIWorkbenchCatalogError("workbench archive exceeds the 2 MB limit")
        with tarfile.open(path, mode="r:gz") as archive:
            members = archive.getmembers()
            if not members or len(members) > MAX_ARCHIVE_MEMBERS:
                raise UIWorkbenchCatalogError(
                    f"workbench archive must contain between 1 and {MAX_ARCHIVE_MEMBERS} files"
                )
            total_size = 0
            info_by_name: dict[str, tarfile.TarInfo] = {}
            for member in members:
                member_path = PurePosixPath(member.name)
                if (
                    not member.isfile()
                    or member_path.is_absolute()
                    or member_path.name != member.name
                    or ".." in member_path.parts
                    or "\\" in member.name
                ):
                    raise UIWorkbenchCatalogError("workbench archive contains an unsafe member path or type")
                if member.name in info_by_name:
                    raise UIWorkbenchCatalogError("workbench archive contains duplicate paths")
                total_size += member.size
                if total_size > MAX_TOTAL_UNCOMPRESSED_BYTES:
                    raise UIWorkbenchCatalogError("workbench archive exceeds the uncompressed size limit")
                info_by_name[member.name] = member

            manifest_info = info_by_name.get("manifest.json")
            if manifest_info is None:
                raise UIWorkbenchCatalogError("workbench archive has no manifest.json")
            manifest_bytes = _read_member(archive, manifest_info, MAX_MANIFEST_BYTES)
            manifest = json.loads(manifest_bytes.decode("utf-8"))

            if not isinstance(manifest, dict):
                raise UIWorkbenchCatalogError("workbench manifest must be a JSON object")
            if manifest.get("schema") != CATALOG_SCHEMA:
                raise UIWorkbenchCatalogError("unsupported workbench catalog schema")
            if type(manifest.get("version")) is not int or manifest["version"] != CATALOG_VERSION:
                raise UIWorkbenchCatalogError("unsupported workbench catalog version")

            records = manifest.get("templates")
            if not isinstance(records, list) or not 1 <= len(records) <= MAX_TEMPLATES:
                raise UIWorkbenchCatalogError(
                    f"catalog must contain between 1 and {MAX_TEMPLATES} templates"
                )
            expected_members = {"manifest.json"}
            for record in records:
                if isinstance(record, dict) and isinstance(record.get("file"), str):
                    expected_members.add(record["file"])
            if set(info_by_name) != expected_members:
                raise UIWorkbenchCatalogError("workbench archive contains missing or unreferenced files")

            from .ui_builder import load_design_from_source

            templates: list[UIWorkbenchTemplate] = []
            seen_ids: set[str] = set()
            seen_files: set[str] = set()
            for index, record in enumerate(records):
                if not isinstance(record, dict):
                    raise UIWorkbenchCatalogError(f"template {index} must be an object")
                required = ("id", "name", "category", "description", "file", "source_archive")
                if any(
                    not isinstance(record.get(field), str) or not record[field].strip()
                    for field in required
                ):
                    raise UIWorkbenchCatalogError(f"template {index} has missing or invalid text fields")

                template_id = record["id"]
                filename = record["file"]
                if (
                    len(template_id) > 48
                    or not template_id.replace("-", "").replace("_", "").isalnum()
                ):
                    raise UIWorkbenchCatalogError(f"invalid template id: {template_id!r}")
                folded_id = template_id.casefold()
                if folded_id in seen_ids:
                    raise UIWorkbenchCatalogError(f"duplicate template id: {template_id!r}")
                if filename in seen_files:
                    raise UIWorkbenchCatalogError(f"duplicate template file: {filename!r}")
                if PurePosixPath(filename).name != filename or not filename.endswith(".rpr"):
                    raise UIWorkbenchCatalogError(
                        f"template file must be a local .rpr filename: {filename!r}"
                    )

                source_info = info_by_name.get(filename)
                if source_info is None:
                    raise UIWorkbenchCatalogError(f"missing template source: {filename!r}")
                try:
                    source = _read_member(archive, source_info, MAX_TEMPLATE_BYTES).decode("utf-8")
                    design = load_design_from_source(source, filename)
                except (UnicodeError, ValueError, KeyError) as exc:
                    raise UIWorkbenchCatalogError(
                        f"{template_id}: cannot validate Reaper UI source: {exc}"
                    ) from exc
                if design.name != record["name"]:
                    raise UIWorkbenchCatalogError(
                        f"{template_id}: manifest name does not match source design name"
                    )

                templates.append(UIWorkbenchTemplate(
                    id=template_id,
                    name=record["name"],
                    category=record["category"],
                    description=record["description"],
                    source_archive=record["source_archive"],
                    file=filename,
                    source=source,
                ))
                seen_ids.add(folded_id)
                seen_files.add(filename)

            return tuple(templates)
    except UIWorkbenchCatalogError:
        raise
    except (OSError, UnicodeError, tarfile.TarError, json.JSONDecodeError) as exc:
        raise UIWorkbenchCatalogError(f"cannot read UI workbench archive {path}: {exc}") from exc


def read_workbench_source(
    template_id: str,
    archive_path: str | Path | None = None,
) -> str:
    """Return one validated template as a normal, editor-ready .rpr program."""
    if not isinstance(template_id, str) or not template_id:
        raise UIWorkbenchCatalogError("template id must be non-empty text")
    for template in load_workbench_catalog(archive_path):
        if template.id == template_id:
            return template.source
    raise UIWorkbenchCatalogError(f"unknown workbench: {template_id!r}")


def main(argv: list[str] | None = None) -> int:
    """List the packaged templates or validate each design through the UI model."""
    import argparse

    parser = argparse.ArgumentParser(prog="reaper-ui-workbenches")
    parser.add_argument("--check", action="store_true", help="validate every .rpr template")
    parser.add_argument("--archive", type=Path, help="optional workbench pack path")
    args = parser.parse_args(argv)
    try:
        templates = load_workbench_catalog(args.archive)
    except UIWorkbenchCatalogError as exc:
        parser.exit(2, f"reaper-ui-workbenches: {exc}\n")

    if args.check:
        print(f"PASS {len(templates)} canonical Reaper UI workbench templates")
    else:
        for template in templates:
            print(f"{template.id:20} {template.category:24} {template.name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
