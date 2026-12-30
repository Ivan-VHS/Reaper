#!/usr/bin/env python3
"""Verify the visible Ivan-VHS portfolio identity in public repository surfaces."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BRAND = "Ivan-VHS"
BRAND_ASSET = ROOT / "assets" / "ivan-vhs-brand.svg"
README = ROOT / "README.md"
AGENTS = ROOT / "AGENTS.md"
PALETTE = ("#090A0C", "#FFD400", "#F5F2E9", "#A6A6A6")
# Construct the vendor strings so this guard does not flag its own source.
FORBIDDEN_VISIBLE_MARKS = ("Open" + "AI", "Chat" + "GPT", "CODEX-" + "66", "api." + "open" + "ai.com", "open" + "ai_" + "compatible", "OPEN" + "AI_" + "API_KEY")
FORBIDDEN_DOC_MARKS = ("Codex" + "No",)
FORBIDDEN_WORD_MARKS = ("GPT", "Whisper", "Sora")
EXCLUDED_PARTS = {
    ".git", ".venv", "venv", "node_modules", "vendor", "third_party",
    "third-party", "build", "dist", "target", "__pycache__",
}
# Vendor names are identifiers in these first-party integration adapters, not
# endorsements or the repository's product identity. Keep scanning README and
# other presentation surfaces while allowing exact upstream API terminology.
PROVIDER_INTEGRATION_ROOTS = (
    ROOT / "integrations" / "vhs-agent",
    ROOT / "integrations" / "openai-tools",
    ROOT / "applications" / "vhs_agent_code_helper",
)
# These checked-in fixtures exercise provider interoperability. Their exact API
# identifiers are technical protocol text, not public brand marks or endorsements.
PROVIDER_INTEGRATION_FILES = frozenset({
    "CodeMentor_v2.rpr",
    "tests/openai_plugin_fabric_smoke.rpr",
    "tests/vhs_agent_github_fabric.rpr",
    "integrations/openai_plugin_fabric.rpr",
    "integrations/vhs_agent_github_fabric.rpr",
    "applications/lolo/threads.checks.rpr",
})


def public_surfaces() -> list[Path]:
    candidates = [README, BRAND_ASSET]
    for suffix in ("*.md", "*.markdown", "*.txt", "*.json", "*.yaml", "*.yml", "*.toml", "*.ini", "*.py", "*.c", "*.h", "*.cc", "*.cpp", "*.js", "*.mjs", "*.jsx", "*.ts", "*.tsx", "*.css", "*.svg", "*.html", "*.htm", "*.rpr", "*.sh"):
        candidates.extend(ROOT.rglob(suffix))
    result: list[Path] = []
    seen: set[Path] = set()
    for path in candidates:
        if not path.is_file() or any(part in EXCLUDED_PARTS for part in path.parts):
            continue
        resolved = path.resolve()
        if resolved not in seen:
            seen.add(resolved)
            result.append(path)
    return result


def verify() -> list[str]:
    errors: list[str] = []
    if not README.is_file():
        errors.append("README.md is missing")
    elif "assets/ivan-vhs-brand.svg" not in README.read_text(encoding="utf-8"):
        errors.append("README.md must display assets/ivan-vhs-brand.svg")

    if not BRAND_ASSET.is_file():
        errors.append("assets/ivan-vhs-brand.svg is missing")
        svg = ""
    else:
        svg = BRAND_ASSET.read_text(encoding="utf-8")
        if BRAND not in svg:
            errors.append("brand SVG must contain the exact Ivan-VHS wordmark")
        for token in PALETTE:
            if token not in svg:
                errors.append(f"brand SVG is missing canonical palette token {token}")
        visible_nodes = re.findall(
            r"<(?:title|desc|text)\b[^>]*>(.*?)</(?:title|desc|text)>",
            svg,
            flags=re.IGNORECASE | re.DOTALL,
        )
        visible_copy = " ".join(re.sub(r"<[^>]+>", "", item) for item in visible_nodes)
        if BRAND not in visible_copy:
            errors.append("brand SVG must expose Ivan-VHS in its visible title/description/text")
        if "Ivan=VHS" in visible_copy or "IVAN-VHS" in visible_copy:
            errors.append("incorrect legacy parent mark remains in visible brand artwork")

    if not AGENTS.is_file():
        errors.append("AGENTS.md is missing")
    else:
        guidance = AGENTS.read_text(encoding="utf-8")
        if "## Ivan-VHS portfolio identity (mandatory)" not in guidance:
            errors.append("AGENTS.md must include the mandatory Ivan-VHS identity section")
        if "## Every user message is a repository implementation task (mandatory)" not in guidance:
            errors.append("AGENTS.md must include the repository-first implementation rule")

    for path in public_surfaces():
        # The verifier contains deliberately split detection tokens; never scan itself.
        if path.resolve() == Path(__file__).resolve():
            continue
        relative_path = path.relative_to(ROOT).as_posix()
        if relative_path in PROVIDER_INTEGRATION_FILES:
            continue
        if any(path == root or root in path.parents for root in PROVIDER_INTEGRATION_ROOTS):
            continue
        if path.name.upper().startswith(("LICENSE", "NOTICE", "COPYING", "COPYRIGHT", "PATENTS")):
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as error:
            errors.append(f"{path.relative_to(ROOT)}: cannot read public surface: {error}")
            continue
        for mark in FORBIDDEN_VISIBLE_MARKS:
            if mark.casefold() in text.casefold():
                errors.append(
                    f"{path.relative_to(ROOT)}: external AI brand mark remains in a public-facing surface"
                )
        if path.suffix.casefold() in {".md", ".markdown", ".svg", ".html", ".htm"}:
            for mark in FORBIDDEN_DOC_MARKS:
                if mark.casefold() in text.casefold():
                    errors.append(f"{path.relative_to(ROOT)}: legacy public product label remains: {mark}")
        for mark in FORBIDDEN_WORD_MARKS:
            if re.search(rf"\b{re.escape(mark)}\b", text, flags=re.IGNORECASE):
                errors.append(
                    f"{path.relative_to(ROOT)}: external model/product name '{mark}' remains in a public-facing surface"
                )
    return errors


def main() -> int:
    errors = verify()
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("Ivan-VHS brand integrity: README, parent lockup, palette and public surfaces verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
