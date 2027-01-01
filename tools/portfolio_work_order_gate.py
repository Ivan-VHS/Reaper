#!/usr/bin/env python3
"""Fail-closed gate for the 13-repository Ivan-VHS portfolio work order."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed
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
RAW_ROOT = "https://raw.githubusercontent.com/"

def fail(message: str) -> None:
    print(f"PORTFOLIO GATE FAILED: {message}", file=sys.stderr)
    raise SystemExit(1)

def contains_forbidden(value: str) -> bool:
    folded = value.casefold()
    return any(token in folded for token in FORBIDDEN)

def read_json(path: Path) -> dict:
    try:
        result = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        fail(f"required file is missing: {path.as_posix()}")
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read {path.as_posix()}: {exc}")
    if not isinstance(result, dict):
        fail(f"{path.as_posix()} must contain a JSON object")
    return result

def validate_pr_updates() -> None:
    if os.environ.get("GITHUB_EVENT_NAME") != "pull_request":
        return
    event_path = os.environ.get("GITHUB_EVENT_PATH")
    if not event_path:
        fail("GITHUB_EVENT_PATH is missing in pull-request CI")
    event = read_json(Path(event_path))
    pull_request = event.get("pull_request", {})
    base = pull_request.get("base", {}).get("sha")
    head = pull_request.get("head", {}).get("sha")
    if not base or not head:
        fail("cannot determine pull-request base/head commits")
    try:
        result = subprocess.run(
            ["git", "diff", "--name-only", base, head],
            check=True, capture_output=True, text=True,
        )
    except (OSError, subprocess.CalledProcessError) as exc:
        fail(f"cannot inspect pull-request changes: {exc}")
    changed = set(result.stdout.splitlines())
    required = {".portfolio/task.json", "portfolio-work-order.json"}
    missing = sorted(required - changed)
    if missing:
        fail("every Reaper task PR must update both " + " and ".join(missing))

def validate_local_record() -> dict:
    path = Path(".portfolio/task.json")
    record = read_json(path)
    required = ("schema_version", "task_id", "repository", "contribution", "deliverables", "evidence", "status")
    missing = [key for key in required if key not in record]
    if missing:
        fail(f"{path.as_posix()} is missing fields: {', '.join(missing)}")
    current_repo = os.environ.get("GITHUB_REPOSITORY", "Ivan-VHS/Reaper")
    if record["repository"] != current_repo:
        fail(f"repository must be {current_repo}, got {record['repository']!r}")
    if record["schema_version"] != 1:
        fail("local schema_version must be 1")
    task_id = record["task_id"]
    if not isinstance(task_id, str) or len(task_id.strip()) < 8:
        fail("task_id must be a non-empty stable identifier")
    contribution = record["contribution"]
    if not isinstance(contribution, str) or len(contribution.strip()) < 32:
        fail("contribution must describe a concrete repository-specific result")
    if contains_forbidden(contribution):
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
    evidence = record["evidence"]
    if not isinstance(evidence, str) or len(evidence.strip()) < 24 or contains_forbidden(evidence):
        fail("verifiable evidence is required")
    return record

def validate_portfolio(local_task_id: str) -> list[dict]:
    data = read_json(Path("portfolio-work-order.json"))
    if data.get("schema_version") != 1:
        fail("portfolio-work-order.json schema_version must be 1")
    if data.get("task_id") != local_task_id:
        fail("local and portfolio task_id values do not match")
    required_repositories = data.get("required_repositories")
    if not isinstance(required_repositories, list) or set(required_repositories) != EXPECTED:
        fail("required_repositories must match the exact live 13-repository inventory")
    rows = data.get("repositories")
    if not isinstance(rows, list):
        fail("repositories must be an array")
    seen = [row.get("repository") for row in rows if isinstance(row, dict)]
    if len(seen) != len(rows):
        fail("every repository row must be a JSON object")
    if len(seen) != len(set(seen)):
        fail("duplicate repository rows found")
    if set(seen) != EXPECTED or len(rows) != 13:
        missing = sorted(EXPECTED - set(seen))
        extra = sorted(set(seen) - EXPECTED)
        fail(f"portfolio must contain exactly 13 repositories; missing={missing}, extra={extra}")
    for row in rows:
        repo = row["repository"]
        if row.get("task_id") != local_task_id:
            fail(f"{repo}: task_id does not match the portfolio task")
        role = row.get("role")
        contribution = row.get("contribution")
        evidence = row.get("evidence")
        deliverables = row.get("deliverables")
        if not isinstance(role, str) or len(role.strip()) < 12:
            fail(f"{repo}: role description is missing or too short")
        if not isinstance(contribution, str) or len(contribution.strip()) < 32:
            fail(f"{repo}: contribution must be specific and substantive")
        if contains_forbidden(contribution):
            fail(f"{repo}: contribution contains a forbidden omission marker")
        if not isinstance(deliverables, list) or not deliverables:
            fail(f"{repo}: deliverables must be a non-empty list")
        if any(not isinstance(item, str) or not item.strip() or contains_forbidden(item) for item in deliverables):
            fail(f"{repo}: invalid deliverable entry")
        if not isinstance(evidence, str) or len(evidence.strip()) < 24 or contains_forbidden(evidence):
            fail(f"{repo}: verifiable evidence is required")
        if row.get("status") not in {"implemented", "verified"}:
            fail(f"{repo}: status must be implemented or verified")
    return rows

def fetch_raw_text(repository: str, path: str) -> str:
    quoted = urllib.parse.quote(path, safe="/")
    url = f"{RAW_ROOT}{repository}/main/{quoted}"
    request = urllib.request.Request(
        url,
        headers={"User-Agent": "Ivan-VHS-Portfolio-Gate/1.0", "Accept": "text/plain"},
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            return response.read().decode("utf-8")
    except (urllib.error.URLError, TimeoutError, UnicodeDecodeError) as exc:
        fail(f"cannot verify {repository}/{path} on main: {exc}")

def verify_remote_repository(row: dict, task_id: str) -> str:
    repo = row["repository"]
    if repo == "Ivan-VHS/Reaper":
        remote = read_json(Path(".portfolio/task.json"))
        if remote.get("repository") != repo or remote.get("task_id") != task_id:
            fail(f"{repo}: local Reaper task record does not match the portfolio task")
        remote_deliverables = row["deliverables"]
        for path in remote_deliverables:
            target = Path(path)
            if target.is_absolute() or ".." in target.parts or not target.is_file():
                fail(f"{repo}: deliverable does not exist in the current Reaper worktree: {path}")
        return repo

    remote_text = fetch_raw_text(repo, ".portfolio/task.json")
    try:
        remote = json.loads(remote_text)
    except json.JSONDecodeError as exc:
        fail(f"{repo}: remote .portfolio/task.json is invalid JSON: {exc}")
    if remote.get("repository") != repo:
        fail(f"{repo}: remote task record identifies the wrong repository")
    if remote.get("task_id") != task_id:
        fail(f"{repo}: main branch has not adopted task_id {task_id}")
    if remote.get("status") not in {"implemented", "verified"}:
        fail(f"{repo}: remote task record is not implemented/verified")
    if not isinstance(remote.get("contribution"), str) or len(remote["contribution"].strip()) < 32:
        fail(f"{repo}: remote contribution is missing or too short")
    remote_deliverables = remote.get("deliverables")
    if not isinstance(remote_deliverables, list) or not remote_deliverables:
        fail(f"{repo}: remote deliverables are missing")
    for path in remote_deliverables:
        if not isinstance(path, str) or path.startswith("/") or ".." in Path(path).parts:
            fail(f"{repo}: unsafe remote deliverable path {path!r}")
        fetch_raw_text(repo, path)
    return repo

def main() -> None:
    validate_pr_updates()
    local = validate_local_record()
    rows = validate_portfolio(local["task_id"])
    failures = []
    with ThreadPoolExecutor(max_workers=8) as pool:
        futures = {pool.submit(verify_remote_repository, row, local["task_id"]): row["repository"] for row in rows}
        for future in as_completed(futures):
            try:
                future.result()
            except SystemExit as exc:
                failures.append(f"{futures[future]}: {exc}")
            except Exception as exc:  # fail closed on unexpected transport or data errors
                failures.append(f"{futures[future]}: {exc}")
    if failures:
        fail("; ".join(failures))
    print(f"PORTFOLIO GATE PASSED: all {len(rows)} repositories have the same task_id, deliverables and evidence on main.")

if __name__ == "__main__":
    main()
