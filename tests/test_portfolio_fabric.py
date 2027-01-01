"""Regression tests for Reaper Portfolio Fabric v1."""
from __future__ import annotations

import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from validate_portfolio_fabric import validate_manifest, validate_peer_manifest  # noqa: E402

MANIFEST_PATH = ROOT / "ecosystem" / "portfolio_fabric.v1.json"


class PortfolioFabricTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))

    def test_canonical_manifest_is_valid(self) -> None:
        self.assertEqual([], validate_manifest(self.manifest))

    def test_all_thirteen_repositories_are_present(self) -> None:
        self.assertEqual(13, self.manifest["repository_count"])
        self.assertEqual(13, len(self.manifest["repositories"]))
        self.assertEqual(13, len(set(self.manifest["repository_ids"])))

    def test_every_peer_has_reaper_context_and_evidence_routes(self) -> None:
        peer_ids = set(self.manifest["repository_ids"]) - {"reaper"}
        incoming = {
            row["to"] for row in self.manifest["routes"]
            if row["from"] == "reaper" and row["contract"] == "reaper.project-context.v1"
        }
        outgoing = {
            row["from"] for row in self.manifest["routes"]
            if row["to"] == "reaper" and row["from"] != "reaper"
        }
        self.assertEqual(peer_ids, incoming)
        self.assertEqual(peer_ids, outgoing)

    def test_peer_routes_are_mediated_by_reaper(self) -> None:
        for route in self.manifest["routes"]:
            if route["from"] != "reaper" and route["to"] != "reaper":
                self.assertEqual("reaper", route.get("via"), route["id"])

    def test_direct_peer_route_is_rejected(self) -> None:
        changed = copy.deepcopy(self.manifest)
        route = next(row for row in changed["routes"] if row["from"] != "reaper" and row["to"] != "reaper")
        route.pop("via")
        self.assertTrue(any("mediated by Reaper" in issue for issue in validate_manifest(changed)))

    def test_dangling_contract_is_rejected(self) -> None:
        changed = copy.deepcopy(self.manifest)
        changed["routes"][0]["contract"] = "unknown.contract.v99"
        self.assertTrue(any("does not export" in issue or "does not import" in issue
                            for issue in validate_manifest(changed)))

    def test_peer_descriptor_matches_central_registry(self) -> None:
        node = next(row for row in self.manifest["repositories"] if row["id"] == "pytyliki")
        route_ids = sorted(
            row["id"] for row in self.manifest["routes"]
            if row["from"] == "pytyliki" or row["to"] == "pytyliki"
        )
        peer = {
            "schema": "ivan-vhs.reaper-portfolio-peer.v1",
            "version": "1.0.0",
            "repository": {"id": "pytyliki", "full_name": "Ivan-VHS/Pytyliki"},
            "reaper": {"repository": "Ivan-VHS/Reaper",
                       "fabric_schema": "ivan-vhs.reaper-portfolio-fabric.v1"},
            "role": node["role"],
            "authority": node["authority"],
            "exports": node["exports"],
            "imports": node["imports"],
            "routes": route_ids,
            "guardrails": ["Read-only evidence and explicit native capability boundary."],
            "verification": {"files": ["README.md"]},
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "README.md").write_text("# fixture\n", encoding="utf-8")
            self.assertEqual([], validate_peer_manifest(
                self.manifest, peer, "Ivan-VHS/Pytyliki", root
            ))

    def test_peer_descriptor_cannot_claim_another_repository(self) -> None:
        node = next(row for row in self.manifest["repositories"] if row["id"] == "pytyliki")
        peer = {
            "schema": "ivan-vhs.reaper-portfolio-peer.v1", "version": "1.0.0",
            "repository": {"id": "pytyliki", "full_name": "Ivan-VHS/DAK"},
            "reaper": {"repository": "Ivan-VHS/Reaper",
                       "fabric_schema": "ivan-vhs.reaper-portfolio-fabric.v1"},
            "role": node["role"], "authority": node["authority"],
            "exports": node["exports"], "imports": node["imports"], "routes": [],
            "guardrails": ["Guardrail."], "verification": {"files": ["README.md"]},
        }
        issues = validate_peer_manifest(self.manifest, peer, "Ivan-VHS/Pytyliki")
        self.assertTrue(any("must be Ivan-VHS/Pytyliki" in issue for issue in issues))


if __name__ == "__main__":
    unittest.main()
