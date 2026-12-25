#!/usr/bin/env python3
"""Validate a repository's 100-item architecture consolidation register.

This tool audits evidence and maturity metadata. It never upgrades item status
or treats a declared path as proof that a feature is implemented.
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path, PurePosixPath
from typing import Any

REGISTER_RELATIVE_PATH = Path(".vhs/architecture-consolidation-100.v1.json")
EXPECTED_SCHEMA = "vhs.architecture-consolidation-100.v1"
CLOSED_STATUSES = {"verified", "verified_analog", "not_applicable_verified"}
ALLOWED_STATUSES = CLOSED_STATUSES | {
    "declared_implemented",
    "present_unverified",
    "partial",
    "not_assessed",
    "not_applicable",
}


def _non_empty_text(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _safe_repo_path(raw: str) -> bool:
    """Reject absolute paths and traversal while accepting repo-relative paths."""
    candidate = raw.replace("\\", "/").strip()
    if not candidate or candidate.startswith("/"):
        return False
    path = PurePosixPath(candidate)
    return not any(part in {".", ".."} for part in path.parts)


def _resolve_evidence_path(root: Path, raw: str) -> Path | None:
    if not _safe_repo_path(raw):
        return None
    candidate = (root / Path(raw.replace("\\", "/"))).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError:
        return None
    return candidate


def audit_register(root: Path, expected_repository: str | None = None) -> dict[str, Any]:
    root = root.resolve()
    register_path = root / REGISTER_RELATIVE_PATH
    errors: list[str] = []
    warnings: list[str] = []

    try:
        document = json.loads(register_path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        document = None
        errors.append(f"missing register: {REGISTER_RELATIVE_PATH.as_posix()}")
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        document = None
        errors.append(f"cannot read register: {exc}")

    if not isinstance(document, dict):
        document = {}
        entries: list[Any] = []
    else:
        entries = document.get("entries") if isinstance(document.get("entries"), list) else []
        if not isinstance(document.get("entries"), list):
            errors.append("entries must be an array")

    if document.get("schema") != EXPECTED_SCHEMA:
        errors.append(f"schema must be {EXPECTED_SCHEMA!r}")
    if not _non_empty_text(document.get("version")):
        errors.append("version must be a non-empty string")

    repository = document.get("repository")
    if not _non_empty_text(repository) or "/" not in repository:
        errors.append("repository must use owner/name form")
    elif expected_repository and repository != expected_repository:
        errors.append(
            f"register repository {repository!r} does not match {expected_repository!r}"
        )

    if len(entries) != 100:
        errors.append(f"expected exactly 100 entries; found {len(entries)}")

    numbers: list[int] = []
    identifiers: list[str] = []
    status_counts: Counter[str] = Counter()
    evidence_path_count = 0
    verified_evidence_path_count = 0

    for index, entry in enumerate(entries, start=1):
        prefix = f"entry[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{prefix} must be an object")
            continue

        number = entry.get("number")
        if isinstance(number, int) and not isinstance(number, bool):
            numbers.append(number)
        else:
            errors.append(f"{prefix}.number must be an integer")

        identifier = entry.get("id")
        if _non_empty_text(identifier):
            identifiers.append(identifier)
        else:
            errors.append(f"{prefix}.id must be a non-empty string")

        for field in ("group", "title", "acceptance", "next_action"):
            if not _non_empty_text(entry.get(field)):
                errors.append(f"{prefix}.{field} must be a non-empty string")

        status = entry.get("status")
        if not isinstance(status, str) or status not in ALLOWED_STATUSES:
            errors.append(f"{prefix}.status has unsupported value {status!r}")
            continue
        status_counts[status] += 1

        evidence = entry.get("evidence", [])
        if not isinstance(evidence, list) or any(not isinstance(item, str) for item in evidence):
            errors.append(f"{prefix}.evidence must be an array of repository-relative paths")
            evidence = []

        existing_evidence: list[Path] = []
        for raw_path in evidence:
            resolved = _resolve_evidence_path(root, raw_path)
            if resolved is None:
                errors.append(f"{prefix}.evidence contains unsafe path {raw_path!r}")
                continue
            evidence_path_count += 1
            if not resolved.exists():
                if status in CLOSED_STATUSES:
                    errors.append(f"{prefix} claims {status} but evidence path is missing: {raw_path}")
                else:
                    warnings.append(f"{prefix} references missing evidence path: {raw_path}")
            elif resolved.is_file():
                existing_evidence.append(resolved)

        if status in CLOSED_STATUSES:
            if not evidence:
                errors.append(f"{prefix} claims {status} without evidence")
            if not existing_evidence:
                errors.append(f"{prefix} claims {status} but has no existing evidence file")

        applicability = entry.get("applicability")
        analog = entry.get("analog")
        if status in {"not_applicable", "not_applicable_verified"}:
            if applicability == "not_applicable_with_analog" and not _non_empty_text(analog):
                errors.append(f"{prefix} requires a non-empty domain analog")
            if status == "not_applicable_verified" and not _non_empty_text(analog):
                errors.append(f"{prefix} cannot close as not_applicable_verified without an analog")

        if status in CLOSED_STATUSES:
            verified_evidence_path_count += len(existing_evidence)

    duplicates = sorted(number for number, count in Counter(numbers).items() if count > 1)
    if duplicates:
        errors.append("duplicate entry numbers: " + ", ".join(map(str, duplicates)))
    if sorted(numbers) != list(range(1, 101)):
        errors.append("entry numbers must cover every integer from 1 through 100 exactly once")

    duplicate_ids = sorted(identifier for identifier, count in Counter(identifiers).items() if count > 1)
    if duplicate_ids:
        errors.append("duplicate entry ids: " + ", ".join(duplicate_ids))

    closed_count = sum(status_counts[status] for status in CLOSED_STATUSES)
    assessment = document.get("assessment") if isinstance(document.get("assessment"), dict) else {}
    threshold = document.get("threshold") if isinstance(document.get("threshold"), dict) else {}
    declared_assessed = assessment.get("assessed_entries")
    declared_verified = assessment.get("verified_count")
    minimum_closed = threshold.get("minimum_closed", 80)

    if declared_assessed != len(entries):
        errors.append(
            f"assessment.assessed_entries={declared_assessed!r} does not match {len(entries)} entries"
        )
    if declared_verified != closed_count:
        errors.append(
            f"assessment.verified_count={declared_verified!r} does not match computed {closed_count}"
        )
    if not isinstance(minimum_closed, int) or isinstance(minimum_closed, bool) or not 1 <= minimum_closed <= 100:
        errors.append("threshold.minimum_closed must be an integer from 1 through 100")
        minimum_closed = 80

    ready = closed_count >= minimum_closed
    declared_ready = assessment.get("ready")
    if declared_ready is not ready:
        errors.append(f"assessment.ready={declared_ready!r} does not match computed {ready}")
    if not ready:
        warnings.append(
            f"register is not ready: {closed_count}/{len(entries)} closed; threshold is {minimum_closed}"
        )

    return {
        "schema": "vhs.architecture-consolidation-audit-report.v1",
        "repository": repository,
        "register": REGISTER_RELATIVE_PATH.as_posix(),
        "entries": len(entries),
        "status_counts": dict(sorted(status_counts.items())),
        "closed_count": closed_count,
        "minimum_closed": minimum_closed,
        "ready": ready,
        "evidence_paths": evidence_path_count,
        "verified_evidence_files": verified_evidence_path_count,
        "errors": errors,
        "warnings": warnings,
        "ok": not errors,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--repository", help="Expected owner/name identity for this checkout.")
    parser.add_argument("--check", action="store_true", help="Return non-zero for invalid register metadata/evidence.")
    parser.add_argument("--require-ready", action="store_true", help="Also fail when the closure threshold is not met.")
    parser.add_argument("--json", action="store_true", help="Print a JSON report.")
    args = parser.parse_args()

    report = audit_register(args.root, args.repository)
    if args.json:
        print(json.dumps(report, indent=2, ensure_ascii=False))
    else:
        print(f"Architecture consolidation audit: {report.get('repository') or args.root.name}")
        print(f"Closed: {report['closed_count']}/{report['entries']} (threshold {report['minimum_closed']}); ready={report['ready']}")
        for status, count in report["status_counts"].items():
            print(f"  {status}: {count}")
        for warning in report["warnings"]:
            print(f"WARNING: {warning}")
        for error in report["errors"]:
            print(f"ERROR: {error}")
        print("RESULT: " + ("PASS" if report["ok"] else "FAIL"))

    if args.check and not report["ok"]:
        return 1
    if args.require_ready and not report["ready"]:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
