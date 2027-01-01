"""Append-only, evidence-led learning journal for Reaper-coordinated tasks.

The journal records what a task actually verified. It never executes source,
changes a language profile, promotes an adapter, or edits a language core.
"""
from __future__ import annotations

import argparse
from collections import Counter
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import tempfile
from typing import Any, Iterator

JOURNAL_SCHEMA = "reaper.language-society-journal.v1"
EVENT_SCHEMA = "reaper.language-society-event.v1"
RESULT_SCHEMA = "reaper.task-result.v1"
DEFAULT_JOURNAL = Path(".vhs/language-society/journal.v1.json")
MAX_INPUT_BYTES = 4_000_000
MAX_JOURNAL_BYTES = 32_000_000
MAX_EVENTS = 100_000
TASK_ID = re.compile(r"^[a-z0-9-]{3,80}$")
LANGUAGE_ID = re.compile(r"^[a-z0-9-]{1,64}$")
WORKSTREAMS = {
    "language-engineering",
    "hardware-native-engineering",
    "domain-integration-engineering",
}
OUTCOMES = {"passed", "failed", "partial", "blocked"}
CHECK_STATES = {"passed", "failed", "skipped", "unknown"}


class TaskEvolutionError(ValueError):
    """Raised when a task record or journal violates its contract."""


def _canonical_json(value: Any) -> bytes:
    return json.dumps(
        value, ensure_ascii=False, sort_keys=True, separators=(",", ":")
    ).encode("utf-8")


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _read_json(path: Path, limit: int = MAX_INPUT_BYTES) -> tuple[dict[str, Any], bytes]:
    candidate = path.expanduser()
    if candidate.is_symlink():
        raise TaskEvolutionError(f"refusing symlink input: {candidate}")
    if not candidate.is_file():
        raise TaskEvolutionError(f"input is not a regular file: {candidate}")
    if candidate.stat().st_size > limit:
        raise TaskEvolutionError(f"input exceeds {limit} bytes: {candidate}")
    raw = candidate.read_bytes()
    if len(raw) > limit:
        raise TaskEvolutionError(f"input exceeds {limit} bytes: {candidate}")
    try:
        value = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError, RecursionError) as error:
        raise TaskEvolutionError(f"invalid UTF-8 JSON in {candidate}: {error}") from error
    if not isinstance(value, dict):
        raise TaskEvolutionError(f"expected a JSON object: {candidate}")
    return value, raw


def _validate_manifest(value: dict[str, Any]) -> dict[str, Any]:
    required = {
        "schema", "task_id", "repository", "task_kind", "primary_workstream",
        "primary_language", "selected_languages", "rationale",
    }
    if set(value) != required:
        missing = sorted(required - set(value))
        extra = sorted(set(value) - required)
        raise TaskEvolutionError(f"task manifest fields mismatch; missing={missing}, extra={extra}")
    if value["schema"] != "vhs.task-language-plan.v1":
        raise TaskEvolutionError("unsupported task manifest schema")
    if not isinstance(value["task_id"], str) or not TASK_ID.fullmatch(value["task_id"]):
        raise TaskEvolutionError("invalid task_id")
    if not isinstance(value["repository"], str) or not re.fullmatch(
        r"Ivan-VHS/[A-Za-z0-9._-]+", value["repository"]
    ):
        raise TaskEvolutionError("invalid repository identity")
    if not isinstance(value["task_kind"], str) or value["task_kind"] not in {"code", "non-code"}:
        raise TaskEvolutionError("invalid task_kind")
    if not isinstance(value["primary_workstream"], str) or value["primary_workstream"] not in WORKSTREAMS:
        raise TaskEvolutionError("invalid primary_workstream")
    if not isinstance(value["primary_language"], str) or not LANGUAGE_ID.fullmatch(
        value["primary_language"]
    ):
        raise TaskEvolutionError("invalid primary_language")
    selected = value["selected_languages"]
    if (
        not isinstance(selected, list)
        or not selected
        or len(selected) > 64
        or any(not isinstance(item, str) or not LANGUAGE_ID.fullmatch(item) for item in selected)
        or len(set(selected)) != len(selected)
    ):
        raise TaskEvolutionError("invalid selected_languages")
    if value["primary_language"] not in selected:
        raise TaskEvolutionError("primary_language must appear in selected_languages")
    if value["task_kind"] == "code" and "c" not in selected:
        raise TaskEvolutionError("code tasks must include the meaningful C implementation anchor")
    rationale = value["rationale"]
    if not isinstance(rationale, str) or not 20 <= len(rationale) <= 255:
        raise TaskEvolutionError("rationale must contain 20..255 characters")
    return value


def _validate_result(value: dict[str, Any]) -> dict[str, Any]:
    allowed = {"schema", "outcome", "revision", "checks", "observations"}
    if set(value) - allowed or not {"schema", "outcome", "checks"}.issubset(value):
        raise TaskEvolutionError("task result has missing or unknown fields")
    if value["schema"] != RESULT_SCHEMA:
        raise TaskEvolutionError("unsupported task result schema")
    if not isinstance(value["outcome"], str) or value["outcome"] not in OUTCOMES:
        raise TaskEvolutionError("invalid task outcome")
    revision = value.get("revision", "unknown")
    if not isinstance(revision, str) or len(revision) > 128:
        raise TaskEvolutionError("revision must be a string of at most 128 characters")
    checks = value["checks"]
    if not isinstance(checks, list) or len(checks) > 500:
        raise TaskEvolutionError("checks must be an array of at most 500 entries")
    seen: set[str] = set()
    clean_checks: list[dict[str, str]] = []
    for item in checks:
        if not isinstance(item, dict) or set(item) - {"id", "status", "command"}:
            raise TaskEvolutionError("each check must contain only id, status and optional command")
        check_id = item.get("id")
        status = item.get("status")
        command = item.get("command", "")
        if not isinstance(check_id, str) or not check_id or len(check_id) > 128:
            raise TaskEvolutionError("check id must be a non-empty string of at most 128 characters")
        if check_id in seen:
            raise TaskEvolutionError(f"duplicate check id: {check_id}")
        if not isinstance(status, str) or status not in CHECK_STATES:
            raise TaskEvolutionError(f"invalid status for check {check_id}")
        if not isinstance(command, str) or len(command) > 1000:
            raise TaskEvolutionError(f"invalid command for check {check_id}")
        seen.add(check_id)
        clean_checks.append({"id": check_id, "status": status, "command": command})
    if value["outcome"] == "passed" and any(item["status"] == "failed" for item in clean_checks):
        raise TaskEvolutionError("a passed task cannot contain a failed check")
    observations = value.get("observations", [])
    if (
        not isinstance(observations, list)
        or len(observations) > 100
        or any(not isinstance(item, str) or len(item) > 2000 for item in observations)
    ):
        raise TaskEvolutionError("observations must contain at most 100 strings of at most 2000 characters")
    return {
        "outcome": value["outcome"],
        "revision": revision,
        "checks": clean_checks,
        "observations": observations,
    }


@contextmanager
def _exclusive_lock(journal_path: Path) -> Iterator[None]:
    """Serialize journal writers across processes on Windows and POSIX."""
    lock_path = journal_path.with_name(journal_path.name + ".lock")
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    if lock_path.is_symlink():
        raise TaskEvolutionError(f"refusing symlink lock file: {lock_path}")
    with lock_path.open("a+b") as handle:
        if os.name == "nt":
            import msvcrt

            if lock_path.stat().st_size == 0:
                handle.write(b"\0")
                handle.flush()
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_LOCK, 1)
            try:
                yield
            finally:
                handle.seek(0)
                msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
        else:
            import fcntl

            fcntl.flock(handle.fileno(), fcntl.LOCK_EX)
            try:
                yield
            finally:
                fcntl.flock(handle.fileno(), fcntl.LOCK_UN)


def _empty_journal() -> dict[str, Any]:
    return {"schema": JOURNAL_SCHEMA, "version": 1, "events": [], "head_hash": "0" * 64}


def _verify_journal_data(data: dict[str, Any]) -> str:
    if set(data) != {"schema", "version", "events", "head_hash"}:
        raise TaskEvolutionError("journal envelope fields mismatch")
    if data["schema"] != JOURNAL_SCHEMA or type(data["version"]) is not int or data["version"] != 1:
        raise TaskEvolutionError("unsupported journal schema or version")
    events = data["events"]
    if not isinstance(events, list) or len(events) > MAX_EVENTS:
        raise TaskEvolutionError("journal events must be a bounded array")
    previous = "0" * 64
    event_fields = {
        "schema", "sequence", "task_id", "repository", "task_kind", "primary_workstream",
        "primary_language", "selected_languages", "outcome", "revision", "manifest_sha256",
        "result_sha256", "checks", "observations", "recorded_at", "previous_hash", "insights",
        "event_hash",
    }
    for index, event in enumerate(events, start=1):
        if not isinstance(event, dict) or set(event) != event_fields or event.get("schema") != EVENT_SCHEMA:
            raise TaskEvolutionError(f"invalid event at sequence {index}")
        if type(event.get("sequence")) is not int or event.get("sequence") != index or event.get("previous_hash") != previous:
            raise TaskEvolutionError(f"broken journal sequence at event {index}")
        if not isinstance(event.get("task_id"), str) or not TASK_ID.fullmatch(event["task_id"]):
            raise TaskEvolutionError(f"invalid task id at event {index}")
        if not isinstance(event.get("repository"), str) or not re.fullmatch(r"Ivan-VHS/[A-Za-z0-9._-]+", event["repository"]):
            raise TaskEvolutionError(f"invalid repository at event {index}")
        task_kind = event.get("task_kind")
        workstream = event.get("primary_workstream")
        if not isinstance(task_kind, str) or task_kind not in {"code", "non-code"}:
            raise TaskEvolutionError(f"invalid task kind at event {index}")
        if not isinstance(workstream, str) or workstream not in WORKSTREAMS:
            raise TaskEvolutionError(f"invalid primary workstream at event {index}")
        selected = event.get("selected_languages")
        if not isinstance(selected, list) or not selected or len(selected) > 64 or any(
            not isinstance(item, str) or not LANGUAGE_ID.fullmatch(item) for item in selected
        ) or len(set(selected)) != len(selected):
            raise TaskEvolutionError(f"invalid language set at event {index}")
        primary_language = event.get("primary_language")
        if not isinstance(primary_language, str) or not LANGUAGE_ID.fullmatch(primary_language) or primary_language not in selected:
            raise TaskEvolutionError(f"primary language missing or invalid at event {index}")
        event_outcome = event.get("outcome")
        if not isinstance(event_outcome, str) or event_outcome not in OUTCOMES:
            raise TaskEvolutionError(f"invalid outcome at event {index}")
        for digest_name in ("manifest_sha256", "result_sha256"):
            if not isinstance(event.get(digest_name), str) or not re.fullmatch(r"[0-9a-f]{64}", event[digest_name]):
                raise TaskEvolutionError(f"invalid {digest_name} at event {index}")
        checks = event.get("checks")
        observations = event.get("observations")
        insights = event.get("insights")
        if (
            not isinstance(checks, list)
            or len(checks) > 500
            or not isinstance(observations, list)
            or len(observations) > 100
            or not isinstance(insights, list)
            or len(insights) > 20
        ):
            raise TaskEvolutionError(f"invalid evidence arrays at event {index}")
        for check in checks:
            if not isinstance(check, dict) or set(check) != {"id", "status", "command"}:
                raise TaskEvolutionError(f"invalid check record at event {index}")
            if not isinstance(check["id"], str) or not isinstance(check["status"], str) or check["status"] not in CHECK_STATES or not isinstance(check["command"], str):
                raise TaskEvolutionError(f"invalid check fields at event {index}")
        if any(not isinstance(item, str) or len(item) > 2000 for item in observations) or any(not isinstance(item, str) for item in insights):
            raise TaskEvolutionError(f"invalid observation text at event {index}")
        recorded_at = event.get("recorded_at")
        revision = event.get("revision")
        if not isinstance(recorded_at, str) or not isinstance(revision, str) or len(revision) > 128:
            raise TaskEvolutionError(f"invalid event metadata at event {index}")
        try:
            datetime.fromisoformat(recorded_at)
        except ValueError as error:
            raise TaskEvolutionError(f"invalid event timestamp at event {index}") from error
        event_hash = event.get("event_hash")
        if not isinstance(event_hash, str) or not re.fullmatch(r"[0-9a-f]{64}", event_hash):
            raise TaskEvolutionError(f"invalid event hash at sequence {index}")
        payload = {key: item for key, item in event.items() if key != "event_hash"}
        expected = _sha256(previous.encode("ascii") + b"\n" + _canonical_json(payload))
        if event_hash != expected:
            raise TaskEvolutionError(f"event hash mismatch at sequence {index}")
        previous = event_hash
    if data["head_hash"] != previous:
        raise TaskEvolutionError("journal head hash does not match its final event")
    return previous


def _load_journal(path: Path) -> dict[str, Any]:
    if not path.exists():
        return _empty_journal()
    data, _ = _read_json(path, MAX_JOURNAL_BYTES)
    _verify_journal_data(data)
    return data


def _learning_insights(events: list[dict[str, Any]]) -> list[str]:
    recent = events[-50:]
    failures: Counter[str] = Counter()
    language_runs: Counter[str] = Counter()
    language_passes: Counter[str] = Counter()
    for event in recent:
        for language in event.get("selected_languages", []):
            language_runs[language] += 1
            if event.get("outcome") == "passed":
                language_passes[language] += 1
        for check in event.get("checks", []):
            if check.get("status") == "failed":
                failures[check["id"]] += 1
    insights: list[str] = []
    for check_id, count in sorted(failures.items()):
        if count >= 2:
            insights.append(
                f"Recurring failure: check '{check_id}' failed {count} times in the latest {len(recent)} task records; investigate before changing a language profile."
            )
    for language, count in sorted(language_runs.items()):
        passed = language_passes[language]
        if count >= 3 and passed == count:
            insights.append(
                f"Stable observation: '{language}' passed in all {count} of its latest-window task records; consider a reviewed conformance baseline, not an automatic maturity upgrade."
            )
    if not insights:
        insights.append("No repeated pattern is established yet; preserve the observation and collect more verified task evidence.")
    return insights[:20]


def _atomic_write(path: Path, payload: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=path.parent)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as handle:
            json.dump(payload, handle, ensure_ascii=False, sort_keys=True, indent=2)
            handle.write("\n")
            handle.flush()
            os.fsync(handle.fileno())
        try:
            os.chmod(temporary, 0o600)
        except OSError:
            pass
        os.replace(temporary, path)
    except BaseException:
        try:
            os.unlink(temporary)
        except OSError:
            pass
        raise


def record_task(manifest_path: Path, result_path: Path, journal_path: Path = DEFAULT_JOURNAL) -> dict[str, Any]:
    manifest, manifest_bytes = _read_json(manifest_path)
    result, result_bytes = _read_json(result_path)
    task = _validate_manifest(manifest)
    outcome = _validate_result(result)
    target = journal_path.expanduser()
    resolved_target = target.resolve()
    if resolved_target in {manifest_path.expanduser().resolve(), result_path.expanduser().resolve()}:
        raise TaskEvolutionError("journal path must not overwrite the task manifest or result")

    with _exclusive_lock(target):
        journal = _load_journal(target)
        previous = _verify_journal_data(journal)
        if len(journal["events"]) >= MAX_EVENTS:
            raise TaskEvolutionError("journal event limit reached")
        event: dict[str, Any] = {
            "schema": EVENT_SCHEMA,
            "sequence": len(journal["events"]) + 1,
            "task_id": task["task_id"],
            "repository": task["repository"],
            "task_kind": task["task_kind"],
            "primary_workstream": task["primary_workstream"],
            "primary_language": task["primary_language"],
            "selected_languages": task["selected_languages"],
            "outcome": outcome["outcome"],
            "revision": outcome["revision"],
            "manifest_sha256": _sha256(manifest_bytes),
            "result_sha256": _sha256(result_bytes),
            "checks": outcome["checks"],
            "observations": outcome["observations"],
            "recorded_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
            "previous_hash": previous,
        }
        event["insights"] = _learning_insights(journal["events"] + [event])
        event["event_hash"] = _sha256(previous.encode("ascii") + b"\n" + _canonical_json(event))
        journal["events"].append(event)
        journal["head_hash"] = event["event_hash"]
        _atomic_write(target, journal)
        return {"event": event, "summary": summarize_journal(journal), "journal": str(target)}


def summarize_journal(journal: dict[str, Any]) -> dict[str, Any]:
    _verify_journal_data(journal)
    runs: Counter[str] = Counter()
    passed: Counter[str] = Counter()
    failed: Counter[str] = Counter()
    outcomes = Counter(event["outcome"] for event in journal["events"])
    for event in journal["events"]:
        for language in event["selected_languages"]:
            runs[language] += 1
            if event["outcome"] == "passed":
                passed[language] += 1
            elif event["outcome"] == "failed":
                failed[language] += 1
    return {
        "events": len(journal["events"]),
        "head_hash": journal["head_hash"],
        "outcomes": dict(sorted(outcomes.items())),
        "languages": {
            language: {"runs": count, "passed": passed[language], "failed": failed[language]}
            for language, count in sorted(runs.items())
        },
        "insights": _learning_insights(journal["events"]),
        "promotion": "review-only; no automatic source or language-profile changes",
    }


def verify_journal(path: Path = DEFAULT_JOURNAL) -> dict[str, Any]:
    journal, _ = _read_json(path, MAX_JOURNAL_BYTES)
    head = _verify_journal_data(journal)
    return {"valid": True, "events": len(journal["events"]), "head_hash": head}


def load_summary(path: Path = DEFAULT_JOURNAL) -> dict[str, Any]:
    return summarize_journal(_load_journal(path))


def _print_json(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True))


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper-task-evolve", description="Record and inspect evidence-led language evolution across tasks.")
    commands = parser.add_subparsers(dest="command", required=True)

    record = commands.add_parser("record", help="append a verified task result to the language-society journal")
    record.add_argument("--manifest", type=Path, required=True)
    record.add_argument("--result", type=Path, required=True)
    record.add_argument("--journal", type=Path, default=DEFAULT_JOURNAL)
    record.add_argument("--json", action="store_true")

    verify = commands.add_parser("verify", help="verify the journal hash chain")
    verify.add_argument("--journal", type=Path, default=DEFAULT_JOURNAL)

    summary = commands.add_parser("summary", help="show accumulated language evidence and review suggestions")
    summary.add_argument("--journal", type=Path, default=DEFAULT_JOURNAL)
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "record":
            report = record_task(args.manifest, args.result, args.journal)
            if args.json:
                _print_json(report)
            else:
                event = report["event"]
                print(f"Recorded task {event['task_id']} as event #{event['sequence']} ({event['outcome']}).")
                print(f"Journal: {report['journal']}")
                for insight in event["insights"]:
                    print(f"Learning: {insight}")
            return 0
        if args.command == "verify":
            _print_json(verify_journal(args.journal))
            return 0
        _print_json(load_summary(args.journal))
        return 0
    except (OSError, TaskEvolutionError, OverflowError) as error:
        print(f"reaper-task-evolve: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
