from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve()
PACKAGE = HERE.parents[1]
sys.path.insert(0, str(PACKAGE))

from workbench_tools import HANDLERS, WorkbenchInputError, run_tool  # noqa: E402


class WorkbenchContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = json.loads((PACKAGE / "workbench_catalog.v1.json").read_text(encoding="utf-8"))

    def test_exactly_fifty_unique_tools_and_handlers(self) -> None:
        tools = self.catalog["tools"]
        self.assertEqual(self.catalog["tool_count"], 50)
        self.assertEqual(len(tools), 50)
        names = [tool["tool_name"] for tool in tools]
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual(set(names), set(HANDLERS))

    def test_every_tool_has_a_reaper_source_module(self) -> None:
        for tool in self.catalog["tools"]:
            path = PACKAGE / "plugins" / f"{tool['tool_name']}.rpr"
            self.assertTrue(path.is_file(), path)
            source = path.read_text(encoding="utf-8")
            self.assertIn("craft plugin_descriptor()", source)
            self.assertIn(tool["tool_name"], source)

    def test_extractive_summary_and_keywords(self) -> None:
        result = run_tool("summarize_text", {"text": "Alpha systems matter. Beta systems scale. Alpha systems improve."})
        self.assertTrue(result["ok"])
        self.assertGreaterEqual(result["result"]["summary_sentences"], 1)
        keywords = run_tool("extract_keywords", {"text": "Reaper runtime Reaper compiler runtime", "top_k": 3})
        self.assertEqual(keywords["result"]["keywords"][0]["term"], "reaper")

    def test_secret_scan_redacts_evidence(self) -> None:
        token = "ghp_" + "A" * 30
        result = run_tool("scan_secrets", {"text": f"TOKEN={token}"})
        serialized = json.dumps(result)
        self.assertEqual(result["result"]["count"], 1)
        self.assertNotIn(token, serialized)
        self.assertIn("[redacted]", serialized)

    def test_redaction_masks_email(self) -> None:
        result = run_tool("redact_sensitive_data", {"text": "Contact a.person@example.com today."})
        self.assertNotIn("a.person@example.com", result["result"]["redacted_text"])
        self.assertEqual(result["result"]["findings"]["email"], 1)

    def test_dependency_order_and_cycle_detection(self) -> None:
        good = run_tool("dependency_plan", {"tasks": [
            {"id": "build", "depends_on": ["spec"]}, {"id": "spec", "depends_on": []}]})
        self.assertEqual(good["result"]["execution_order"], ["spec", "build"])
        bad = run_tool("dependency_plan", {"tasks": [
            {"id": "a", "depends_on": ["b"]}, {"id": "b", "depends_on": ["a"]}]})
        self.assertFalse(bad["result"]["valid"])
        self.assertEqual(set(bad["result"]["cycle_or_blocked_nodes"]), {"a", "b"})

    def test_csv_profile_and_comparison(self) -> None:
        profile = run_tool("profile_csv", {"csv_text": "id,amount\n1,10\n2,20\n"})
        self.assertEqual(profile["result"]["rows"], 2)
        compare = run_tool("compare_csv", {"before_csv": "id,name\n1,A\n2,B\n",
            "after_csv": "id,name\n1,A2\n3,C\n", "key_column": "id"})
        self.assertEqual(compare["result"]["counts"], {"added": 1, "removed": 1, "changed": 1})

    def test_json_validator_handles_valid_and_invalid(self) -> None:
        valid = run_tool("validate_json", {"json_text": "{\"ok\":true}"})
        invalid = run_tool("validate_json", {"json_text": "{bad"})
        self.assertTrue(valid["result"]["valid"])
        self.assertFalse(invalid["result"]["valid"])

    def test_capacity_planning_never_exceeds_budget(self) -> None:
        result = run_tool("make_daily_plan", {"tasks": [
            {"title": "A", "duration_minutes": 90, "urgency": 5},
            {"title": "B", "duration_minutes": 60, "urgency": 4}], "available_minutes": 100})
        self.assertLessEqual(result["result"]["used_minutes"], 100)
        self.assertEqual(result["result"]["remaining_minutes"], 10)

    def test_openapi_minimum_contract(self) -> None:
        spec = {"openapi": "3.1.0", "info": {"title": "API", "version": "1"}, "paths": {"/health": {"get": {}}}}
        result = run_tool("validate_openapi_spec", {"spec_json": json.dumps(spec)})
        self.assertTrue(result["result"]["valid"])

    def test_markdown_linter_detects_heading_gap(self) -> None:
        result = run_tool("lint_markdown", {"markdown": "# Title\n### Gap\n"})
        codes = {item["code"] for item in result["result"]["issues"]}
        self.assertIn("MD001", codes)

    def test_regex_tool_does_not_execute_patterns(self) -> None:
        result = run_tool("inspect_regex", {"pattern": "(?P<slug>[a-z]+)-[0-9]+"})
        self.assertEqual(result["result"]["execution"], "not_run")
        bad = run_tool("inspect_regex", {"pattern": "(["})
        self.assertFalse(bad["result"]["valid"])

    def test_budget_arithmetic(self) -> None:
        result = run_tool("calculate_budget", {"items": [
            {"name": "hosting", "amount": 20, "category": "infra"},
            {"name": "domain", "amount": 10, "category": "infra"}], "budget": 25})
        self.assertEqual(result["result"]["total"], 30)
        self.assertTrue(result["result"]["over_budget"])

    def test_invalid_argument_is_rejected(self) -> None:
        with self.assertRaises(WorkbenchInputError):
            run_tool("summarize_text", {"text": 123})
        with self.assertRaises(WorkbenchInputError):
            run_tool("not_a_tool", {})

    def test_catalog_policy_is_local_only(self) -> None:
        policy = self.catalog["execution_policy"]
        self.assertFalse(policy["network_access"])
        self.assertFalse(policy["filesystem_access"])
        self.assertFalse(policy["subprocess_access"])
        self.assertEqual(policy["write_actions"], "none; every tool is read-only or produces an in-memory draft/result")


if __name__ == "__main__":
    unittest.main()
