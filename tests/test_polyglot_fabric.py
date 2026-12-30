from __future__ import annotations

import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER_PATH = ROOT / ".polyglot-fabric" / "runner.py"
SPEC = importlib.util.spec_from_file_location("polyglot_fabric_runner", RUNNER_PATH)
fabric = importlib.util.module_from_spec(SPEC)
assert SPEC is not None and SPEC.loader is not None
SPEC.loader.exec_module(fabric)


class PolyglotFabricTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.manifest = {
            "schema_version": 1,
            "project": {"name": "fabric-test"},
            "discovery": {"extensions": {}},
            "interoperability": {"contracts": ["versioned-json"]},
            "runtimes": {},
            "build": {"targets": {"default": {"steps": []}}},
            "services": [],
        }

    def tearDown(self):
        self.temp.cleanup()

    def test_manifest_accepts_known_contract(self):
        path = self.root / "polyglot.fabric.json"
        path.write_text(json.dumps(self.manifest), encoding="utf-8")
        loaded = fabric.load(path)
        self.assertEqual(loaded["project"]["name"], "fabric-test")

    def test_manifest_rejects_unknown_schema_version(self):
        path = self.root / "polyglot.fabric.json"
        self.manifest["schema_version"] = 99
        path.write_text(json.dumps(self.manifest), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "schema_version"):
            fabric.load(path)

    def test_scan_counts_source_families_and_skips_build_folders(self):
        (self.root / "src").mkdir()
        (self.root / "build").mkdir()
        (self.root / "src" / "main.py").write_text("print('ok')", encoding="utf-8")
        (self.root / "src" / "engine.rs").write_text("fn main() {}", encoding="utf-8")
        (self.root / "build" / "generated.js").write_text("ignored()", encoding="utf-8")
        result = fabric.scan(self.root, self.manifest)
        counts = {item["name"]: item["files"] for item in result["languages"]}
        self.assertEqual(counts, {"python": 1, "rust": 1})
        self.assertEqual(result["files"], 2)

    def test_independent_steps_run_and_dependency_waits(self):
        first = self.root / "first.txt"
        second = self.root / "second.txt"
        self.manifest["build"]["targets"]["default"]["steps"] = [
            {"id": "first", "command": [sys.executable, "-c", f"open(r'{first}', 'w').write('1')"]},
            {"id": "second", "command": [sys.executable, "-c", f"open(r'{second}', 'w').write('2')"]},
            {"id": "join", "depends_on": ["first", "second"],
             "command": [sys.executable, "-c", f"assert open(r'{first}').read() + open(r'{second}').read() == '12'"]},
        ]
        self.assertEqual(fabric.build(self.root, self.manifest, "default", 2), 0)

    def test_build_graph_cycle_fails_closed(self):
        self.manifest["build"]["targets"]["default"]["steps"] = [
            {"id": "first", "depends_on": ["second"], "command": ["echo", "1"]},
            {"id": "second", "depends_on": ["first"], "command": ["echo", "2"]},
        ]
        self.assertEqual(fabric.build(self.root, self.manifest, "default", 2), 2)

    def test_working_directory_cannot_escape_repository(self):
        with self.assertRaisesRegex(ValueError, "escapes repository root"):
            fabric.safe_cwd(self.root, "../outside")

    def test_mixed_source_parser_keeps_language_blocks_separate(self):
        path = self.root / "smoke.poly"
        path.write_text(
            "%% python name=python_worker\nprint('python')\n%% end\n"
            "%% javascript name=javascript_worker\nconsole.log('javascript')\n%% end\n",
            encoding="utf-8",
        )
        blocks = fabric.parse_poly(path)
        self.assertEqual([item["language"] for item in blocks], ["python", "javascript"])
        self.assertEqual(fabric.run_poly(path, self.root, self.manifest, 2), 0)

    def test_duplicate_mixed_block_names_are_rejected(self):
        path = self.root / "duplicate.poly"
        path.write_text(
            "%% python name=worker\nprint(1)\n%% end\n"
            "%% javascript name=worker\nconsole.log(2)\n%% end\n",
            encoding="utf-8",
        )
        with self.assertRaisesRegex(ValueError, "duplicate block name"):
            fabric.parse_poly(path)

    def test_every_builtin_runtime_has_a_matching_temp_source_suffix(self):
        self.assertGreaterEqual(len(fabric.RUNTIMES), 20)
        for language in fabric.RUNTIMES:
            with self.subTest(language=language):
                self.assertIn(language, fabric.POLY_EXT)

    def test_vhs_domain_files_are_discoverable(self):
        expected = {
            ".rpr": "reaper",
            ".ptl": "pytyliki",
            ".vnt": "ventusample",
            ".vas": "ventusample",
            ".yni": "ynifed",
            ".opl": "opl",
            ".oplag": "oplag",
        }
        for suffix, language in expected.items():
            with self.subTest(suffix=suffix):
                self.assertEqual(fabric.EXT.get(suffix), language)


if __name__ == "__main__":
    unittest.main()
