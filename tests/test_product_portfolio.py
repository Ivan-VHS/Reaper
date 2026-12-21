from __future__ import annotations

import contextlib
import io
import json
import math
import tempfile
import unittest
from pathlib import Path

from reaper.portfolio_backend import (
    PortfolioError,
    build_report,
    calculate_target_price,
    calculate_unit_economics,
    get_project,
    main,
    _loopback_host,
)


def write_json(path: Path, value: object) -> None:
    path.write_text(json.dumps(value), encoding="utf-8")


class ProductPortfolioBackendTests(unittest.TestCase):
    def create_workspace(self, root: Path) -> Path:
        write_json(
            root / "quality-commercial.v1.json",
            {
                "schema": "test.quality-commercial.v1",
                "project": {
                    "id": "sample",
                    "name": "Sample Project",
                    "scope": "Evidence-driven sample product.",
                },
                "criteria": [
                    {
                        "id": "core-quality",
                        "intent": "Core implementation is complete.",
                        "controls": {
                            "quality": {"status": "implemented"},
                            "execution": {"status": "implemented"},
                            "commercial": {"status": "planned"},
                        },
                    },
                    {
                        "id": "release-proof",
                        "intent": "Release is reproducible.",
                        "controls": {
                            "quality": {"status": "planned"},
                            "execution": {"status": "implemented"},
                            "commercial": {"status": "not_assessed"},
                        },
                    },
                ],
            },
        )
        write_json(
            root / "market-development.v1.json",
            {
                "schema": "test.market-development.v1",
                "version": 1,
                "project": {
                    "id": "sample",
                    "name": "Sample Project",
                    "repository": "Ivan-VHS/Sample",
                },
                "product": {
                    "category": "Developer workstation",
                    "summary": "A focused test product with an auditable workflow.",
                    "proof_points": ["Deterministic execution."],
                    "non_claims": ["No paid demand is established."],
                },
                "audiences": [
                    {
                        "id": "developers",
                        "audience": "Systems developers",
                        "need": "Repeatable evidence.",
                        "value": "A traceable local workflow.",
                    }
                ],
                "commercial_gates": {
                    "market_validation": {"status": "not_assessed"},
                    "pricing": {"status": "not_set"},
                    "unit_economics": {"status": "not_assessed"},
                    "licensing": {"status": "manual_review_required"},
                    "support": {"status": "planned"},
                    "distribution": {"status": "implemented"},
                },
            },
        )
        write_json(
            root / "project-hierarchy.v1.json",
            {
                "schema": "test.project-hierarchy.v1",
                "version": 1,
                "project": {"id": "sample"},
                "directoryRoots": [
                    {"path": "src", "purpose": "Product implementation."},
                    {"path": "tests", "purpose": "Automated verification."},
                ],
            },
        )
        return root

    def test_report_uses_reaper_engine_and_preserves_project_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            workspace = self.create_workspace(Path(temporary))
            report = build_report(workspace)

        self.assertEqual(report["schema"], "reaper.product-portfolio-report/v1")
        self.assertEqual(report["summary"]["project_count"], 1)
        project = report["projects"][0]
        self.assertEqual(project["id"], "sample")
        self.assertEqual(project["repository"], "Ivan-VHS/Sample")
        self.assertAlmostEqual(project["scores"]["quality"], 0.625)
        self.assertAlmostEqual(project["scores"]["execution"], 1.0)
        self.assertAlmostEqual(project["scores"]["commercial_controls"], 0.125)
        self.assertAlmostEqual(project["scores"]["overall_maturity"], (0.625 + 1.0 + 0.125) / 3)
        self.assertEqual(project["stage"], "engineering-expansion")
        self.assertEqual([item["path"] for item in project["sections"]], ["src", "tests"])
        self.assertEqual(project["segments"][0]["audience"], "Systems developers")
        self.assertEqual(project["proof_points"], ["Deterministic execution."])
        self.assertGreater(len(project["gaps"]), 0)
        self.assertEqual(project["proposed_offers"][0]["tier"], "Core")
        self.assertFalse(report["financial_assumptions"]["prices_published"])
        self.assertFalse(report["financial_assumptions"]["valuation_calculated"])

    def test_project_lookup_uses_stable_id(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            workspace = self.create_workspace(Path(temporary))
            project = get_project(workspace, "sample")
            self.assertEqual(project["name"], "Sample Project")
            with self.assertRaises(PortfolioError):
                get_project(workspace, "missing")

    def test_missing_quality_profile_is_not_silently_promoted(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_json(
                root / "project-contract.json",
                {"project": {"id": "bare", "name": "Bare Project", "repository": "local/bare"}},
            )
            report = build_report(root)

        project = report["projects"][0]
        self.assertEqual(project["stage"], "profile-incomplete")
        self.assertEqual(project["scores"]["quality"], 0)
        self.assertFalse(project["profiles"]["quality_commercial"])
        self.assertFalse(project["profiles"]["market_development"])
        self.assertEqual(len(project["gaps"]), 6)
        self.assertTrue(all(gap["kind"] == "commercial_gate" for gap in project["gaps"]))

    def test_cost_derived_price_is_not_a_market_price_claim(self) -> None:
        quote = calculate_target_price(10.0, 0.5)
        self.assertEqual(quote["cost_floor_price"], 20.0)
        self.assertEqual(quote["unit_contribution_before_fixed_costs"], 10.0)
        self.assertFalse(quote["market_price_recommendation"])

    def test_cost_calculator_rejects_invalid_economic_inputs(self) -> None:
        for cost, margin in ((-1, 0.5), (10, -0.1), (10, 0.95), (math.nan, 0.5), (10, math.inf), (10**1000, 0.5)):
            with self.subTest(cost=cost, margin=margin):
                with self.assertRaises(PortfolioError):
                    calculate_target_price(cost, margin)

    def test_unit_economics_calculates_contribution_and_break_even(self) -> None:
        result = calculate_unit_economics(
            unit_cost=10.0,
            fixed_costs=100.0,
            quantity=20,
            selling_price=25.0,
            channel_fee_rate=0.10,
        )
        self.assertEqual(result["channel_fee_per_unit"], 2.5)
        self.assertEqual(result["contribution_per_unit_before_fixed_costs"], 12.5)
        self.assertEqual(result["contribution_margin_after_channel_fee"], 0.5)
        self.assertEqual(result["gross_margin_before_channel_fee"], 0.6)
        self.assertEqual(result["projected_revenue"], 500.0)
        self.assertEqual(result["projected_variable_cost"], 200.0)
        self.assertEqual(result["projected_channel_fees"], 50.0)
        self.assertEqual(result["projected_contribution_before_fixed_costs"], 250.0)
        self.assertEqual(result["projected_operating_result_before_tax"], 150.0)
        self.assertEqual(result["break_even_units_exact"], 8.0)
        self.assertFalse(result["market_demand_validated"])
        self.assertFalse(result["taxes_included"])

    def test_unit_economics_rejects_invalid_inputs_and_unprofitable_contribution(self) -> None:
        invalid = (
            (-1, 100, 10, 25, 0.1),
            (10, -1, 10, 25, 0.1),
            (10, 100, 0, 25, 0.1),
            (10, 100, 10.5, 25, 0.1),
            (10, 100, 10, 0, 0.1),
            (10, 100, 10, 25, 0.95),
            (math.nan, 100, 10, 25, 0.1),
            (10**1000, 100, 10, 25, 0.1),
        )
        for values in invalid:
            with self.subTest(values=values):
                with self.assertRaises(PortfolioError):
                    calculate_unit_economics(*values)

        loss = calculate_unit_economics(
            unit_cost=30,
            fixed_costs=100,
            quantity=10,
            selling_price=25,
            channel_fee_rate=0.1,
        )
        self.assertFalse(loss["break_even_possible"])
        self.assertIsNone(loss["break_even_units_exact"])
        self.assertLess(loss["projected_operating_result_before_tax"], 0)

    def test_loopback_binding_rejects_public_interfaces(self) -> None:
        self.assertTrue(_loopback_host("127.0.0.1"))
        self.assertTrue(_loopback_host("::1"))
        self.assertFalse(_loopback_host("0.0.0.0"))
        self.assertFalse(_loopback_host("192.0.2.1"))

    def test_manifest_size_limit_is_enforced(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "quality-commercial.v1.json").write_text(" " * (2 * 1024 * 1024 + 1), encoding="utf-8")
            with self.assertRaises(PortfolioError):
                build_report(root)

    def test_cli_report_emits_json(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            workspace = self.create_workspace(Path(temporary))
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main(["report", "--workspace", str(workspace)])

        self.assertEqual(result, 0)
        parsed = json.loads(output.getvalue())
        self.assertEqual(parsed["projects"][0]["id"], "sample")


if __name__ == "__main__":
    unittest.main()
