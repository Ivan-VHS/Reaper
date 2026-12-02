#!/usr/bin/env python3
"""Validate the repository-local OMEGA merge and dependency-update contract."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GITHUB = ROOT / ".github"


def fail(message: str) -> None:
    print(f"[automation-contract] ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def read(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"cannot read {path.relative_to(ROOT)}: {exc}")


def unquote(value: str) -> str:
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
        return value[1:-1]
    return value


policy_path = GITHUB / "auto-merge-omega-policy.v1.json"
auto_merge_path = GITHUB / "auto-merge-omega.sh"
auto_merge_workflow_path = GITHUB / "workflows" / "verified-auto-merge.yml"
dependabot_path = GITHUB / "dependabot.yml"

try:
    policy = json.loads(read(policy_path))
except json.JSONDecodeError as exc:
    fail(f"invalid auto-merge policy JSON: {exc}")

if policy.get("schema_version") != 1:
    fail("unsupported auto-merge policy schema")
if policy.get("base_branch") != "main" or policy.get("merge_method") != "squash":
    fail("policy must target main and use squash merges")
if policy.get("require_current_head_approval") is not True:
    fail("approval must be attached to the exact current PR head")
if policy.get("require_resolved_review_threads") is not True:
    fail("unresolved review threads must block auto-merge")
if policy.get("allow_fork_prs") is not False:
    fail("privileged auto-merge must exclude fork-origin PRs")

require_human = policy.get("require_human_approval") is True
require_copilot = policy.get("require_copilot_approval") is True
if not (require_human or require_copilot):
    fail("at least one independent review gate must be required")

required_workflows = policy.get("required_workflows")
if not isinstance(required_workflows, list) or not required_workflows:
    fail("required_workflows must be a non-empty array")
if any(not isinstance(name, str) or not name.strip() for name in required_workflows):
    fail("required_workflows contains an empty or non-string entry")
if len(required_workflows) != len(set(required_workflows)):
    fail("required_workflows contains duplicate workflow names")

workflow_names: set[str] = set()
workflow_dir = GITHUB / "workflows"
for workflow_path in sorted((*workflow_dir.glob("*.yml"), *workflow_dir.glob("*.yaml"))):
    source = read(workflow_path)
    match = re.search(r"(?m)^name:\s*(.*?)\s*$", source)
    if match:
        workflow_names.add(unquote(match.group(1)))
missing = sorted(set(required_workflows) - workflow_names)
if missing:
    fail("required workflow name(s) do not exist: " + ", ".join(missing))

merge_script = read(auto_merge_path)
for token, description in (
    ("current_head", "current-head recheck"),
    ("final_head", "final-head recheck"),
    ("reviewThreads", "review-thread inspection"),
    ("check-runs", "commit check inspection"),
    ("/statuses?per_page=100", "commit status inspection"),
    ("--match-head-commit", "exact-head merge guard"),
    ("--auto --squash", "native squash auto-merge"),
):
    if token not in merge_script:
        fail(f"auto-merge script is missing {description}")

if require_human and "missing-current-head-human-approval" not in merge_script:
    fail("human approval policy is not enforced by the auto-merge script")
if require_copilot:
    if "missing-current-head-copilot-approval" not in merge_script:
        fail("Copilot approval policy is not enforced by the auto-merge script")
    copilot_path = workflow_dir / "copilot-auto-review.yml"
    if not copilot_path.is_file():
        fail("Copilot approval is required but copilot-auto-review.yml is missing")
    copilot = read(copilot_path)
    for token in ("pull_request:", "copilot-code-review", "PR_HEAD_SHA", "current_head"):
        if token not in copilot:
            fail(f"Copilot review workflow is missing {token!r}")

auto_workflow = read(auto_merge_workflow_path)
for token, description in (
    ('cron: "*/5 * * * *"', "five-minute safety scan"),
    ("pull_request_review:", "review-event reevaluation"),
    ("workflow_dispatch:", "manual recovery entry point"),
    ("bash .github/auto-merge-omega.sh", "guarded merge evaluator"),
    (".github/workflows/**", "validation on workflow changes"),
    (".github/dependabot.yml", "validation on Dependabot configuration changes"),
):
    if token not in auto_workflow:
        fail(f"verified auto-merge workflow is missing {description}")
if "python3 .github/scripts/validate_automation_contract.py" not in auto_workflow:
    fail("verified auto-merge workflow does not execute this contract validator")

branch_sync_path = workflow_dir / "update-behind-pr-branches.yml"
if branch_sync_path.is_file():
    branch_sync = read(branch_sync_path)
    for token, description in (
        ("pull_request_target:", "base-context branch update trigger"),
        ('cron: "17 * * * *"', "hourly branch synchronization"),
        ("workflow_dispatch:", "manual branch-sync recovery"),
        ("contents: write", "explicit contents permission"),
        ("pull-requests: write", "explicit pull-request permission"),
        ("head.repo.full_name == github.repository", "same-repository restriction"),
        ('"$base_ref" != "main"', "main-target restriction"),
        ('"$draft" != "false"', "draft-PR exclusion"),
        ("PR_HEAD_SHA", "event-head SHA snapshot"),
        ("expected_head_sha=$current_sha", "compare-and-swap head guard"),
        ("compare/main...", "ancestry comparison"),
        ('"$state" == "dirty"', "conflict exclusion"),
    ):
        if token not in branch_sync:
            fail(f"PR branch updater is missing {description}")
    if "actions/checkout@" in branch_sync:
        fail("PR branch updater must not check out or execute untrusted PR code")

# Only GitHub Actions are managed here; package manifests remain repo-specific.
dependabot = read(dependabot_path)
for token, description in (
    ("version: 2", "Dependabot schema v2"),
    ('package-ecosystem: "github-actions"', "GitHub Actions ecosystem"),
    ('directory: "/"', "root workflow directory"),
    ('interval: "weekly"', "weekly update cadence"),
    ('timezone: "Europe/Kyiv"', "explicit local timezone"),
    ("open-pull-requests-limit: 3", "bounded open update PR count"),
):
    if token not in dependabot:
        fail(f"Dependabot configuration is missing {description}")

mode = "human" if require_human else "Copilot"
print(
    "[automation-contract] PASS: "
    f"{len(required_workflows)} required workflow(s), {mode} review gate, "
    "head-SHA/review/check/status guards, weekly GitHub Actions updates"
)
