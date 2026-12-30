from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.project_atlas import (
    PROJECT_ATLAS_SCHEMA,
    ProjectAtlasError,
    inspect_project,
    write_project_atlas,
)


class ReaperProjectAtlasTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "Atlas Fixture") -> Path:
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
        manifest = {
            "schema": "reaper.project/v1",
            "name": name,
            "entrypoints": ["main.rpr"],
            "policy": {"deny_effects": []},
            "limits": {},
        }
        path = root / "reaper.project.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_project_manifest_produces_module_inventory_and_edges(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            root, report = inspect_project(manifest)
            self.assertEqual(root, manifest.parent.resolve())
            self.assertTrue(report["ok"])
            self.assertEqual(report["module_count"], 2)
            self.assertEqual(report["project_module_count"], 2)
            self.assertEqual(
                {item["path"] for item in report["modules"]},
                {"main.rpr", "policy.rpr"},
            )
            self.assertEqual(report["edges"], [{"from": "main.rpr", "to": "policy.rpr"}])

    def test_studio_project_manifest_is_adapted_without_rewriting_it(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "studio-project"
            root.mkdir()
            (root / "src").mkdir()
            (root / "src" / "main.rpr").write_text("make answer := 42\n", encoding="utf-8")
            manifest = root / "reaper.project.json"
            original = {
                "schema": "reaper.studio-project.v1",
                "project_id": "studio-demo",
                "name": "Studio Demo",
                "revision": 7,
                "entrypoint": "src/main.rpr",
            }
            manifest.write_text(json.dumps(original), encoding="utf-8")

            _, report = inspect_project(manifest)

            self.assertTrue(report["ok"])
            self.assertEqual(report["manifest_schema"], "reaper.studio-project.v1")
            self.assertEqual(report["project_id"], "studio-demo")
            self.assertEqual(report["revision"], 7)
            self.assertEqual(report["entrypoints"][0]["entrypoint"], "src/main.rpr")
            self.assertEqual(json.loads(manifest.read_text(encoding="utf-8")), original)

    def test_single_rpr_file_is_a_valid_atlas_input(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "main.rpr"
            source.write_text("make answer := 42\n", encoding="utf-8")

            root, report = inspect_project(source)

            self.assertEqual(root, source.parent.resolve())
            self.assertTrue(report["ok"])
            self.assertEqual(report["manifest_schema"], "single-source")
            self.assertEqual(report["entrypoints"][0]["entrypoint"], "main.rpr")

    def test_directory_input_finds_project_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            _, report = inspect_project(manifest.parent)
            self.assertTrue(report["ok"])
            self.assertEqual(Path(report["manifest"]), manifest.resolve())

    def test_html_is_self_contained_and_contains_static_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            output, report = write_project_atlas(manifest)
            html = output.read_text(encoding="utf-8")

            self.assertTrue(output.is_file())
            self.assertTrue(report["ok"])
            self.assertIn("REAPER PROJECT ATLAS", html)
            self.assertIn("Dependency constellation", html)
            self.assertIn("main.rpr", html)
            self.assertIn("policy.rpr", html)
            self.assertIn("Not assessed by Project Atlas", html)
            self.assertIn(PROJECT_ATLAS_SCHEMA, html)
            self.assertNotIn("https://", html)
            self.assertEqual(output.parent, manifest.parent / ".reaper" / "reports")

    def test_hostile_project_name_is_escaped_in_html_and_json_payload(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(
                Path(temp) / "project",
                name='<img src=x onerror="alert(1)">',
            )
            output, _ = write_project_atlas(manifest)
            html = output.read_text(encoding="utf-8")

            self.assertNotIn('<img src=x onerror="alert(1)">', html)
            self.assertIn("&lt;img", html)
            self.assertIn(r"\u003cimg", html)

    def test_atlas_cannot_overwrite_source_or_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(manifest, manifest.parent / "main.rpr")
            with self.assertRaises(ProjectAtlasError):
                write_project_atlas(manifest, manifest)

    def test_duplicate_manifest_keys_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            manifest = self._project(Path(temp) / "project")
            manifest.write_text(
                '{"schema":"reaper.project/v1","schema":"reaper.project/v1"}',
                encoding="utf-8",
            )
            with self.assertRaises(ProjectAtlasError):
                inspect_project(manifest)

    def test_studio_manifest_rejects_unsafe_entrypoint(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            root.mkdir()
            manifest = root / "reaper.project.json"
            manifest.write_text(
                json.dumps({
                    "schema": "reaper.studio-project.v1",
                    "project_id": "demo",
                    "name": "Demo",
                    "revision": 1,
                    "entrypoint": "../outside.rpr",
                }),
                encoding="utf-8",
            )
            with self.assertRaises(ProjectAtlasError):
                inspect_project(manifest)


    def _repository_map(self, root: Path) -> Path:
        (root / "project-atlas").mkdir(parents=True, exist_ok=True)
        for filename in ("README.md", "ARCHITECTURE.md", "LANGUAGE.md", "GETTING_STARTED.md"):
            (root / filename).write_text("# " + filename + "\n", encoding="utf-8")
        manifest = {
            "schema": "project-atlas.v1",
            "version": 1,
            "repository": {
                "name": "Reaper",
                "full_name": "Ivan-VHS/Reaper",
                "kind": "Language and toolchain",
                "subtitle": "One compiler graph",
            },
            "summary": "One repository map for the language, compiler and developer tools.",
            "flow": [
                {"label": "Source", "detail": "Canonical .rpr files."},
                {"label": "Frontend", "detail": "Lexing and parsing."},
                {"label": "FlowIR", "detail": "Typed intermediate representation."},
            ],
            "modules": [
                {
                    "id": "frontend",
                    "title": "Flow Frontend",
                    "layer": "Compiler core",
                    "description": "Lexer, parser and source profiles.",
                    "path": "ARCHITECTURE.md",
                },
                {
                    "id": "studio",
                    "title": "Reaper Studio",
                    "layer": "Developer surfaces",
                    "description": "Editor, project explorer and command center.",
                    "path": "README.md",
                },
            ],
            "sources": [
                {
                    "label": "Language reference",
                    "path": "LANGUAGE.md",
                    "kind": "reference",
                    "note": "Syntax and semantics.",
                },
                {
                    "label": "Getting started",
                    "path": "GETTING_STARTED.md",
                    "kind": "guide",
                    "note": "First project workflow.",
                },
            ],
            "verification": [
                {
                    "label": "Check example",
                    "command": "python -m reaper --check examples/flow.rpr",
                    "scope": "Runs the documented CLI validator.",
                }
            ],
            "boundaries": [
                {
                    "title": "One semantic authority",
                    "detail": "IDE surfaces share the compiler implementation.",
                }
            ],
            "ecosystem": [
                {
                    "name": "Pytyliki",
                    "full_name": "Ivan-VHS/Pytyliki",
                    "role": "Provides optional host characterization.",
                }
            ],
        }
        path = root / "project-atlas" / "atlas.json"
        path.write_text(json.dumps(manifest), encoding="utf-8")
        return path

    def test_repository_atlas_manifest_builds_top_level_architecture_view(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "repository"
            root.mkdir()
            manifest = self._repository_map(root)

            inspected_root, report = inspect_project(root)
            self.assertEqual(inspected_root, root.resolve())
            self.assertTrue(report["ok"])
            self.assertFalse(report["static_check"])
            self.assertEqual(report["atlas_kind"], "repository")
            self.assertEqual(report["manifest_schema"], "project-atlas.v1")
            self.assertEqual(report["project_id"], "Ivan-VHS/Reaper")
            self.assertEqual(len(report["architecture"]["modules"]), 2)
            self.assertEqual(len(report["architecture"]["flow"]), 3)
            self.assertEqual(Path(report["manifest"]), manifest.resolve())

            output, _ = write_project_atlas(root)
            page = output.read_text(encoding="utf-8")
            self.assertIn("Repository architecture spine", page)
            self.assertIn("Pipeline transitions", page)
            self.assertIn("Flow Frontend", page)
            self.assertIn("One repository map", page)
            self.assertIn("VERIFICATION RECIPES", page)
            self.assertIn("REAPER_PROJECT_ATLAS_V1", page)
            self.assertIn("INDEXED", page)
            self.assertNotIn("STATIC PROJECT CHECK</small>", page)
            self.assertIn("../../ARCHITECTURE.md", page)

    def test_source_map_inherits_nearest_repository_architecture_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "repository"
            root.mkdir()
            self._repository_map(root)
            source_dir = root / "examples"
            source_dir.mkdir()
            source = source_dir / "single.rpr"
            source.write_text("make answer := 42\n", encoding="utf-8")

            _, report = inspect_project(source)

            self.assertTrue(report["static_check"])
            self.assertEqual(report["manifest_schema"], "single-source")
            self.assertEqual(report["architecture"]["repository"]["full_name"], "Ivan-VHS/Reaper")

    def test_repository_atlas_rejects_missing_or_escaping_document_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "repository"
            root.mkdir()
            manifest = self._repository_map(root)
            document = json.loads(manifest.read_text(encoding="utf-8"))
            document["modules"][0]["path"] = "../outside.md"
            manifest.write_text(json.dumps(document), encoding="utf-8")

            with self.assertRaises(ProjectAtlasError):
                inspect_project(root)


    def test_studio_manifest_rejects_windows_and_non_normalized_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            root.mkdir()
            manifest = root / "reaper.project.json"
            invalid_paths = (
                "C:/outside.rpr",
                "src//main.rpr",
                "src/" + ("a" * 520) + ".rpr",
            )
            for entrypoint in invalid_paths:
                with self.subTest(entrypoint=entrypoint[:40]):
                    manifest.write_text(
                        json.dumps({
                            "schema": "reaper.studio-project.v1",
                            "project_id": "demo",
                            "name": "Demo",
                            "revision": 1,
                            "entrypoint": entrypoint,
                        }),
                        encoding="utf-8",
                    )
                    with self.assertRaises(ProjectAtlasError):
                        inspect_project(manifest)

    def test_repository_manifest_rejects_windows_drive_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "repository"
            root.mkdir()
            manifest = self._repository_map(root)
            document = json.loads(manifest.read_text(encoding="utf-8"))
            document["modules"][0]["path"] = "C:/outside.md"
            manifest.write_text(json.dumps(document), encoding="utf-8")

            with self.assertRaises(ProjectAtlasError):
                inspect_project(root)


if __name__ == "__main__":
    unittest.main()
