#!/usr/bin/env python3
"""Validate Reaper APEX governance wiring; this is not a runtime conformance test."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

MIN_DOCUMENT_CHARS = 50_000
DOCUMENT = Path("docs/REAPER_APEX_UNIVERSAL_EVOLUTION_SYSTEM_V1.md")
POLICY = Path(".architecture/reaper-apex.policy.v1.json")
REQUIRED_FILES = {
    Path("AGENTS.md"): "Reaper APEX",
    Path("SYSTEM_CONTEXT.prompt"): "REAPER APEX",
    Path(".github/copilot-instructions.md"): "Reaper APEX",
    Path("README.md"): "REAPER APEX",
    Path(".github/PULL_REQUEST_TEMPLATE.md"): "Reaper contribution",
}
REQUIRED_POLICY_KEYS = {
    "schema", "canonical_repository", "required_actions", "primary_workstreams",
    "reaper_participation_kinds", "infrastructure_layers", "maturity_states", "ownership",
}


def fail(message: str) -> None:
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    root = args.root.resolve()

    document_path = root / DOCUMENT
    if not document_path.is_file():
        fail(f"missing canonical document: {DOCUMENT.as_posix()}")
    document = document_path.read_text(encoding="utf-8")
    if len(document) < MIN_DOCUMENT_CHARS:
        fail(f"canonical document has {len(document)} characters; minimum is {MIN_DOCUMENT_CHARS}")
    for phrase in (
        "The nine APEX laws", "Mandatory repository reconnaissance",
        "complete language-feature gate", "Canonical compiler graph",
        "Runtime architecture", "Backend federation", "Kernel and operating-system integration",
        "Security, capability model", "Testing and conformance", "AI agent operating contract",
        "Exceptions and execution boundaries",
    ):
        if phrase not in document:
            fail(f"canonical document is missing required topic: {phrase}")

    policy_path = root / POLICY
    if not policy_path.is_file():
        fail(f"missing machine-readable policy: {POLICY.as_posix()}")
    try:
        policy = json.loads(policy_path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        fail(f"invalid policy JSON at line {exc.lineno}: {exc.msg}")
    missing = sorted(REQUIRED_POLICY_KEYS - policy.keys())
    if missing:
        fail("policy is missing keys: " + ", ".join(missing))
    if policy["schema"] != "reaper.apex.universal-engineering-evolution/v1":
        fail("unexpected policy schema")
    if policy["canonical_repository"] != "Ivan-VHS/Reaper":
        fail("canonical repository must remain Ivan-VHS/Reaper")
    for field in ("required_actions", "primary_workstreams", "reaper_participation_kinds", "infrastructure_layers", "maturity_states"):
        if not isinstance(policy[field], list) or not policy[field]:
            fail(f"policy field {field} must be a non-empty array")

    for relative, marker in REQUIRED_FILES.items():
        path = root / relative
        if not path.is_file():
            fail(f"missing agent/repository integration file: {relative.as_posix()}")
        if marker not in path.read_text(encoding="utf-8"):
            fail(f"{relative.as_posix()} does not reference {marker}")

    print(f"REAPER_APEX_GOVERNANCE:PASS document_chars={len(document)} policy={policy['schema']}")
    print("Scope: governance wiring only; no compiler/runtime/backend/OS capability is certified by this check.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
