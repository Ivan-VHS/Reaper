from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter, ReaperRuntimeError


ROOT = Path(__file__).resolve().parents[1]
ENTRY = ROOT / "examples" / "_volt15_test_entry.rpr"
IMPORT = 'import "../stdlib/volt15.rpr" as volt15\n'


class Volt15ReaperIntegrationTests(unittest.TestCase):
    def capture(self, source: str, engine: str = "treewalk") -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(
            IMPORT + source,
            filename=str(ENTRY),
            engine=engine,
        )
        return output

    def test_catalog_dispatch_and_numeric_parameter_in_both_engines(self) -> None:
        source = """
        make all_modules := volt15["catalog"]("")
        make grid_modules := volt15["catalog"]("GRID")
        make single := volt15["run_one"](6, "0.85", 2026)
        make by_slug := volt15["run_one"]("switchboard", "COMPACT", 19)
        emit volt15["module_count"]()
        emit size(all_modules)
        emit size(grid_modules)
        emit single["id"]
        emit single["score"]
        emit by_slug["slug"]
        emit contains(by_slug["summary"], "COMPACT")
        """
        expected = ["15", "15", "2", "6", "97.75", "switchboard", "true"]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.capture(source, engine), expected)

    def test_all_handlers_are_deterministic_and_reported(self) -> None:
        source = """
        make first := volt15["run_all"]("", nothing, 2026)
        make second := volt15["run_all"]("", nothing, 2026)
        make report := volt15["build_report"](first)
        emit size(first)
        emit first[0]["slug"]
        emit first[14]["slug"]
        emit first == second
        emit report["summary"]["selected"]
        emit report["summary"]["failed"]
        """
        expected = ["15", "split-hero", "switchboard", "true", "15", "0"]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.capture(source, engine), expected)

    def test_category_filter_selects_only_matching_modules(self) -> None:
        output = self.capture(
            'make results := volt15["run_all"]("typography", nothing, 7)\n'
            'emit size(results)\nemit results[0]["id"]\nemit results[1]["id"]\n'
        )
        self.assertEqual(output, ["2", "4", "14"])

    def test_json_and_html_exports_are_valid_and_escape_untrusted_text(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            json_path = Path(directory) / "volt15-report.json"
            html_path = Path(directory) / "volt15-report.html"
            quote = lambda value: json.dumps(str(value))
            source = (
                'make results := [volt15["run_one"](3, "<script>alert(1)</script>", 2026)]\n'
                f'emit volt15["save_json"]({quote(json_path)}, results)\n'
                f'emit volt15["save_html"]({quote(html_path)}, results)\n'
            )
            output = self.capture(source)

            payload = json.loads(json_path.read_text(encoding="utf-8"))
            html = html_path.read_text(encoding="utf-8")

        self.assertEqual(payload["schema"], "volt15.report/v1")
        self.assertEqual(payload["summary"]["selected"], 1)
        self.assertEqual(payload["runs"][0]["id"], 3)
        self.assertEqual(len(output), 2)
        self.assertIn("&lt;script&gt;", html)
        self.assertNotIn("<script>alert(1)</script>", html)
        self.assertIn("#FFD400", html)

    def test_unknown_module_selector_fails_explicitly(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "unknown module selector"):
            self.capture('volt15["run_one"]("not-a-module", nothing, 2026)')

    def test_out_of_range_inputs_use_documented_defaults_or_bounds(self) -> None:
        output = self.capture(
            'make ratio := volt15["run_one"](1, 9.0, 2026)\n'
            'make slider := volt15["run_one"](6, 4, 2026)\n'
            'make delta := volt15["run_one"](12, -18.5, 2026)\n'
            'emit contains(ratio["summary"], "58")\n'
            'emit slider["score"]\n'
            'emit delta["score"]\n'
        )
        self.assertEqual(output, ["true", "100", "92.6"])


if __name__ == "__main__":
    unittest.main()
