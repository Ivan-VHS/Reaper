#!/usr/bin/env python3
"""Fail-closed gate for the 13-repository Ivan-VHS portfolio work order."""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path, PurePosixPath
from typing import Any

EXPECTED = {
    "Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample", "Ivan-VHS/DAK", "Ivan-VHS/Kaskad",
    "Ivan-VHS/SAM", "Ivan-VHS/Kungen", "Ivan-VHS/Potreby",
    "Ivan-VHS/DIND", "Ivan-VHS/Noi", "Ivan-VHS/Builder-UPT",
    "Ivan-VHS/HopeYouRise",
}
FORBIDDEN = (
    "n/a", "not applicable", "неприменимо", "не применимо",
    "skipped", "skip", "out of scope", "no change", "no changes",
    "reviewed only", "todo", "tbd", "placeholder",
)
COMMIT_RE = re.compile(r"[0-9a-f]{40}\Z")
TASK_ID_RE = re.compile(r"[a-z0-9][a-z0-9-]{7,79}\Z")
RAW_ROOT = "https://raw.githubusercontent.com/"
LOCAL_REPOSITORY = "Ivan-VHS/Reaper"


def fail(message: str) -> None:
    print(f"PORTFOLIO GATE FAILED: {message}", file=sys.stderr)
    raise SystemExit(1)


def contains_forbidden(value: str) -> bool:
    folded = value.casefold()
    return any(token in folded for token in FORBIDDEN)


def non_empty(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def safe_relative_path(value: Any) -> bool:
    if not non_empty(value) or "\x00" in value:
        return False
    path = PurePosixPath(value.replace("\\", "/"))
    return not path.is_absolute() and ".." not in path.parts and "." not in path.parts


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


def validate_row_receipt(row: Any, task_id: str) -> list[str]:
    errors: list[str] = []
    if not isinstance(row, dict):
        return ["repository row must be a JSON object"]

    repo = row.get("repository")
    if not non_empty(repo):
        return ["repository identity is missing"]

    if row.get("task_id") != task_id:
        errors.append(f"{repo}: task_id does not match the portfolio task")

    role = row.get("role")
    contribution = row.get("contribution")
    evidence = row.get("evidence")
    deliverables = row.get("deliverables")
    verification = row.get("verification")

    if not non_empty(role) or len(role.strip()) < 12:
        errors.append(f"{repo}: role description is missing or too short")
    if not non_empty(contribution) or len(contribution.strip()) < 32:
        errors.append(f"{repo}: contribution must be specific and substantive")
    elif contains_forbidden(contribution):
        errors.append(f"{repo}: contribution contains a forbidden omission marker")

    if not isinstance(deliverables, list) or not deliverables:
        errors.append(f"{repo}: deliverables must be a non-empty list")
    else:
        normalized = []
        for path in deliverables:
            if not safe_relative_path(path) or contains_forbidden(path):
                errors.append(f"{repo}: invalid or unsafe deliverable path {path!r}")
            else:
                normalized.append(path.replace("\\", "/"))
        if len(normalized) != len(set(normalized)):
            errors.append(f"{repo}: duplicate deliverable paths are not allowed")
        if ".portfolio/task.json" not in normalized:
            errors.append(f"{repo}: .portfolio/task.json must be listed as a deliverable")

    if not non_empty(evidence) or len(evidence.strip()) < 24:
        errors.append(f"{repo}: verifiable evidence is required")
    elif contains_forbidden(evidence):
        errors.append(f"{repo}: evidence contains a forbidden omission marker")

    if not isinstance(verification, dict):
        errors.append(f"{repo}: verification receipt is required")
        return errors

    source_commit = verification.get("source_commit")
    if not non_empty(source_commit) or not COMMIT_RE.fullmatch(source_commit):
        errors.append(f"{repo}: verification.source_commit must be an exact 40-character SHA")
    elif non_empty(evidence) and source_commit not in evidence:
        errors.append(f"{repo}: evidence must contain verification.source_commit")

    branch = verification.get("branch")
    if not non_empty(branch) or any(char.isspace() for char in branch):
        errors.append(f"{repo}: verification.branch must be an exact branch name")

    checks = verification.get("checks")
    if not isinstance(checks, list) or not checks:
        errors.append(f"{repo}: at least one exact verification check is required")
    else:
        for index, check in enumerate(checks):
            if not isinstance(check, dict):
                errors.append(f"{repo}: verification.checks[{index}] must be an object")
                continue
            if not non_empty(check.get("name")) or not non_empty(check.get("command")):
                errors.append(f"{repo}: verification.checks[{index}] needs name and command")
            if check.get("result") != "passed":
                errors.append(f"{repo}: verification.checks[{index}] is not passed")
    if row.get("status") not in {"implemented", "verified"}:
        errors.append(f"{repo}: status must be implemented or verified")
    return errors


def validate_remote_record(remote: Any, row: dict, task_id: str) -> list[str]:
    errors: list[str] = []
    repo = row["repository"]
    if not isinstance(remote, dict):
        return [f"{repo}: remote task record must be an object"]
    if remote.get("repository") != repo:
        errors.append(f"{repo}: remote task record identifies a different repository")
    if remote.get("task_id") != task_id:
        errors.append(f"{repo}: main branch has not adopted task_id {task_id}")
    if remote.get("schema_version") != 1:
        errors.append(f"{repo}: remote task record schema_version must be 1")
    if remote.get("status") not in {"implemented", "verified"}:
        errors.append(f"{repo}: remote task record is not implemented/verified")

    contribution = remote.get("contribution")
    if not non_empty(contribution) or len(contribution.strip()) < 32 or contains_forbidden(contribution):
        errors.append(f"{repo}: remote contribution is missing or contains an omission marker")

    row_paths = set(row.get("deliverables", [])) - {".portfolio/task.json"}
    remote_paths = remote.get("deliverables")
    if not isinstance(remote_paths, list) or not remote_paths:
        errors.append(f"{repo}: remote deliverables are missing")
    else:
        normalized_remote = set()
        for path in remote_paths:
            if not safe_relative_path(path) or contains_forbidden(path):
                errors.append(f"{repo}: unsafe remote deliverable path {path!r}")
            else:
                normalized_remote.add(path.replace("\\", "/"))
        if normalized_remote != row_paths:
            errors.append(f"{repo}: work-order deliverables do not match .portfolio/task.json")

    evidence = remote.get("evidence")
    row_verification = row.get("verification", {})
    remote_verification = remote.get("verification")
    if not non_empty(evidence) or contains_forbidden(evidence):
        errors.append(f"{repo}: remote evidence is missing or contains an omission marker")
    if not isinstance(remote_verification, dict):
        errors.append(f"{repo}: remote verification receipt is missing")
    else:
        for field in ("source_commit", "branch"):
            if remote_verification.get(field) != row_verification.get(field):
                errors.append(f"{repo}: remote verification.{field} does not match the work order")
        source_commit = remote_verification.get("source_commit")
        if non_empty(source_commit) and source_commit not in (evidence or ""):
            errors.append(f"{repo}: remote evidence does not bind the exact source commit")
        checks = remote_verification.get("checks")
        if not isinstance(checks, list) or not checks or any(
            not isinstance(check, dict) or check.get("result") != "passed"
            or not non_empty(check.get("name")) or not non_empty(check.get("command"))
            for check in checks
        ):
            errors.append(f"{repo}: remote verification must contain passed named commands")
    if row.get("status") != remote.get("status"):
        errors.append(f"{repo}: work-order status does not match the remote task record")
    return errors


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
    required = (
        "schema_version", "task_id", "repository", "contribution",
        "deliverables", "evidence", "verification", "status",
    )
    missing = [key for key in required if key not in record]
    if missing:
        fail(f"{path.as_posix()} is missing fields: {', '.join(missing)}")
    if record["repository"] != os.environ.get("GITHUB_REPOSITORY", LOCAL_REPOSITORY):
        fail(f"repository must be {LOCAL_REPOSITORY}")
    if record["schema_version"] != 1:
        fail("local schema_version must be 1")
    task_id = record["task_id"]
    if not non_empty(task_id) or not TASK_ID_RE.fullmatch(task_id):
        fail("task_id must be a stable lowercase identifier")
    errors = validate_row_receipt({
        "repository": LOCAL_REPOSITORY,
        "task_id": task_id,
        "role": "Reaper portfolio coordinator and language/toolchain owner.",
        "contribution": record["contribution"],
        "deliverables": record["deliverables"] + [".portfolio/task.json"],
        "evidence": record["evidence"],
        "verification": record["verification"],
        "status": record["status"],
    }, task_id)
    if errors:
        fail("; ".join(errors))
    for item in record["deliverables"]:
        if not safe_relative_path(item):
            fail(f"unsafe local deliverable path: {item!r}")
        target = Path(item)
        if not target.is_file():
            fail(f"deliverable path does not resolve to a repository file: {item}")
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
        errors = validate_row_receipt(row, local_task_id)
        if errors:
            fail("; ".join(errors))
    return rows


def fetch_raw_text(repository: str, path: str) -> str:
    quoted = urllib.parse.quote(path, safe="/")
    url = f"{RAW_ROOT}{repository}/main/{quoted}"
    request = urllib.request.Request(
        url,
        headers={"User-Agent": "Ivan-VHS-Portfolio-Gate/2.0", "Accept": "text/plain"},
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            return response.read().decode("utf-8")
    except (urllib.error.URLError, TimeoutError, UnicodeDecodeError) as exc:
        fail(f"cannot verify {repository}/{path} on main: {exc}")


def verify_remote_repository(row: dict, task_id: str) -> str:
    repo = row["repository"]
    if repo == LOCAL_REPOSITORY:
        remote = read_json(Path(".portfolio/task.json"))
        errors = validate_remote_record(remote, row, task_id)
        if errors:
            fail("; ".join(errors))
        for path in row["deliverables"]:
            if not safe_relative_path(path) or not Path(path).is_file():
                fail(f"{repo}: deliverable does not exist in the current Reaper worktree: {path}")
        return repo

    remote_text = fetch_raw_text(repo, ".portfolio/task.json")
    try:
        remote = json.loads(remote_text)
    except json.JSONDecodeError as exc:
        fail(f"{repo}: remote .portfolio/task.json is invalid JSON: {exc}")
    errors = validate_remote_record(remote, row, task_id)
    if errors:
        fail("; ".join(errors))

    for path in remote["deliverables"]:
        fetch_raw_text(repo, path)
    return repo


def main() -> None:
    validate_pr_updates()
    local = validate_local_record()
    rows = validate_portfolio(local["task_id"])
    failures = []
    with ThreadPoolExecutor(max_workers=8) as pool:
        futures = {
            pool.submit(verify_remote_repository, row, local["task_id"]): row["repository"]
            for row in rows
        }
        for future in as_completed(futures):
            try:
                future.result()
            except SystemExit as exc:
                failures.append(f"{futures[future]}: {exc}")
            except Exception as exc:
                failures.append(f"{futures[future]}: {exc}")
    if failures:
        fail("; ".join(failures))
    print(
        f"PORTFOLIO GATE PASSED: all {len(rows)} repositories have matching task IDs, "
        "deliverables, source commits and passed verification receipts on main."
    )


if __name__ == "__main__":
    main()
