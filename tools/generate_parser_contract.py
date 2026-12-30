#!/usr/bin/env python3
"""Generate the shared Reaper parser contract adapters.

The JSON contract is authoritative. Generated Python, C17 and Reaper modules
must be regenerated together; --check is used by the parser conformance tests.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
from pprint import pformat
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CONTRACT_PATH = ROOT / "grammar" / "reaper_frontend_contract.v1.json"
OUTPUTS = {
    "python": ROOT / "reaper" / "parser_contract_generated.py",
    "c17": ROOT / "include" / "reaper" / "parser_contract_generated.h",
    "bootstrap": ROOT / "selfhost" / "parser_contract_generated.rpr",
}


def _validate_common_order(data: dict[str, Any]) -> None:
    profiles = (
        ("python", data["python_profiles"]["reaper.syntax/expressive-v2"],
         data["common_operator_order"]["python"]),
        ("c17", data["c17_profiles"]["reaper.native-expression-v2"],
         data["common_operator_order"]["c17"]),
        ("bootstrap", data["bootstrap_profiles"]["reaper.bootstrap-v1"],
         data["common_operator_order"]["bootstrap"]),
    )
    for frontend, table, operators in profiles:
        values = [table.get(operator) for operator in operators]
        if any(value is None for value in values):
            missing = [operator for operator, value in zip(operators, values) if value is None]
            raise ValueError(f"{frontend}: common operator missing from profile: {missing}")
        if any(left >= right for left, right in zip(values, values[1:])):
            raise ValueError(
                f"{frontend}: common operator precedence diverges: "
                f"{list(zip(operators, values))}"
            )


def _python_source(data: dict[str, Any]) -> str:
    py = data["python_profiles"]
    right = data["right_associative"]["python"]
    limits = data["limits"]
    v1_json = json.dumps(py["reaper.syntax/implemented-v1"], separators=(",", ":"))
    v2_json = json.dumps(py["reaper.syntax/expressive-v2"], separators=(",", ":"))
    v1_right_json = json.dumps(right["reaper.syntax/implemented-v1"], separators=(",", ":"))
    v2_right_json = json.dumps(right["reaper.syntax/expressive-v2"], separators=(",", ":"))
    lines = [
        '"""Generated from grammar/reaper_frontend_contract.v1.json. Do not edit."""',
        "from __future__ import annotations",
        "",
        "import json",
        "",
        f"MAX_BLOCK_DEPTH = {limits['max_block_depth']}",
        f"MAX_EXPRESSION_DEPTH = {limits['max_expression_depth']}",
        f"MAX_PATTERN_DEPTH = {limits['max_pattern_depth']}",
        f"MAX_TYPE_DEPTH = {limits['max_type_depth']}",
        f"RECOVERY_DEFAULT_DIAGNOSTICS = {limits['recovery_default_diagnostics']}",
        f"RECOVERY_MAX_DIAGNOSTICS = {limits['recovery_max_diagnostics']}",
        "",
        f"PRECEDENCE_V1 = json.loads({v1_json!r})",
        f"PRECEDENCE_V2 = json.loads({v2_json!r})",
        f"RIGHT_ASSOCIATIVE_V1 = frozenset(json.loads({v1_right_json!r}))",
        f"RIGHT_ASSOCIATIVE_V2 = frozenset(json.loads({v2_right_json!r}))",
        "",
        "def is_right_associative(operator: str, grammar_id: str) -> bool:",
        '    if grammar_id == "reaper-expressive-v2":',
        "        return operator in RIGHT_ASSOCIATIVE_V2",
        "    return operator in RIGHT_ASSOCIATIVE_V1",
        "",
    ]
    return "\n".join(lines)


def _c_branch(table: dict[str, int], indent: str = "    ") -> list[str]:
    by_value: dict[int, list[str]] = {}
    for spelling, precedence in table.items():
        by_value.setdefault(precedence, []).append(spelling)
    lines: list[str] = []
    for precedence in sorted(by_value):
        spellings = by_value[precedence]
        tests = " || ".join(f'strcmp(text, "{word}") == 0' for word in spellings)
        lines.append(f"{indent}if ({tests}) return {precedence};")
    return lines


def _c_source(data: dict[str, Any]) -> str:
    limits = data["limits"]
    v1 = data["c17_profiles"]["reaper.native-expression-v1"]
    v2 = data["c17_profiles"]["reaper.native-expression-v2"]
    right = data["right_associative"]["c17"]
    v1_right = right["reaper.native-expression-v1"]
    v2_right = right["reaper.native-expression-v2"]
    lines = [
        "#ifndef REAPER_PARSER_CONTRACT_GENERATED_H",
        "#define REAPER_PARSER_CONTRACT_GENERATED_H",
        "",
        "/* Generated from grammar/reaper_frontend_contract.v1.json. Do not edit. */",
        "#include <string.h>",
        "",
        f"#define REAPER_CONTRACT_MAX_PARSE_DEPTH {limits['max_block_depth']}u",
        f"#define REAPER_CONTRACT_MAX_EXPRESSION_DEPTH {limits['max_expression_depth']}u",
        f"#define REAPER_CONTRACT_RECOVERY_DEFAULT_DIAGNOSTICS {limits['recovery_default_diagnostics']}u",
        f"#define REAPER_CONTRACT_RECOVERY_MAX_DIAGNOSTICS {limits['recovery_max_diagnostics']}u",
        "",
        "static inline int reaper_contract_precedence(const char *text, int expressive_v2)",
        "{",
        "    if (text == NULL) return 0;",
        "    if (expressive_v2) {",
        *_c_branch(v2),
        "        return 0;",
        "    }",
        *_c_branch(v1),
        "    return 0;",
        "}",
        "",
        "static inline int reaper_contract_right_associative(const char *text, int expressive_v2)",
        "{",
        "    if (text == NULL) return 0;",
        "    if (expressive_v2) {",
        "        return " + " || ".join(f'strcmp(text, "{item}") == 0' for item in v2_right) + ";",
        "    }",
        "    return " + " || ".join(f'strcmp(text, "{item}") == 0' for item in v1_right) + ";",
        "}",
        "",
        "#endif",
        "",
    ]
    return "\n".join(lines)


def _bootstrap_source(data: dict[str, Any]) -> str:
    table = data["bootstrap_profiles"]["reaper.bootstrap-v1"]
    right = data["right_associative"]["bootstrap"]["reaper.bootstrap-v1"]
    lines = [
        "# Reaper parser operator contract — generated; do not edit by hand.",
        "export craft operator_precedence(kind) {",
    ]
    for token, value in table.items():
        lines.append(f'    when kind == "{token}" {{ yield {value} }}')
    lines.extend([
        "    yield 0",
        "}",
        "",
        "export craft operator_right_associative(kind) {",
    ])
    if right:
        condition = " or ".join(f'kind == "{token}"' for token in right)
        lines.append(f"    when {condition} {{ yield true }}")
    lines.extend([
        "    yield false",
        "}",
        "",
    ])
    return "\n".join(lines)


def render_outputs(data: dict[str, Any]) -> dict[str, str]:
    _validate_common_order(data)
    return {
        "python": _python_source(data),
        "c17": _c_source(data),
        "bootstrap": _bootstrap_source(data),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail if generated files are stale")
    args = parser.parse_args()

    data = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
    rendered = render_outputs(data)
    stale: list[str] = []

    for key, path in OUTPUTS.items():
        expected = rendered[key]
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != expected:
                stale.append(path.relative_to(ROOT).as_posix())
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(expected, encoding="utf-8", newline="\n")

    if stale:
        print("stale parser contract outputs: " + ", ".join(stale))
        print("run: python tools/generate_parser_contract.py")
        return 1
    if args.check:
        print("parser contract generated outputs: clean")
    else:
        print("parser contract generated outputs: updated")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
