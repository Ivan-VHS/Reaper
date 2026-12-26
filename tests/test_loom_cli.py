from __future__ import annotations

import json
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path

from reaper.loom_cli import _render_passport, main
from reaper.project_cli import check_project


class ReaperLoomTests(unittest.TestCase):
    def _project(self, root: Path) -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "shared.rpr").write_text(
            'export craft project_message() { yield "One project. One graph." }\n',
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "shared.rpr" as shared\n'
            'make message := shared["project_message"]()\n',
            encoding="utf-8",
        )
        manifest = {
            "schema": "reaper.project/v1",
            "name": "Loom Fixture",
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        manifest_path = root / "reaper.project.json"
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        return manifest_path

    def test_project_report_exposes_normalized_graph(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "fixture")
            report = check_project(manifest)
            self.assertTrue(report["ok"])
            self.assertEqual(set(report["modules"]), {"main.rpr", "shared.rpr"})
            self.assertEqual(report["modules"]["main.rpr"]["imports"], ["shared.rpr"])
            self.assertEqual(report["edges"], [{"from": "main.rpr", "to": "shared.rpr"}])

    def test_passport_command_writes_self_contained_dashboard(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "fixture")
            output = Path(temp) / "out" / "passport.html"
            stdout = StringIO()
            with redirect_stdout(stdout):
                code = main(["passport", str(manifest.parent), "--output", str(output)])
            self.assertEqual(code, 0)
            page = output.read_text(encoding="utf-8")
            self.assertIn("REAPER LOOM / PROJECT SYSTEM", page)
            self.assertIn("Loom Fixture", page)
            self.assertIn("main.rpr", page)
            self.assertIn("shared.rpr", page)
            self.assertIn("One project.", page)
            self.assertIn("OFFLINE / SELF-CONTAINED", page)

    def test_failed_project_still_gets_failure_passport(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "fixture")
            (manifest.parent / "main.rpr").write_text("make broken := (\n", encoding="utf-8")
            output = Path(temp) / "failure.html"
            stdout = StringIO()
            with redirect_stdout(stdout):
                code = main(["passport", str(manifest), "--output", str(output)])
            self.assertEqual(code, 1)
            self.assertTrue(output.is_file())
            self.assertIn("NEEDS ATTENTION", output.read_text(encoding="utf-8"))

    def test_passport_escapes_untrusted_project_labels(self) -> None:
        page = _render_passport({
            "project": "</script><script>alert(1)</script>",
            "ok": False,
            "module_count": 0,
            "total_source_bytes": 0,
            "effect_closure": [],
            "denied_effects": [],
            "graph_sha256": None,
            "entrypoints": [],
            "modules": {},
            "edges": [],
            "errors": [],
        })
        self.assertNotIn("</script><script>alert(1)</script>", page)
        self.assertIn(r"\u003c/script\u003e", page)

    def test_passport_refuses_to_overwrite_reaper_source(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "fixture")
            source = manifest.parent / "main.rpr"
            original = source.read_text(encoding="utf-8")
            with redirect_stdout(StringIO()):
                code = main(["passport", str(manifest), "--output", str(source)])
            self.assertEqual(code, 2)
            self.assertEqual(source.read_text(encoding="utf-8"), original)


if __name__ == "__main__":
    unittest.main()
