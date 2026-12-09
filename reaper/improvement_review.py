"""Four-lens, evidence-first review gate for Reaper improvement proposals.

The four lenses are an engineering metaphor inspired by an allegorical text,
not a neuroscience model. This module validates proposals only: it never
creates, applies, executes, or merges source patches.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath, PureWindowsPath
from typing import Any, Mapping

PROPOSAL_SCHEMA = "reaper.improvement-proposal.v1"
REVIEW_SCHEMA = "reaper.improvement-review.v1"
MAX_PROPOSAL_BYTES = 1024 * 1024
MAX_FILES, MAX_SECONDS, MAX_RETRIES = 20, 120, 2
MAX_FILE_BYTES, MAX_TOTAL_BYTES = 8 * 1024 * 1024, 32 * 1024 * 1024
_HASH = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_ID = re.compile(r"^[a-z][a-z0-9._-]{2,95}$")


class ImprovementReviewError(ValueError):
    """Invalid proposal or inaccessible proposal file."""


def _text(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _integer(value: Any, low: int, high: int) -> bool:
    return isinstance(value, int) and not isinstance(value, bool) and low <= value <= high


def _strings(value: Any, low: int = 1, high: int = 64) -> bool:
    return (isinstance(value, list) and low <= len(value) <= high
            and all(_text(item) for item in value)
            and len({item.strip() for item in value}) == len(value))


def _path(value: Any) -> bool:
    if not _text(value):
        return False
    raw = value.strip()
    posix, windows = PurePosixPath(raw), PureWindowsPath(raw)
    return (len(raw) <= 512 and "\\" not in raw and "\x00" not in raw
            and not any(ord(c) < 32 for c in raw) and not posix.is_absolute()
            and not windows.is_absolute() and not windows.drive
            and all(part not in {"", ".", ".."} for part in raw.split("/")))


def _shape(value: Any, required: set[str]) -> bool:
    return isinstance(value, dict) and set(value) == required


def review_proposal(proposal: Mapping[str, Any]) -> dict[str, Any]:
    """Return a deterministic policy report; never mutate the proposal."""
    if not isinstance(proposal, Mapping):
        raise ImprovementReviewError("proposal root must be an object")
    findings: list[dict[str, str]] = []

    def add(lens: str, code: str, severity: str, message: str) -> None:
        findings.append({"lens": lens, "code": code, "severity": severity, "message": message})

    # WHITE: observable problem, expected behavior, exact evidence and bounded scope.
    w = "white.semantic-precision"
    allowed_fields = {"schema", "proposal_id", "title", "problem", "expected_behavior", "evidence", "scope", "reasoning", "cost", "compatibility", "verification", "provenance", "rollback"}
    if set(proposal) != allowed_fields:
        add(w, "RPR-IMP-0000", "block", "proposal fields must match the versioned contract exactly")
    if proposal.get("schema") != PROPOSAL_SCHEMA: add(w, "RPR-IMP-0001", "block", "unsupported proposal schema")
    if not isinstance(proposal.get("proposal_id"), str) or not _ID.fullmatch(proposal.get("proposal_id", "")): add(w, "RPR-IMP-0002", "block", "proposal_id must be a stable lowercase ID")
    if not _text(proposal.get("title")) or len(proposal.get("title", "")) > 160: add(w, "RPR-IMP-0003", "block", "title must contain 1–160 characters")
    if not _text(proposal.get("problem")): add(w, "RPR-IMP-0004", "block", "problem must be observable and concrete")
    if not _text(proposal.get("expected_behavior")): add(w, "RPR-IMP-0005", "block", "expected_behavior must be testable")
    evidence = proposal.get("evidence")
    evidence_paths: set[str] = set()
    if not isinstance(evidence, list) or not 1 <= len(evidence) <= 64:
        add(w, "RPR-IMP-0006", "block", "evidence must contain 1–64 records")
    else:
        for i, record in enumerate(evidence):
            if not _shape(record, {"path", "sha256", "observation"}):
                add(w, "RPR-IMP-0007", "block", f"evidence[{i}] has an invalid shape"); continue
            path = record.get("path")
            if not _path(path): add(w, "RPR-IMP-0008", "block", f"evidence[{i}] path is unsafe")
            elif path in evidence_paths: add(w, "RPR-IMP-0009", "block", f"duplicate evidence path: {path}")
            else: evidence_paths.add(path)
            if not isinstance(record.get("sha256"), str) or not _SHA256.fullmatch(record.get("sha256", "")): add(w, "RPR-IMP-0010", "block", f"evidence[{i}] requires SHA-256")
            if not _text(record.get("observation")): add(w, "RPR-IMP-0011", "block", f"evidence[{i}] requires an observation")

    scope = proposal.get("scope")
    if not _shape(scope, {"files", "max_files", "max_seconds", "max_retries", "effects"}):
        add(w, "RPR-IMP-0012", "block", "scope must declare files, budgets and effects"); scope = {}
    files = scope.get("files", [])
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_FILES or any(not _path(p) for p in files):
        add(w, "RPR-IMP-0013", "block", f"scope.files must contain 1–{MAX_FILES} safe paths")
    elif len(set(files)) != len(files): add(w, "RPR-IMP-0014", "block", "scope.files contains duplicates")
    if not _integer(scope.get("max_files"), 1, MAX_FILES) or (isinstance(files, list) and len(files) > scope.get("max_files", 0)):
        add(w, "RPR-IMP-0015", "block", "max_files must cover scope and stay within 20")
    if not _integer(scope.get("max_seconds"), 1, MAX_SECONDS): add(w, "RPR-IMP-0016", "block", "max_seconds must be between 1 and 120")
    if not _integer(scope.get("max_retries"), 0, MAX_RETRIES): add(w, "RPR-IMP-0017", "block", "max_retries must be between 0 and 2")
    if not _strings(scope.get("effects"), 0, 32): add(w, "RPR-IMP-0018", "block", "effects must be a unique list; [] means pure")

    # RED: an explicit hypothesis must survive alternatives and counter-evidence.
    r = "red.conflict-and-uncertainty"
    reasoning = proposal.get("reasoning")
    if not _shape(reasoning, {"hypothesis", "alternatives", "counter_evidence", "confidence"}):
        add(r, "RPR-IMP-0101", "block", "reasoning must include hypothesis, alternatives, counter-evidence and confidence")
    else:
        if not _text(reasoning.get("hypothesis")): add(r, "RPR-IMP-0102", "block", "reasoning.hypothesis is required")
        if not _strings(reasoning.get("alternatives"), 1, 16): add(r, "RPR-IMP-0103", "block", "at least one alternative is required")
        if not _strings(reasoning.get("counter_evidence"), 1, 16): add(r, "RPR-IMP-0104", "block", "counter-evidence or a disconfirming condition is required")
        if not isinstance(reasoning.get("confidence"), str) or reasoning.get("confidence") not in {"low", "medium", "high"}: add(r, "RPR-IMP-0105", "block", "confidence must be low, medium or high")
        elif reasoning["confidence"] == "high" and (not isinstance(evidence, list) or len(evidence) < 2): add(r, "RPR-IMP-0106", "block", "high confidence requires at least two evidence records")

    # BLACK: complexity and performance claims pay a measurable cost.
    b = "black.cost-and-complexity"
    cost = proposal.get("cost")
    if not _shape(cost, {"complexity", "rationale", "performance_claim", "benchmark"}):
        add(b, "RPR-IMP-0201", "block", "cost must declare complexity, rationale and benchmark policy")
    else:
        if not isinstance(cost.get("complexity"), str) or cost.get("complexity") not in {"lower", "same", "higher", "unknown"}: add(b, "RPR-IMP-0202", "block", "complexity must be lower, same, higher or unknown")
        if not _text(cost.get("rationale")): add(b, "RPR-IMP-0203", "block", "cost rationale is required")
        if not isinstance(cost.get("performance_claim"), bool): add(b, "RPR-IMP-0204", "block", "performance_claim must be boolean")
        benchmark = cost.get("benchmark")
        if cost.get("performance_claim") is True:
            if not _shape(benchmark, {"workload_id", "environment", "baseline_ms", "candidate_ms", "samples"}): add(b, "RPR-IMP-0205", "block", "performance claims require reproducible benchmark data")
            else:
                for key in ("baseline_ms", "candidate_ms"):
                    value = benchmark.get(key)
                    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value) or value <= 0: add(b, "RPR-IMP-0206", "block", f"benchmark {key} must be finite and positive")
                if not _text(benchmark.get("workload_id")) or not _text(benchmark.get("environment")): add(b, "RPR-IMP-0207", "block", "benchmark workload and environment are required")
                if not _integer(benchmark.get("samples"), 3, 100000): add(b, "RPR-IMP-0208", "block", "benchmark requires at least three samples")
        elif benchmark is not None: add(b, "RPR-IMP-0209", "block", "benchmark must be null without a performance claim")
        if cost.get("complexity") == "unknown": add(b, "RPR-IMP-0210", "warning", "complexity is unknown; inspect maintainability cost")

    # PALE: preserve provenance, interface identity, conformance and recovery.
    p = "pale.provenance-and-continuity"
    provenance = proposal.get("provenance")
    digest_paths: set[str] = set()
    if not _shape(provenance, {"base_commit", "source_digests"}): add(p, "RPR-IMP-0301", "block", "provenance must identify base commit and source digests")
    else:
        if not isinstance(provenance.get("base_commit"), str) or not _HASH.fullmatch(provenance.get("base_commit", "")): add(p, "RPR-IMP-0302", "block", "base_commit must be a lowercase Git object ID")
        records = provenance.get("source_digests")
        if not isinstance(records, list) or not 1 <= len(records) <= MAX_FILES: add(p, "RPR-IMP-0303", "block", "source_digests must contain 1–20 records")
        else:
            for i, record in enumerate(records):
                if not _shape(record, {"path", "sha256"}): add(p, "RPR-IMP-0304", "block", f"source_digests[{i}] has an invalid shape"); continue
                path = record.get("path")
                if not _path(path): add(p, "RPR-IMP-0305", "block", f"source_digests[{i}] path is unsafe")
                elif path in digest_paths: add(p, "RPR-IMP-0306", "block", f"duplicate source digest: {path}")
                else: digest_paths.add(path)
                if not isinstance(record.get("sha256"), str) or not _SHA256.fullmatch(record.get("sha256", "")): add(p, "RPR-IMP-0307", "block", f"source_digests[{i}] requires SHA-256")
        if isinstance(files, list) and not set(x for x in files if isinstance(x, str)).issubset(digest_paths): add(p, "RPR-IMP-0308", "block", "each changed file needs a base digest")
        if isinstance(evidence, list) and any(isinstance(e, dict) and isinstance(e.get("path"), str) and e["path"] not in digest_paths for e in evidence): add(p, "RPR-IMP-0309", "block", "each evidence file needs a base digest")
    compatibility = proposal.get("compatibility")
    if not _shape(compatibility, {"status", "interfaces", "notes"}): add(p, "RPR-IMP-0310", "block", "compatibility must declare status, interfaces and notes")
    else:
        if not isinstance(compatibility.get("status"), str) or compatibility.get("status") not in {"unchanged", "versioned"}: add(p, "RPR-IMP-0311", "block", "compatibility status must be unchanged or versioned")
        if not _strings(compatibility.get("interfaces"), 0, 64): add(p, "RPR-IMP-0312", "block", "compatibility.interfaces must be a unique list")
        if compatibility.get("status") == "versioned" and not compatibility.get("interfaces"): add(p, "RPR-IMP-0313", "block", "versioned changes must name interfaces")
        if not _text(compatibility.get("notes")): add(p, "RPR-IMP-0314", "block", "compatibility notes are required")
    verification = proposal.get("verification")
    if not _shape(verification, {"test_ids", "negative_tests", "boundary_tests", "backends"}): add(p, "RPR-IMP-0315", "block", "verification must declare test IDs, negative/boundary tests and backends")
    else:
        if not _strings(verification.get("test_ids"), 1, 128): add(p, "RPR-IMP-0316", "block", "at least one stable test ID is required")
        if verification.get("negative_tests") is not True: add(p, "RPR-IMP-0317", "block", "negative/error-path tests are required")
        if verification.get("boundary_tests") is not True: add(p, "RPR-IMP-0318", "block", "boundary/resource tests are required")
        if not _strings(verification.get("backends"), 1, 16): add(p, "RPR-IMP-0319", "block", "tested backends must be named")
    if not _text(proposal.get("rollback")): add(p, "RPR-IMP-0320", "block", "rollback procedure is required")

    lens_ids = ("white.semantic-precision", "red.conflict-and-uncertainty", "black.cost-and-complexity", "pale.provenance-and-continuity")
    lenses = []
    for lens in lens_ids:
        own = [f for f in findings if f["lens"] == lens]
        status = "blocked" if any(f["severity"] == "block" for f in own) else "warning" if own else "pass"
        lenses.append({"id": lens, "status": status, "findings": own})
    warnings = sum(f["severity"] == "warning" for f in findings)
    blockers = sum(f["severity"] == "block" for f in findings)
    lenses.append({"id": "meta.self-review", "status": "pass", "findings": [
        {"code": "RPR-IMP-0401", "severity": "info", "message": "structural policy validation is not proof of correctness"},
        {"code": "RPR-IMP-0402", "severity": "info", "message": "a passing proposal is eligible only for independent human review"},
    ]})
    ready = blockers == 0
    return {
        "schema": REVIEW_SCHEMA, "version": 1,
        "proposal_id": proposal.get("proposal_id", "") if isinstance(proposal.get("proposal_id"), str) else "",
        "verdict": "ready_for_human_review" if ready and not warnings else "review_required" if ready else "blocked",
        "accepted_for_human_review": ready, "automatic_apply": False, "automatic_merge": False,
        "summary": {"blocking_findings": blockers, "warnings": warnings,
                    "four_lenses_passed": sum(x["status"] == "pass" for x in lenses[:4]), "four_lenses_total": 4},
        "lenses": lenses,
        "findings": sorted(findings, key=lambda x: (x["lens"], x["code"], x["message"])),
        "policy": "Four engineering lenses inspired by allegory; not neuroscience, proof, patch generator, sandbox or merge authority.",
    }


def verify_proposal_against_root(proposal: Mapping[str, Any], root: str | Path) -> dict[str, Any]:
    """Read-only verify of base HEAD and exact file hashes; no repository code is run."""
    requested = Path(root).expanduser()
    if requested.is_symlink(): return {"status": "blocked", "findings": ["repository root must not be a symbolic link"]}
    try: project = requested.resolve(strict=True)
    except OSError as error: return {"status": "blocked", "findings": [f"cannot resolve repository root: {error}"]}
    if not project.is_dir(): return {"status": "blocked", "findings": ["repository root must be a directory"]}
    try:
        result = subprocess.run(["git", "rev-parse", "HEAD"], cwd=project, capture_output=True, text=True, timeout=5, check=False, shell=False)
    except (OSError, subprocess.TimeoutExpired) as error: return {"status": "blocked", "findings": [f"cannot verify Git HEAD: {error}"]}
    if result.returncode: return {"status": "blocked", "findings": ["repository root is not a readable Git checkout"]}
    actual = result.stdout.strip().lower()
    provenance = proposal.get("provenance") if isinstance(proposal, Mapping) else None
    expected = provenance.get("base_commit") if isinstance(provenance, dict) else None
    findings = []
    if expected != actual: findings.append(f"base commit mismatch: proposal={expected!r}, checkout={actual}")
    records = provenance.get("source_digests", []) if isinstance(provenance, dict) else []
    checked = total = 0
    if not isinstance(records, list) or len(records) > MAX_FILES:
        return {"status": "blocked", "base_commit": actual, "files_checked": 0, "findings": ["source digest record count exceeds the verification budget"]}
    for record in records:
        if not isinstance(record, dict) or not _path(record.get("path")) or not isinstance(record.get("sha256"), str) or not _SHA256.fullmatch(record.get("sha256", "")):
            findings.append("invalid source digest record"); continue
        relative = record["path"]
        target = project.joinpath(*PurePosixPath(relative).parts)
        try:
            cursor, linked = project, False
            for part in PurePosixPath(relative).parts:
                cursor = cursor / part
                if cursor.is_symlink(): linked = True; break
            if linked or not target.is_file(): findings.append(f"missing, non-regular or symlink source: {relative}"); continue
            size = target.stat().st_size
            if size > MAX_FILE_BYTES or total + size > MAX_TOTAL_BYTES: findings.append(f"source verification byte budget exceeded: {relative}"); continue
            resolved = target.resolve(strict=True)
            if os.path.commonpath((str(project), str(resolved))) != str(project): findings.append(f"source path escapes repository: {relative}"); continue
            digest = hashlib.sha256()
            with target.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""): digest.update(chunk)
            checked += 1; total += size
            if digest.hexdigest() != record["sha256"]: findings.append(f"source digest mismatch: {relative}")
        except (OSError, ValueError) as error: findings.append(f"cannot verify {relative}: {error}")
    return {"status": "verified" if not findings and checked == len(records) and checked else "blocked",
            "base_commit": actual, "files_checked": checked, "findings": findings}


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result = {}
    for key, value in pairs:
        if key in result: raise ImprovementReviewError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def load_proposal(path: str | Path) -> dict[str, Any]:
    requested = Path(path).expanduser()
    if requested.is_symlink(): raise ImprovementReviewError("proposal file must not be a symbolic link")
    try:
        if not requested.is_file(): raise ImprovementReviewError("proposal path must be a regular file")
        if requested.stat().st_size > MAX_PROPOSAL_BYTES: raise ImprovementReviewError("proposal exceeds 1 MiB")
        value = json.loads(requested.read_text(encoding="utf-8"), object_pairs_hook=_unique_object)
    except (OSError, UnicodeError, json.JSONDecodeError, ImprovementReviewError) as error:
        raise ImprovementReviewError(f"cannot read proposal: {error}") from error
    if not isinstance(value, dict): raise ImprovementReviewError("proposal root must be an object")
    return value


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper review-proposal", description="Validate a bounded improvement proposal through four engineering lenses.")
    parser.add_argument("proposal", metavar="FILE.json")
    parser.add_argument("--root", metavar="REPOSITORY", help="verify base commit and source hashes against a local Git checkout")
    args = parser.parse_args(argv)
    try:
        proposal = load_proposal(args.proposal)
        report = review_proposal(proposal)
        if args.root:
            check = verify_proposal_against_root(proposal, args.root)
            report["repository_verification"] = check
            if check["status"] != "verified":
                report["verdict"] = "blocked"; report["accepted_for_human_review"] = False
    except ImprovementReviewError as error:
        print(f"reaper review-proposal: {error}", file=sys.stderr); return 2
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 0 if report["accepted_for_human_review"] else 1
