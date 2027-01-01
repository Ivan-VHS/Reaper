#!/usr/bin/env python3
"""Validate the 13-repository portfolio task contract using only the standard library."""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path

EXPECTED = {
    "Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample", "Ivan-VHS/DAK", "Ivan-VHS/Kaskad",
    "Ivan-VHS/SAM", "Ivan-VHS/Kungen", "Ivan-VHS/Potreby",
    "Ivan-VHS/DIND", "Ivan-VHS/Noi", "Ivan-VHS/Builder-UPT",
    "Ivan-VHS/HopeYouRise",
}
FORBIDDEN = (
    "n/a", "not applicable", "неприменимо", "не применимо",
    "skipped", "skip", "no change", "no changes", "reviewed only",
)

def fail(message: str) -> None:
    print(f"PORTFOLIO GATE FAILED: {message}", file=sys.stderr)
    raise SystemExit(1)

def contains_forbidden(text: str) -> bool:
    folded = text.casefold()
    return any(token in folded for token in FORBIDDEN)

def read_json(path: Path) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        fail(f"required file is missing: {path.as_posix()}")
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read {path.as_posix()}: {exc}")
    if not isinstance(value, dict):
        fail(f"{path.as_posix()} must contain a JSON object")
    return value

def validate_local_record() -> None:
    path = Path(".portfolio/task.json")
    record = read_json(path)
    required = ("schema_version", "task_id", "repository", "contribution", "deliverables", "evidence", "status")
    missing = [key for key in required if key not in record]
    if missing:
        fail(f"{path.as_posix()} is missing fields: {', '.join(missing)}")
    current_repo = os.environ.get("GITHUB_REPOSITORY", "Ivan-VHS/Reaper")
    if record["repository"] != current_repo:
        fail(f"repository must be {current_repo}, got {record['repository']!r}")
    if not isinstance(record["task_id"], str) or len(record["task_id"].strip()) < 8:
        fail("task_id must be a non-empty stable identifier")
    if not isinstance(record["contribution"], str) or len(record["contribution"].strip()) < 32:
        fail("contribution must describe a concrete repository-specific result")
    if contains_forbidden(record["contribution"]):
        fail("contribution contains a forbidden omission marker")
    if record["status"] not in {"implemented", "verified"}:
        fail("local status must be implemented or verified")
    deliverables = record["deliverables"]
    if not isinstance(deliverables, list) or not deliverables:
        fail("deliverables must be a non-empty list of repository-relative paths")
    for item in deliverables:
        if not isinstance(item, str) or not item.strip() or contains_forbidden(item):
            fail(f"invalid deliverable path: {item!r}")
        target = Path(item)
        if target.is_absolute() or ".." in target.parts or not target.is_file():
            fail(f"deliverable path does not resolve to a repository file: {item}")
    if not isinstance(record["evidence"], str) or len(record["evidence"].strip()) < 24:
        fail("evidence must identify a concrete check or evidence source")
    if contains_forbidden(record["evidence"]):
        fail("evidence contains a forbidden omission marker")

def validate_portfolio() -> None:
    path = Path("portfolio-work-order.json")
    data = read_json(path)
    if data.get("schema_version") != 1:
        fail("portfolio-work-order.json schema_version must be 1")
    rows = data.get("repositories")
    if not isinstance(rows, list):
        fail("repositories must be an array")
    seen = [row.get("repository") for row in rows if isinstance(row, dict)]
    if len(seen) != len(rows):
        fail("every repository row must be a JSON object")
    if len(seen) != len(set(seen)):
        fail("duplicate repository rows found")
    if set(seen) != EXPECTED:
        missing = sorted(EXPECTED - set(seen))
        extra = sorted(set(seen) - EXPECTED)
        fail(f"portfolio must contain exactly 13 repositories; missing={missing}, extra={extra}")
    for row in rows:
        repo = row["repository"]
        if not isinstance(row.get("role"), str) or len(row["role"].strip()) < 12:
            fail(f"{repo}: role description is missing or too short")
        contribution = row.get("contribution")
        if not isinstance(contribution, str) or len(contribution.strip()) < 32:
            fail(f"{repo}: contribution must be specific and substantive")
        if contains_forbidden(contribution):
            fail(f"{repo}: contribution contains a forbidden omission marker")
        deliverables = row.get("deliverables")
        if not isinstance(deliverables, list) or not deliverables:
            fail(f"{repo}: deliverables must be a non-empty list")
        if any(not isinstance(item, str) or not item.strip() or contains_forbidden(item) for item in deliverables):
            fail(f"{repo}: invalid deliverable entry")
        evidence = row.get("evidence")
        if not isinstance(evidence, str) or len(evidence.strip()) < 24 or contains_forbidden(evidence):
            fail(f"{repo}: verifiable evidence is required")
        if row.get("status") not in {"implemented", "verified"}:
            fail(f"{repo}: status must be implemented or verified")
    if len(rows) != 13:
        fail("exactly 13 portfolio entries are required")
    print(f"PORTFOLIO GATE PASSED: {len(rows)} repositories have substantive contributions and evidence.")

if __name__ == "__main__":
    validate_local_record()
    validate_portfolio()
