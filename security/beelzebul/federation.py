#!/usr/bin/env python3
"""Read-only parity audit for shared Beelzebul core artifacts."""
from __future__ import annotations

import argparse
import hashlib
import sys
import urllib.error
import urllib.request
from pathlib import Path

OWNER = "Ivan-VHS"
PEERS = ("Pytyliki", "Reaper", "OPlague", "VentuSample")

# Only canonical policy, schema and scanner implementation are shared byte-for-byte.
# The regression tests and this repository-local parity adapter may evolve independently.
INTEGRATION_REFS = {
    "Pytyliki": "fix/ci-policy-workflow-source-alignment-20261223",
    "Reaper": "fix/security-orchestration-regressions-20261224",
    "OPlague": "fix/security-orchestration-regressions-20261224",
    "VentuSample": "fix/security-orchestration-regressions-20261224",
}

FILES = (
    ".beelzebul/policy.v1.json",
    "security/beelzebul.v1.json",
    "schemas/beelzebul.security.v1.schema.json",
    "security/beelzebul/scanner.py",
)

# Workflows and docs are repository adapters. They may add repo-specific CI and ownership details.
ADAPTER_FILES = (
    ".beelzebul/exceptions.v1.json",
    "docs/BEELZEBUL.md",
    ".github/workflows/beelzebul.yml",
)


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def fetch(repo: str, ref: str, path: str) -> bytes:
    selected_ref = INTEGRATION_REFS.get(repo, ref) if ref == "integration" else ref
    url = f"https://raw.githubusercontent.com/{OWNER}/{repo}/{selected_ref}/{path}"
    request = urllib.request.Request(
        url,
        headers={"User-Agent": "Beelzebul-Federation-Audit/1.1"},
    )
    with urllib.request.urlopen(request, timeout=12) as response:
        data = response.read(4 * 1024 * 1024 + 1)
    if len(data) > 4 * 1024 * 1024:
        raise ValueError("peer file exceeds 4 MiB safety limit")
    return data


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Compare shared Beelzebul source/policy; leave repo-specific workflow/docs local."
    )
    parser.add_argument("--root", type=Path, default=Path.cwd())
    parser.add_argument("--ref", default="main")
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()

    root = args.root.resolve()
    mismatches = []
    checked = 0
    for peer in PEERS:
        for path in FILES:
            local = root / path
            if not local.is_file():
                mismatches.append(f"{peer}: local file missing: {path}")
                continue
            try:
                remote = fetch(peer, args.ref, path)
                if digest(local.read_bytes()) != digest(remote):
                    mismatches.append(f"{peer}: drift in {path}")
                checked += 1
            except (OSError, urllib.error.URLError, ValueError) as exc:
                mismatches.append(f"{peer}: could not verify {path}: {type(exc).__name__}")

    print(
        f"Beelzebul federation: {checked} shared-core peer-file checks, "
        f"{len(mismatches)} mismatches, ref={args.ref}"
    )
    print("Repository-local adapters are not compared: " + ", ".join(ADAPTER_FILES))
    for item in mismatches:
        print("WARN " + item)
    return 1 if mismatches and args.strict else 0


if __name__ == "__main__":
    raise SystemExit(main())
