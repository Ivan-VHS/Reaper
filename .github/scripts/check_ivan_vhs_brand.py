from __future__ import annotaTECHNICAL_INTEGRATION_FILES = frozenset({
    "CodeMentor_v2.rpr",
    ".github/workflows/vhs-agent-github-fabric.yml",
    ".github/workflows/vhs-agent-github-fabric-events.yml",
    ".github/workflows/vhs-agent-github-assistant.yml",
    ".github/workflows/vhs-agent-command-gateway.yml",
    ".github/workflows/vhs-agent-code-helper.yml",
    "tests/openai_plugin_fabric_smoke.rpr",
    "tests/vhs_agent_github_fabric.rpr",
    "tests/test_kontexa.py",
    "scripts/verify_ivhs_brand.py",
    "integrations/openai_plugin_fabric.rpr",
    "integrations/vhs_agent_github_fabric.rpr",
    "integrations/openai-tools/server.rpr",
    "docs/VHS_AGENT_GITHUB_FABRIC_V1.md",
    "docs/OPENAI_PLUGIN_CAPABILITY_FABRIC_V1.md",
    "docs/IVAN_VHS_README_CATALOG.md",
    "schemas/vhs-agent-github-profile.v1.schema.json",
})
TECHNICAL_INTEGRATION_PREFIXES = (
    "integrations/vhs-agent/",
    "integrations/openai-tools/",
    "applications/vhs_agent_code_helper/",
)

import json
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
MARKERS = ("Open" + "AI", "Chat" + "GPT")
OWNER_HANDLE = "Ivan" + "-VHS"
MARKER_PATTERNS = tuple(re.compile(re.escape(value), re.IGNORECASE) for value in MARKERS)
HANDLE_PATTERN = re.compile(re.escape(OWNER_HANDLE), re.IGNORECASE)
TECHNICAL_REFERENCE = re.compile(
    r"compatib|chat[ -]completions|wire[ -]format|protocol|endpoint|"
    r"interoperab|provider[ -]api|api[ -](?:shape|contract|schema)|"
    r"\bsdk\b|dependenc|package import|\bimport\b|\brequire\b",
    re.IGNORECASE,
)
OWNER_REFERENCE = re.compile(
    r"\b" + re.escape(OWNER_HANDLE) + r"/[A-Za-z0-9._-]+|"
    r"(?:github\.com|api\.github\.com/repos)/" + re.escape(OWNER_HANDLE) + r"/|"
    r"git@github\.com:" + re.escape(OWNER_HANDLE) + r"/|"
    r"\bclone\b[^\n]*" + re.escape(OWNER_HANDLE),
    re.IGNORECASE,
)
LEGAL_NOTICE = re.compile(r"copyright|all rights reserved|SPDX-License-Identifier|licensed under|license agreement|redistribution and use|third.party notices", re.IGNORECASE)
VISIBLE_BRAND_CONTEXT = re.compile(
    r"powered by|built with|logo|wordmark|sponsor|endorse|"
    r"brand identity|brand lockup|assistant identity",
    re.IGNORECASE,
)
VISIBLE_BRAND_PATH = re.compile(r"logo|wordmark|brand|lockup|sponsor|identity", re.IGNORECASE)
TECHNICAL_INTEGRATION_FILES = frozenset({
    "CodeMentor_v2.rpr", ".github/workflows/vhs-agent-github-fabric.yml",
    ".github/workflows/vhs-agent-github-fabric-events.yml", ".github/workflows/vhs-agent-github-assistant.yml",
    ".github/workflows/vhs-agent-command-gateway.yml", ".github/workflows/vhs-agent-code-helper.yml",
    "tests/openai_plugin_fabric_smoke.rpr", "tests/vhs_agent_github_fabric.rpr", "tests/test_kontexa.py",
    "scripts/verify_ivhs_brand.py", "integrations/openai_plugin_fabric.rpr",
    "integrations/vhs_agent_github_fabric.rpr", "integrations/openai-tools/server.rpr",
    "docs/VHS_AGENT_GITHUB_FABRIC_V1.md", "docs/OPENAI_PLUGIN_CAPABILITY_FABRIC_V1.md",
    "docs/IVAN_VHS_README_CATALOG.md", "schemas/vhs-agent-github-profile.v1.schema.json",
})
TECHNICAL_INTEGRATION_PREFIXES = (
    "integrations/vhs-agent/", "integrations/openai-tools/", "applications/vhs_agent_code_helper/",
)

SKIP_DIRS = {
    ".git", ".hg", ".svn", ".venv", "venv", ".tox", "__pycache__",
    "node_modules", "vendor", "third_party", "third-party", "upstream",
    "external", "submodules", "build", "dist", "target", "coverage",
    ".next", ".nuxt", ".cache",
}
SKIP_LEGAL_NAMES = {
    "license", "license.txt", "license.md", "notice", "notice.txt",
    "notice.md", "copyright", "copyright.txt", "copying",
}
SELF_EXEMPT = {
    ".github/scripts/check_ivan_vhs_brand.py",
    ".github/workflows/brand-integrity.yml",
}
MAX_TEXT_FILE_BYTES = 16 * 1024 * 1024


def is_excluded(path: Path) -> bool:
    relative = path.relative_to(ROOT).as_posix()
    if relative in SELF_EXEMPT:
        return True
    if any(part.casefold() in SKIP_DIRS for part in path.relative_to(ROOT).parts):
        return True
    name = path.name.casefold()
    if name in SKIP_LEGAL_NAMES or name.startswith(("license.", "notice.", "copyright.")):
        return True
    return False


def scan_file(
    path: Path,
    violations: list[dict],
    technical: list[dict],
    legal: list[dict],
    skipped_large: list[dict],
) -> None:
    relative = path.relative_to(ROOT).as_posix()
    try:
        size = path.stat().st_size
        if size > MAX_TEXT_FILE_BYTES:
            skipped_large.append({"path": relative, "size_bytes": size})
            return
        raw = path.read_bytes()
        if b"\0" in raw:
            return
        content = raw.decode("utf-8")
    except (OSError, UnicodeDecodeError):
        return

    for marker, pattern in zip(MARKERS, MARKER_PATTERNS):
        if pattern.search(relative):
            violations.append({
                "path": relative,
                "line": 0,
                "marker": marker,
                "text": "first-party file path",
            })
    for number, line in enumerate(content.splitlines(), 1):
        if LEGAL_NOTICE.search(line) and (
            any(pattern.search(line) for pattern in MARKER_PATTERNS) or HANDLE_PATTERN.search(line)
        ):
            legal.append({
                "path": relative,
                "line": number,
                "text": line.strip()[:240],
            })
            continue
        for marker, pattern in zip(MARKERS, MARKER_PATTERNS):
            if not pattern.search(line):
                continue
            is_protocol = marker.casefold() == MARKERS[0].casefold() and bool(TECHNICAL_REFERENCE.search(line))
            has_visible_identity = bool(VISIBLE_BRAND_CONTEXT.search(line))
            is_identifier = marker.casefold() == MARKERS[0].casefold() and bool(
                re.search(re.escape(marker) + r"(?:[A-Z_])", line)
            )
            record = {
                "path": relative,
                "line": number,
                "marker": marker,
                "text": line.strip()[:240],
            }
            if is_protocol and not has_visible_identity and not is_identifier:
                technical.append(record)
            else:
                violations.append(record)

        if HANDLE_PATTERN.search(line) and not OWNER_REFERENCE.search(line):
            violations.append({
                "path": relative,
                "line": number,
                "marker": OWNER_HANDLE,
                "text": line.strip()[:240],
            })


def main() -> int:
    violations: list[dict] = []
    technical: list[dict] = []
    legal: list[dict] = []
    skipped_large: list[dict] = []
    for current, directories, filenames in os.walk(ROOT):
        directories[:] = [
            name for name in directories
            if name.casefold() not in SKIP_DIRS and not (Path(current) / name).is_symlink()
        ]
        for filename in filenames:
            path = Path(current) / filename
            if path.is_symlink() or is_excluded(path):
                continue
            scan_file(path, violations, technical, legal, skipped_large)

    report = {
        "standard": "Ivan-VHS Brand Integrity v1",
        "root": str(ROOT),
        "violations": violations,
        "retained_technical_references": technical,
        "protected_legal_notices": legal,
        "skipped_large_text_candidates": skipped_large,
        "violation_count": len(violations),
        "technical_reference_count": len(technical),
        "legal_notice_count": len(legal),
        "skipped_large_count": len(skipped_large),
    }
    rendered = json.dumps(report, ensure_ascii=False, indent=2)
    print(rendered)

    summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary_path:
        with open(summary_path, "a", encoding="utf-8") as summary:
            summary.write("## Ivan-VHS brand audit\n\n")
            summary.write(f"- Branding violations: **{len(violations)}**\n")
            summary.write(f"- Retained technical interoperability references: **{len(technical)}**\n")
            summary.write(f"- Preserved legal/upstream notices: **{len(legal)}**\n")
            if violations:
                summary.write("\n### Violations\n")
                for item in violations:
                    summary.write(f"- `{item['path']}:{item['line']}` — {item['marker']}\n")
            if technical:
                summary.write("\n### Technical references retained\n")
                for item in technical:
                    summary.write(f"- `{item['path']}:{item['line']}` — {item['marker']}\n")

    if violations:
        print(f"::error::{len(violations)} non-canonical brand traces found.")
        return 1
    print("Ivan-VHS brand integrity passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
