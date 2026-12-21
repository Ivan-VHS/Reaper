"""CLI for evidence-backed feature/backend conformance checks."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import sys
from .backend_conformance import check_backend_compatibility, extract_required_features, load_registry, validate_evidence_paths
from .parser import parse

def main(argv: list[str] | None = None) -> int:
    cli = argparse.ArgumentParser(description="Check Reaper source features against a backend capability matrix")
    cli.add_argument("source")
    cli.add_argument("--target", choices=("python-reference", "native-c17", "volt15"), required=True)
    cli.add_argument("--registry", default=str(Path(__file__).with_name("backend_capabilities.v1.json")))
    cli.add_argument("--allow-partial", action="store_true")
    cli.add_argument("--json", action="store_true")
    args = cli.parse_args(argv)
    try:
        source_path = Path(args.source)
        tree = parse(source_path.read_text(encoding="utf-8"), str(source_path))
        registry = load_registry(args.registry)
        missing = validate_evidence_paths(registry, Path(__file__).resolve().parents[1])
        report = check_backend_compatibility(extract_required_features(tree), args.target, registry, strict=not args.allow_partial)
        payload = report.as_dict()
        payload["missing_evidence_paths"] = list(missing)
        if missing:
            payload["ok"] = False
        if args.json:
            print(json.dumps(payload, ensure_ascii=False, indent=2))
        else:
            print(f"{'PASS' if payload['ok'] else 'BLOCKED'}: {args.target}; {payload['allowed_features']}/{payload['required_features']} features admitted")
            for item in payload["decisions"]:
                if not item["allowed"]:
                    print(f"  {item['feature_id']}: {item['status']} — {item['reason']}")
        return 0 if payload["ok"] else 2
    except (OSError, UnicodeError, ValueError) as error:
        print(f"conformance check failed: {error}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
