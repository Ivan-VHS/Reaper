#!/usr/bin/env python3
"""Validate this repository's versioned exchange manifest and receipt (stdlib only)."""
import argparse, hashlib, json, re, sys
from datetime import datetime
from pathlib import Path
from uuid import UUID

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "ecosystem" / "manifest.v1.json"
RECEIPT = ROOT / "ecosystem" / "receipt.example.v1.json"
SCHEMA = ROOT / "ecosystem" / "vhs-exchange-envelope.v1.schema.json"

class ContractError(ValueError):
    pass

def load(path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ContractError(f"{path.name}: {exc}") from exc

def validate_manifest(manifest):
    allowed = {"schemaVersion", "project", "releaseTrain", "contracts", "capabilities", "guardrails", "qualityGates"}
    if set(manifest) - allowed or manifest.get("schemaVersion") != "1.0.0":
        raise ContractError("unknown fields or unsupported manifest version")
    if not re.fullmatch(r"nextgen-[0-9]{4}\.[0-9]{2}", str(manifest.get("releaseTrain", ""))):
        raise ContractError("invalid releaseTrain")
    project = manifest.get("project", {})
    if not all(isinstance(project.get(key), str) and project[key] for key in ("id", "name", "repository", "domain")):
        raise ContractError("incomplete project identity")
    if project["repository"] != f"Ivan-VHS/{project['name']}" or not re.fullmatch(r"[a-z][a-z0-9-]*", project["id"]):
        raise ContractError("noncanonical project identity")
    contracts = manifest.get("contracts", {})
    if set(contracts) != {"provided", "consumed"}:
        raise ContractError("contracts must declare provided and consumed")
    for side in contracts:
        entries = contracts[side]
        ids = [entry.get("id") for entry in entries if isinstance(entry, dict)]
        if len(ids) != len(entries) or len(ids) != len(set(ids)):
            raise ContractError(f"malformed or duplicate {side} contracts")
        if any(not re.fullmatch(r"org\.ivanvhs\.[a-z0-9.-]+/1\.0", str(item)) for item in ids):
            raise ContractError("invalid contract id")
    capabilities = manifest.get("capabilities", [])
    capability_ids = [entry.get("id") for entry in capabilities if isinstance(entry, dict)]
    if not capability_ids or len(capability_ids) != len(capabilities) or len(capability_ids) != len(set(capability_ids)):
        raise ContractError("malformed or duplicate capabilities")
    if not manifest.get("guardrails") or not manifest.get("qualityGates"):
        raise ContractError("guardrails and qualityGates are required")
    return manifest

def validate_receipt(receipt, manifest):
    required = ("schemaVersion", "artifactId", "contractId", "artifactType", "createdAt", "traceId", "producer", "payload", "integrity", "provenance")
    if any(key not in receipt for key in required):
        raise ContractError("missing required receipt field")
    if receipt["schemaVersion"] != "1.0.0" or not re.fullmatch(r"urn:ivanvhs:[a-z0-9-]+:[a-z0-9._-]+", str(receipt["artifactId"])):
        raise ContractError("invalid envelope identity")
    provided = {entry["id"] for entry in manifest["contracts"]["provided"]}
    if receipt["contractId"] not in provided:
        raise ContractError("undeclared provider contract")
    if not re.fullmatch(r"[a-z][a-z0-9.-]*\.v1", str(receipt["artifactType"])):
        raise ContractError("invalid artifactType")
    try:
        stamp = datetime.fromisoformat(str(receipt["createdAt"]).replace("Z", "+00:00"))
        if stamp.tzinfo is None:
            raise ValueError("timezone missing")
        UUID(str(receipt["traceId"]))
    except ValueError as exc:
        raise ContractError("timestamp or traceId is invalid") from exc
    if receipt["producer"].get("id") != manifest["project"]["id"] or not receipt["producer"].get("version"):
        raise ContractError("producer does not match manifest")
    if not isinstance(receipt["payload"], dict):
        raise ContractError("payload must be an object")
    integrity = receipt["integrity"]
    if integrity.get("algorithm") != "sha256" or not re.fullmatch(r"[a-f0-9]{64}", str(integrity.get("digest", ""))):
        raise ContractError("invalid SHA-256 integrity field")
    canonical = json.dumps(receipt["payload"], sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    if hashlib.sha256(canonical).hexdigest() != integrity["digest"]:
        raise ContractError("payload integrity mismatch")
    provenance = receipt["provenance"]
    if not all(key in provenance for key in ("sourceRef", "toolVersion", "limitations")):
        raise ContractError("incomplete provenance")
    return receipt

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    try:
        schema = load(SCHEMA)
        if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
            raise ContractError("schema draft mismatch")
        manifest = validate_manifest(load(MANIFEST))
        receipt = validate_receipt(load(RECEIPT), manifest)
        if args.self_test:
            mutations = (
                {"traceId": None},
                {"contractId": "org.ivanvhs.unknown/1.0"},
                {"producer": {"id": "foreign", "version": "1"}},
                {"payload": {"tampered": True}},
            )
            for mutation in mutations:
                bad = dict(receipt)
                bad.update(mutation)
                try:
                    validate_receipt(bad, manifest)
                except (ContractError, TypeError, AttributeError):
                    continue
                raise ContractError("negative fixture was accepted")
        suffix = " and negative fixtures" if args.self_test else ""
        print(f"OK {manifest['project']['repository']}: manifest, receipt, integrity{suffix}")
        return 0
    except (ContractError, KeyError, TypeError, AttributeError) as exc:
        print(f"CONTRACT ERROR: {exc}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
