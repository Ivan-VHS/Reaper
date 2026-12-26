from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.package_manager import lock_project
from reaper.project_hub import build_project_hub, render_project_hub


class ReaperProjectHubTests(unittest.TestCase):
    def _project(self, root: Path, *, name: str = "hub-fixture") -> Path:
        root.mkdir(parents=True, exist_ok=True)
        (root / "README.md").write_text("Project Hub fixture\n", encoding="utf-8")
        (root / "policy.rpr").write_text(
            "export craft is_ready() {\n"
            "    yield true\n"
            "}\n",
            encoding="utf-8",
        )
        (root / "main.rpr").write_text(
            'import "policy.rpr" as policy\n'
            'make ready := policy["is_ready"]()\n',
            encoding="utf-8",
        )
        (root / "orphan.rpr").write_text("make unused := 1\n", encoding="utf-8")
        project_manifest = {
            "schema": "reaper.project/v1",
            "name": name,
            "entrypoints": ["main.rpr"],
        }
        (root / "reaper.project.json").write_text(
            json.dumps(project_manifest), encoding="utf-8"
        )
        package_manifest = {
            "schema": "reaper.package.v1",
            "name": "hub-fixture",
            "version": "1.0.0",
            "edition": "1.0",
            "entry": "main.rpr",
            "files": ["README.md", "main.rpr", "policy.rpr"],
            "dependencies": {},
        }
        (root / "reaper.package.json").write_text(
            json.dumps(package_manifest), encoding="utf-8"
        )
        lock_project(root)
        return root

    def test_hub_combines_static_graph_source_inventory_and_package_lock(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._project(Path(temporary) / "sample")
            report = build_project_hub(root)

            self.assertEqual(report["schema"], "reaper.project-hub.v1")
            self.assertEqual(report["state"], "verified")
            self.assertEqual(report["summary"]["source_files"], 3)
            self.assertEqual(report["summary"]["imported_modules"], 2)
            self.assertEqual(report["summary"]["entrypoints"], 1)
            self.assertEqual(report["package"]["status"], "verified")
            self.assertEqual(len(report["modules"]), 2)
            self.assertEqual(
                report["edges"],
                [{"from": "main.rpr", "to": "policy.rpr"}],
            )

    def test_hub_distinguishes_unconfigured_directory_from_failed_validation(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "scratch.rpr").write_text("make ready := true\n", encoding="utf-8")

            report = build_project_hub(root)

            self.assertEqual(report["state"], "unconfigured")
            self.assertFalse(report["project_contract"]["configured"])
            self.assertEqual(report["summary"]["source_files"], 1)

    def test_stale_package_lock_is_reported_as_attention(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._project(Path(temporary) / "sample")
            (root / "README.md").write_text("changed after lock\n", encoding="utf-8")

            report = build_project_hub(root)

            self.assertEqual(report["package"]["status"], "invalid")
            self.assertEqual(report["state"], "attention")
            self.assertTrue(any(item["source"] == "package" for item in report["diagnostics"]))

    def test_html_escapes_project_controlled_text(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._project(
                Path(temporary) / "sample",
                name="<script>alert(1)</script>",
            )
            rendered = render_project_hub(build_project_hub(root))

            self.assertIn("&lt;script&gt;alert(1)&lt;/script&gt;", rendered)
            self.assertNotIn("<h1><script>alert(1)</script></h1>", rendered)
            self.assertIn("Project Hub", rendered)
            self.assertIn("moduleSearch", rendered)

    def test_source_inventory_ignores_build_and_metadata_directories(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "src").mkdir()
            (root / "build").mkdir()
            (root / ".reaper").mkdir()
            (root / "src" / "main.rpr").write_text("make ok := true\n", encoding="utf-8")
            (root / "build" / "generated.rpr").write_text("make build := true\n", encoding="utf-8")
            (root / ".reaper" / "generated.rpr").write_text("make cache := true\n", encoding="utf-8")

            report = build_project_hub(root)

            self.assertEqual(
                [item["path"] for item in report["source_files"]],
                ["src/main.rpr"],
            )

    def test_broken_project_manifest_symlink_is_not_treated_as_unconfigured(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            try:
                (root / "reaper.project.json").symlink_to(root / "missing.json")
            except (OSError, NotImplementedError):
                self.skipTest("file symlinks are unavailable on this host")

            report = build_project_hub(root)

            self.assertEqual(report["state"], "attention")
            self.assertEqual(report["project_contract"]["status"], "invalid")

    def test_broken_package_lock_symlink_is_not_treated_as_unlocked(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = self._project(Path(temporary) / "sample")
            (root / "reaper.lock.json").unlink()
            try:
                (root / "reaper.lock.json").symlink_to(root / "missing-lock.json")
            except (OSError, NotImplementedError):
                self.skipTest("file symlinks are unavailable on this host")

            report = build_project_hub(root)

            self.assertEqual(report["state"], "attention")
            self.assertEqual(report["package"]["status"], "invalid")

    def test_project_root_symlink_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            root = base / "real"
            root.mkdir()
            link = base / "link"
            try:
                link.symlink_to(root, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("directory symlinks are unavailable on this host")

            with self.assertRaises(ValueError):
                build_project_hub(link)


if __name__ == "__main__":
    unittest.main()
