from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from reaper.project_atlas import build_project_atlas, write_project_atlas
from reaper.project_cli import check_project


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path) -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "policy.rpr").write_text(
            "export craft policy_ready() { yield true }\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "policy.rpr" as policy\n'
            'make ready := policy["policy_ready"]()\n',
            encoding="utf-8",
        )
        manifest = root / "reaper.project.json"
        manifest.write_text(json.dumps({
            "schema": "reaper.project/v1",
            "name": "Atlas Fixture",
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
        }), encoding="utf-8")
        return manifest

    def test_check_report_exposes_project_relative_nodes_and_edges(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self._project(Path(directory) / "fixture")
            report = check_project(manifest)

            self.assertTrue(report["ok"])
            self.assertEqual({item["path"] for item in report["modules"]},
                             {"main.rpr", "policy.rpr"})
            self.assertIn({"from": "main.rpr", "to": "policy.rpr"}, report["edges"])
            self.assertTrue(all(not Path(item["path"]).is_absolute()
                                for item in report["modules"]))

    def test_atlas_writes_offline_html_and_optional_json_report(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "fixture"
            manifest = self._project(root)
            html_path = root / "out" / "atlas.html"
            json_path = root / "out" / "atlas.json"

            result = write_project_atlas(manifest, html_path, json_path)
            document = html_path.read_text(encoding="utf-8")
            machine_report = json.loads(json_path.read_text(encoding="utf-8"))

            self.assertTrue(result["report"]["ok"])
            self.assertEqual(result["html_path"], str(html_path))
            self.assertEqual(result["json_path"], str(json_path))
            self.assertIn("Module dependency graph", document)
            self.assertIn("main.rpr", document)
            self.assertIn("policy.rpr", document)
            self.assertEqual(len(machine_report["edges"]), 1)
            self.assertNotIn(str(root), document)
            self.assertNotIn(str(root), json_path.read_text(encoding="utf-8"))

    def test_atlas_embeds_untrusted_text_without_script_injection(self) -> None:
        report = {
            "schema": "reaper.project-check-report/v1",
            "project": '</title><script>alert("project")</script>',
            "ok": False,
            "module_count": 1,
            "total_source_bytes": 12,
            "entrypoints": [{"entrypoint": "main.rpr", "ok": False}],
            "modules": [{
                "path": '</script><script>alert("module")</script>.rpr',
                "source_sha256": "a" * 64,
                "size_bytes": 12,
                "local_effects": [],
                "imports": [],
                "exports": [],
                "diagnostics": [],
                "ok": False,
            }],
            "edges": [],
            "effect_closure": [],
            "denied_effects": [],
            "graph_sha256": "b" * 64,
            "errors": ['</script><script>alert("error")</script>'],
        }
        document = build_project_atlas(report)

        self.assertNotIn('</script><script>alert("project")', document)
        self.assertNotIn('</script><script>alert("module")', document)
        self.assertNotIn('</script><script>alert("error")', document)
        self.assertIn(r'\u003c/script\u003e', document)
        self.assertIn("NEEDS ATTENTION", document)


    def test_atlas_refuses_to_overwrite_entrypoints_and_imported_modules(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "fixture"
            manifest = self._project(root)
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, root / "main.rpr")
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, root / "atlas.html", root / "policy.rpr")
            self.assertIn("import", (root / "main.rpr").read_text(encoding="utf-8"))
            self.assertIn("export craft", (root / "policy.rpr").read_text(encoding="utf-8"))

    def test_atlas_rejects_misleading_output_extensions(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self._project(Path(directory) / "fixture")
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, manifest.parent / "atlas.rpr")
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, manifest.parent / "atlas.html", manifest.parent / "report.html")

    def test_repository_manifest_tracks_the_self_hosted_compiler(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        manifest = repository / "reaper.project.json"
        report = check_project(manifest)

        self.assertTrue(report["ok"], report["errors"])
        modules = {item["path"] for item in report["modules"]}
        self.assertIn("selfhost/compiler_authority.rpr", modules)
        self.assertIn("selfhost/execution_kernel.rpr", modules)
        self.assertIn("selfhost/compiler.rpr", modules)
        self.assertIn("selfhost/lexer_core.rpr", modules)
        self.assertIn("selfhost/program_parser_core.rpr", modules)
        self.assertIn("selfhost/vm_core.rpr", modules)
        self.assertIn("selfhost/native_backend_core.rpr", modules)
        self.assertIn(
            {"from": "selfhost/compiler_authority.rpr", "to": "selfhost/compiler.rpr"},
            report["edges"],
        )
        self.assertIn(
            {"from": "selfhost/execution_kernel.rpr", "to": "selfhost/compiler.rpr"},
            report["edges"],
        )

    def test_failed_project_report_keeps_diagnostics_portable(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "fixture"
            manifest = self._project(root)
            (root / "main.rpr").write_text("make broken :=\n", encoding="utf-8")
            html_path = root / "out" / "atlas.html"
            json_path = root / "out" / "atlas.json"

            result = write_project_atlas(manifest, html_path, json_path)
            document = html_path.read_text(encoding="utf-8")
            machine_report = json_path.read_text(encoding="utf-8")

            self.assertFalse(result["report"]["ok"])
            self.assertNotIn(str(root), document)
            self.assertNotIn(str(root), machine_report)
            self.assertIn("./main.rpr", document)
            self.assertIn("./main.rpr", machine_report)

    def test_atlas_refuses_to_overwrite_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self._project(Path(directory) / "fixture")
            with self.assertRaises(ValueError):
                write_project_atlas(manifest, manifest)


if __name__ == "__main__":
    unittest.main()
