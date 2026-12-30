#!/usr/bin/env python3
"""Content-aware Markdown inventory and implementation traceability audit."""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import Dict, List, Optional

DOC_EXTENSIONS = {".md", ".markdown", ".mdown"}
CODE_SUFFIXES = (
    "c|h|cc|cpp|cxx|hpp|rs|py|reaper|js|jsx|ts|tsx|java|kt|go|cs|swift|"
    "m|mm|qml|slint|sh|ps1|bat|cmake"
)
REQUIREMENT_LINE = re.compile(
    r"\b(MUST(?: NOT)?|SHALL(?: NOT)?|REQUIRED|REQUIREMENT|SHOULD|"
    r"NEVER|ALWAYS|ACCEPTANCE CRITERIA|GIVEN|WHEN|THEN)\b", re.IGNORECASE
)
CHECKBOX_LINE = re.compile(r"^\s*[-*+]\s+\[[ xX]\]\s+")
REQ_ID = re.compile(r"\b[A-Z][A-Z0-9]{1,11}[-_](?:REQ[-_]?)?\d{2,6}\b")
FENCE = re.compile(r"^\s*(\x60{3,}|~~~+)(.*)$")
LINK = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
SOURCE_PATH = re.compile(
    r"(?<![\w./-])((?:src|app|apps|core|runtime|lib|libs|include|kernel|"
    r"drivers|services|modules|tests|test|tools)/[\w./@+-]+\.(?:" +
    CODE_SUFFIXES + r"))"
)

def path_category(path: str) -> str:
    p = path.replace("\\", "/").lower()
    name = p.rsplit("/", 1)[-1]
    parts = p.split("/")
    if any(part in parts for part in ("archive", "archived", "legacy", "deprecated", "recovered", "backup", "backups")):
        return "archive"
    if name.startswith("readme"):
        return "readme"
    if name.startswith(("license", "licence", "copying", "notice")):
        return "legal"
    if name.startswith(("changelog", "changes", "history", "release-notes", "release_notes")):
        return "changelog"
    if name in {"contributing.md", "security.md", "code_of_conduct.md", "support.md"}:
        return "repository-policy"
    if "roadmap" in name or "roadmap" in p or name.endswith(("-plan.md", "_plan.md")):
        return "roadmap"
    if any(x in p for x in ("design-system", "/design/", "visual", "palette", "typography", "theme")):
        return "design-system"
    if any(x in p for x in ("architecture", "contract", "protocol", "spec", "requirement", "acceptance", "api-schema")):
        return "specification-candidate"
    if any(x in p for x in ("tutorial", "how-to", "how_to", "guide", "handbook", "manual")):
        return "guide"
    return "reference"

def content_category(path: str, text: str) -> str:
    base = path_category(path)
    fixed = {"archive", "readme", "legal", "changelog", "repository-policy", "roadmap", "design-system"}
    if base in fixed:
        return base
    normative = sum(1 for line in text.splitlines() if REQUIREMENT_LINE.search(line) or CHECKBOX_LINE.search(line))
    if base == "specification-candidate" or normative >= 3:
        return "specification"
    if base == "guide":
        return "guide"
    if normative:
        return "mixed-reference-and-requirements"
    if "~~~" in text or "\x60\x60\x60" in text:
        return "technical-reference"
    return "reference"

def extract_requirements(text: str) -> List[Dict[str, object]]:
    found: List[Dict[str, object]] = []
    in_fence = False
    fence_marker = ""
    for number, line in enumerate(text.splitlines(), 1):
        fence = FENCE.match(line)
        if fence:
            marker = fence.group(1)
            if not in_fence:
                in_fence, fence_marker = True, marker[0]
            elif marker[0] == fence_marker:
                in_fence, fence_marker = False, ""
            continue
        if in_fence:
            continue
        if REQUIREMENT_LINE.search(line) or CHECKBOX_LINE.search(line) or REQ_ID.search(line):
            cleaned = line.strip()
            if cleaned:
                found.append({
                    "line": number,
                    "requirement_ids": sorted(set(REQ_ID.findall(line))),
                    "text": cleaned[:600],
                    "kind": "checklist" if CHECKBOX_LINE.search(line) else "normative",
                })
    return found

def extract_links(text: str) -> List[str]:
    values = []
    for target in LINK.findall(text):
        target = target.strip().split("#", 1)[0]
        if target and not target.startswith(("http://", "https://", "mailto:", "data:")):
            values.append(target)
    return sorted(set(values))

def extract_code_references(text: str) -> List[str]:
    return sorted(set(SOURCE_PATH.findall(text)))

def inspect_document(root: Path, path: Path) -> Dict[str, object]:
    raw = path.read_bytes()
    text = raw.decode("utf-8-sig", errors="replace")
    rel = path.relative_to(root).as_posix()
    requirements = extract_requirements(text)
    return {
        "path": rel,
        "sha256": hashlib.sha256(raw).hexdigest(),
        "size_bytes": len(raw),
        "category": content_category(rel, text),
        "headings": [line.lstrip("#").strip()[:180] for line in text.splitlines() if line.lstrip().startswith("#")][:80],
        "requirements": requirements,
        "requirement_count": len(requirements),
        "code_references": extract_code_references(text),
        "relative_links": extract_links(text),
        "fenced_code_blocks": sum(1 for line in text.splitlines() if FENCE.match(line)),
        "implementation_status": "unverified",
        "verification_note": "A reviewed source mapping and passing executable tests are required.",
    }

def discover_documents(root: Path) -> List[Path]:
    excluded = {".git", "node_modules", ".venv", "venv", "target", "build", "dist", ".next"}
    found = []
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix.lower() not in DOC_EXTENSIONS:
            continue
        if any(part in excluded for part in path.relative_to(root).parts):
            continue
        found.append(path)
    return sorted(found, key=lambda p: p.relative_to(root).as_posix().casefold())

def build_report(root: Path, expected_index: Optional[Path] = None) -> Dict[str, object]:
    docs = [inspect_document(root, path) for path in discover_documents(root)]
    duplicate_map = defaultdict(list)
    for item in docs:
        duplicate_map[str(item["sha256"])].append(str(item["path"]))
    duplicate_groups = {sha: paths for sha, paths in duplicate_map.items() if len(paths) > 1}
    for item in docs:
        item["duplicate_paths"] = duplicate_groups.get(str(item["sha256"]), [])
    drift = None
    if expected_index and expected_index.is_file():
        source = json.loads(expected_index.read_text(encoding="utf-8"))
        expected = {str(x["path"]) for x in source.get("documents", [])}
        actual = {str(x["path"]) for x in docs}
        drift = {
            "missing_from_checkout": sorted(expected - actual),
            "not_in_index": sorted(actual - expected),
        }
    categories = Counter(str(x["category"]) for x in docs)
    summary = {
        "markdown_files": len(docs),
        "documents_with_requirements": sum(bool(x["requirement_count"]) for x in docs),
        "extracted_requirement_lines": sum(int(x["requirement_count"]) for x in docs),
        "documents_with_code_references": sum(bool(x["code_references"]) for x in docs),
        "documents_with_relative_links": sum(bool(x["relative_links"]) for x in docs),
        "duplicate_content_groups": len(duplicate_groups),
        "category_counts": dict(sorted(categories.items())),
        "verified_implementations": 0,
        "unverified_documents": len(docs),
    }
    return {"schema_version": 1, "tool": "markdown-implementation-audit",
            "summary": summary, "index_drift": drift, "documents": docs}

def self_test() -> None:
    assert path_category("LICENSE.md") == "legal"
    assert path_category("docs/ARCHITECTURE.md") == "specification-candidate"
    found = extract_requirements(
        "# Contract\nThe runtime MUST reject invalid inputs.\n"
        "- [ ] Add regression coverage\nREQ-104: preserve ABI"
    )
    assert len(found) == 3, found
    assert extract_code_references("See src/core/runtime.c and tests/test_runtime.py") == [
        "src/core/runtime.c", "tests/test_runtime.py"
    ]
    assert extract_links("See [code](../src/main.c) and [site](https://example.com)") == ["../src/main.c"]
    assert content_category("notes.md", "The runtime MUST reject invalid inputs.") == "mixed-reference-and-requirements"

def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd())
    parser.add_argument("--inventory", type=Path, help="Git-tree inventory JSON to cross-check")
    parser.add_argument("--output", type=Path, help="JSON output path (stdout if omitted)")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        print("markdown audit self-tests: PASS")
        return 0
    root = args.root.resolve()
    if not root.is_dir():
        parser.error(f"repository root does not exist: {root}")
    report = build_report(root, args.inventory)
    rendered = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(rendered, encoding="utf-8")
    else:
        sys.stdout.write(rendered)
    print(json.dumps(report["summary"], ensure_ascii=False), file=sys.stderr)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
