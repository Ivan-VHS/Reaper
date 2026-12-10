#!/usr/bin/env python3
"""Validate the versioned Reaper platform capability matrix.

This checks catalogue integrity only. It does not probe the OS, hardware,
kernel, drivers, GPU providers, or the runtime availability of any capability.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MATRIX = ROOT / "platform" / "capabilities.v1.json"
VALID_MATURITY = {
    "implemented",
    "partial",
    "specified",
    "planned",
    "external",
    "blocked",
}
IDENTIFIER = re.compile(r"^[a-z0-9][a-z0-9._-]*$")


def validate_matrix(data: Any) -> list[str]:
    """Return deterministic validation errors for a decoded matrix."""
    errors: list[str] = []

    if not isinstance(data, dict):
        return ["root: expected a JSON object"]

    if data.get("schema") != "reaper.platform-capability-matrix.v1":
        errors.append("schema: expected reaper.platform-capability-matrix.v1")
    if data.get("version") != 1:
        errors.append("version: expected integer 1")
    if data.get("project") != "Reaper":
        errors.append("project: expected Reaper")
    if data.get("language") != "Reaper":
        errors.append("language: expected Reaper")

    status_policy = data.get("status_policy")
    if (
        not isinstance(status_policy, list)
        or any(not isinstance(item, str) for item in status_policy)
        or len(status_policy) != len(VALID_MATURITY)
        or set(status_policy) != VALID_MATURITY
    ):
        errors.append("status_policy: must contain every maturity value exactly once")

    domains = data.get("domains")
    if not isinstance(domains, list) or not domains:
        errors.append("domains: expected a non-empty array")
        return errors

    by_id: dict[str, dict[str, Any]] = {}
    for index, domain in enumerate(domains):
        prefix = f"domains[{index}]"
        if not isinstance(domain, dict):
            errors.append(f"{prefix}: expected an object")
            continue

        domain_id = domain.get("id")
        if not isinstance(domain_id, str) or not IDENTIFIER.fullmatch(domain_id):
            errors.append(f"{prefix}.id: invalid stable identifier")
        elif domain_id in by_id:
            errors.append(f"{prefix}.id: duplicate identifier {domain_id}")
        else:
            by_id[domain_id] = domain

        for field in ("title", "owner"):
            value = domain.get(field)
            if not isinstance(value, str) or not value.strip():
                errors.append(f"{prefix}.{field}: expected a non-empty string")

        maturity = domain.get("maturity")
        if not isinstance(maturity, str) or maturity not in VALID_MATURITY:
            errors.append(f"{prefix}.maturity: unknown maturity {maturity!r}")

        features = domain.get("features")
        if not isinstance(features, list) or not features:
            errors.append(f"{prefix}.features: expected a non-empty array")
        elif any(not isinstance(item, str) or not item.strip() for item in features):
            errors.append(f"{prefix}.features: entries must be non-empty strings")
        elif len(features) != len(set(features)):
            errors.append(f"{prefix}.features: duplicate feature entry")

        dependencies = domain.get("depends_on")
        if not isinstance(dependencies, list):
            errors.append(f"{prefix}.depends_on: expected an array")
        elif any(not isinstance(item, str) or not item for item in dependencies):
            errors.append(f"{prefix}.depends_on: dependency IDs must be non-empty strings")
        elif len(dependencies) != len(set(dependencies)):
            errors.append(f"{prefix}.depends_on: duplicate dependency")

        contracts = domain.get("contracts")
        if not isinstance(contracts, list) or any(
            not isinstance(item, str) or not item.strip() for item in contracts
        ):
            errors.append(f"{prefix}.contracts: expected an array of non-empty paths")

        evidence = domain.get("evidence")
        if not isinstance(evidence, dict):
            errors.append(f"{prefix}.evidence: expected an object")
            continue

        for field in ("source", "tests", "limits"):
            values = evidence.get(field)
            if not isinstance(values, list) or any(
                not isinstance(item, str) or not item.strip() for item in values
            ):
                errors.append(f"{prefix}.evidence.{field}: expected an array of non-empty strings")

        if maturity == "implemented":
            source = evidence.get("source")
            tests = evidence.get("tests")
            if not isinstance(source, list) or not source:
                errors.append(f"{prefix}: implemented requires source evidence")
            if not isinstance(tests, list) or not tests:
                errors.append(f"{prefix}: implemented requires test evidence")

    # Validate dependency references after collecting every domain ID.
    for index, domain in enumerate(domains):
        if not isinstance(domain, dict):
            continue
        dependencies = domain.get("depends_on")
        if not isinstance(dependencies, list):
            continue
        for dependency in dependencies:
            if isinstance(dependency, str) and dependency not in by_id:
                errors.append(
                    f"domains[{index}].depends_on: unknown domain {dependency!r}"
                )

    # A capability dependency graph must be acyclic.
    visit_state: dict[str, int] = {}
    stack: list[str] = []

    def visit(domain_id: str) -> None:
        state = visit_state.get(domain_id, 0)
        if state == 2:
            return
        if state == 1:
            start = stack.index(domain_id) if domain_id in stack else 0
            cycle = " -> ".join(stack[start:] + [domain_id])
            errors.append(f"dependency cycle: {cycle}")
            return

        visit_state[domain_id] = 1
        stack.append(domain_id)
        domain = by_id.get(domain_id, {})
        dependencies = domain.get("depends_on", [])
        if isinstance(dependencies, list):
            for dependency in dependencies:
                if isinstance(dependency, str) and dependency in by_id:
                    visit(dependency)
        stack.pop()
        visit_state[domain_id] = 2

    for domain_id in sorted(by_id):
        visit(domain_id)

    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "matrix",
        nargs="?",
        type=Path,
        default=DEFAULT_MATRIX,
        help="path to capabilities.v1.json",
    )
    args = parser.parse_args(argv)

    try:
        data = json.loads(args.matrix.read_text(encoding="utf-8"))
    except OSError as error:
        print(f"ERROR: cannot read {args.matrix}: {error}", file=sys.stderr)
        return 2
    except json.JSONDecodeError as error:
        print(f"ERROR: invalid JSON in {args.matrix}: {error}", file=sys.stderr)
        return 2

    errors = validate_matrix(data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    counts = Counter(domain["maturity"] for domain in data["domains"])
    maturity_summary = ", ".join(
        f"{status}={counts[status]}" for status in sorted(VALID_MATURITY) if counts[status]
    )
    print(
        f"OK: {len(data['domains'])} Reaper platform domains; "
        f"{maturity_summary}"
    )
    print("NOTE: catalogue integrity is not host, kernel, driver or GPU qualification.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
