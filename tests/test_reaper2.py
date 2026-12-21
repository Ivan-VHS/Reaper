from __future__ import annotations

import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.apps import list_apps
from reaper.reaper2 import (
    PACKAGE_ID,
    Reaper2Error,
    Reaper2Installer,
    resolve_install_order,
)


SOURCE_COMMITS = {
    "pytyliki": "764db495163154cc022d73d529ef5ffc4d1d7f60",
    "oplage": "2caabaeb9d882cb0d693f91e44dd514055ff1c3c",
    "ventusample": "7c67c73eb101a1556567732734646bd0665fd7cd",
}


class Reaper2InstallerTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name) / "Reaper2"
        self.installer = Reaper2Installer(self.root)

    def test_catalog_contains_studio_tools_and_pinned_ecosystem_sources(self) -> None:
        catalog = {item["id"]: item for item in self.installer.catalog()}
        self.assertIn("reaper-studio", catalog)
        self.assertEqual(
            sum(1 for package_id in catalog if package_id.startswith("tool-")),
            list_apps()["count"],
        )
        for package_id, commit in SOURCE_COMMITS.items():
            self.assertEqual(catalog[package_id]["kind"], "source")
            self.assertEqual(catalog[package_id]["commit"], commit)
            self.assertEqual(len(catalog[package_id]["commit"]), 40)

    def test_bundled_activation_is_idempotent_and_does_not_copy_code(self) -> None:
        first = self.installer.install_many(["reaper-studio"])
        second = self.installer.install_many(["reaper-studio"])
        self.assertEqual(first[0]["status"], "activated")
        self.assertEqual(second[0]["status"], "already-installed")
        self.assertTrue(self.installer.state_file.is_file())
        self.assertFalse((self.root / "sources" / "reaper-studio").exists())

    def test_tool_activation_does_not_require_studio(self) -> None:
        package_id = "tool-game-tuner"
        result = self.installer.install_many([package_id])
        self.assertEqual(result[0]["status"], "activated")
        installed = self.installer.installed()
        self.assertIn(package_id, installed)
        self.assertNotIn("reaper-studio", installed)

    def test_remove_bundled_component_only_disables_registration(self) -> None:
        self.installer.install_many(["tool-log-sieve"])
        result = self.installer.uninstall("tool-log-sieve")
        self.assertEqual(result["status"], "removed")
        self.assertNotIn("tool-log-sieve", self.installer.installed())

    def test_unknown_package_and_unsafe_identifier_are_rejected(self) -> None:
        self.assertTrue(PACKAGE_ID.fullmatch("tool-game-tuner"))
        self.assertFalse(PACKAGE_ID.fullmatch("../runtime"))
        with self.assertRaises(Reaper2Error):
            self.installer.install_many(["not-a-package"])

    def test_install_order_is_dependency_first_and_deterministic(self) -> None:
        packages = {
            "app": {"dependencies": ["runtime", "ui"]},
            "runtime": {"dependencies": []},
            "ui": {"dependencies": ["runtime"]},
        }
        self.assertEqual(resolve_install_order(packages, ["app"]), ["runtime", "ui", "app"])
        self.assertEqual(resolve_install_order(packages, ["app"]), ["runtime", "ui", "app"])

    def test_dependency_cycle_and_missing_dependency_fail_closed(self) -> None:
        with self.assertRaisesRegex(Reaper2Error, "cycle"):
            resolve_install_order({
                "a": {"dependencies": ["b"]},
                "b": {"dependencies": ["a"]},
            }, ["a"])
        with self.assertRaisesRegex(Reaper2Error, "unknown package"):
            resolve_install_order({"a": {"dependencies": ["missing"]}}, ["a"])

    def test_source_install_requires_git_without_creating_package_files(self) -> None:
        with patch("reaper.reaper2.shutil.which", return_value=None):
            with self.assertRaisesRegex(Reaper2Error, "Git is required"):
                self.installer.install_many(["pytyliki"])
        self.assertFalse((self.root / "sources" / "pytyliki").exists())
        self.assertNotIn("pytyliki", self.installer.installed())

    def test_source_install_is_pinned_and_verifiable(self) -> None:
        commit = SOURCE_COMMITS["pytyliki"]
        remote = "https://github.com/Ivan-VHS/Pytyliki.git"

        def fake_run(command, **kwargs):
            arguments = command[3:]
            cwd = Path(kwargs["cwd"])
            if arguments[:2] == ["init", "--quiet"]:
                (cwd / ".git").mkdir()
            if arguments[:2] == ["remote", "get-url"]:
                return subprocess.CompletedProcess(command, 0, remote + "\n", "")
            if arguments[:2] == ["rev-parse", "HEAD"]:
                return subprocess.CompletedProcess(command, 0, commit + "\n", "")
            return subprocess.CompletedProcess(command, 0, "", "")

        with patch("reaper.reaper2.shutil.which", return_value="git"), patch(
            "reaper.reaper2.subprocess.run", side_effect=fake_run
        ):
            result = self.installer.install_many(["pytyliki"])
            verification = self.installer.verify()

        self.assertEqual(result[0]["status"], "source-installed")
        self.assertTrue((self.root / "sources" / "pytyliki" / ".git").is_dir())
        self.assertEqual(verification, [{"id": "pytyliki", "status": "verified"}])


    def test_source_update_refuses_to_discard_local_changes(self) -> None:
        source = self.installer.sources_dir / "pytyliki"
        source.mkdir()
        (source / ".git").mkdir()
        local_file = source / "local-notes.txt"
        local_file.write_text("keep my work", encoding="utf-8")
        previous = {"kind": "source", "commit": SOURCE_COMMITS["pytyliki"]}

        def fake_run(command, **kwargs):
            self.assertEqual(command[3:], ["status", "--porcelain", "--untracked-files=all"])
            return subprocess.CompletedProcess(command, 0, "?? local-notes.txt\\n", "")

        with patch("reaper.reaper2.shutil.which", return_value="git"), patch(
            "reaper.reaper2.subprocess.run", side_effect=fake_run
        ):
            with self.assertRaisesRegex(Reaper2Error, "has local changes"):
                self.installer._stage_source(
                    next(item for item in self.installer._packages.values() if item["id"] == "pytyliki"),
                    previous,
                )

        self.assertEqual(local_file.read_text(encoding="utf-8"), "keep my work")
        self.assertEqual(list(self.installer.staging_dir.iterdir()), [])

    def test_source_commit_mismatch_rolls_back_staging_directory(self) -> None:
        def fake_run(command, **kwargs):
            arguments = command[3:]
            cwd = Path(kwargs["cwd"])
            if arguments[:2] == ["init", "--quiet"]:
                (cwd / ".git").mkdir()
            if arguments[:2] == ["remote", "get-url"]:
                return subprocess.CompletedProcess(
                    command, 0, "https://github.com/Ivan-VHS/Pytyliki.git\n", ""
                )
            if arguments[:2] == ["rev-parse", "HEAD"]:
                return subprocess.CompletedProcess(command, 0, "0" * 40 + "\n", "")
            return subprocess.CompletedProcess(command, 0, "", "")

        with patch("reaper.reaper2.shutil.which", return_value="git"), patch(
            "reaper.reaper2.subprocess.run", side_effect=fake_run
        ):
            with self.assertRaisesRegex(Reaper2Error, "pinned"):
                self.installer.install_many(["pytyliki"])

        self.assertFalse((self.root / "sources" / "pytyliki").exists())
        self.assertNotIn("pytyliki", self.installer.installed())
        self.assertEqual(list(self.installer.staging_dir.iterdir()), [])


    def test_state_kind_and_source_path_must_match_catalog(self) -> None:
        self.installer.state_file.write_text(
            json.dumps({
                "schema": "reaper2.install-state.v1",
                "version": 1,
                "installed": {"reaper-studio": {
                    "kind": "source",
                    "commit": SOURCE_COMMITS["pytyliki"],
                    "repository": "Ivan-VHS/Pytyliki",
                    "path": "sources/reaper-studio",
                }},
            }),
            encoding="utf-8",
        )
        with self.assertRaisesRegex(Reaper2Error, "kind does not match the catalog"):
            self.installer.installed()

    def test_state_rejects_source_path_traversal(self) -> None:
        self.installer.state_file.write_text(
            json.dumps({
                "schema": "reaper2.install-state.v1",
                "version": 1,
                "installed": {"pytyliki": {
                    "kind": "source",
                    "commit": SOURCE_COMMITS["pytyliki"],
                    "repository": "Ivan-VHS/Pytyliki",
                    "path": "../../outside",
                }},
            }),
            encoding="utf-8",
        )
        with self.assertRaisesRegex(Reaper2Error, "source installation record is invalid"):
            self.installer.installed()


    def test_c17_package_selection_contract_compiles_and_runs(self) -> None:
        compiler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if compiler is None:
            self.skipTest("no C17 compiler is available")
        repository_root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / "reaper2-catalog-tests"
            command = [
                compiler,
                "-std=c17",
                "-Wall",
                "-Wextra",
                "-Wpedantic",
                "-Wconversion",
                "-Wshadow",
                "-I",
                str(repository_root / "include"),
                str(repository_root / "src" / "reaper2_catalog.c"),
                str(repository_root / "tests" / "test_reaper2_catalog.c"),
                "-o",
                str(executable),
            ]
            built = subprocess.run(command, capture_output=True, text=True, timeout=60, check=False)
            self.assertEqual(built.returncode, 0, built.stderr or built.stdout)
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, timeout=10, check=False
            )
            self.assertEqual(result.returncode, 0, result.stderr or result.stdout)
            self.assertIn("Reaper2 native catalog selection tests passed", result.stdout)


    def test_duplicate_state_keys_are_rejected(self) -> None:
        self.installer.state_file.write_text(
            '{"schema":"reaper2.install-state.v1","version":1,'
            '"installed":{},"installed":{}}',
            encoding="utf-8",
        )
        with self.assertRaisesRegex(Reaper2Error, "duplicate JSON key"):
            self.installer.installed()

    def test_state_symlink_is_rejected(self) -> None:
        self.installer.state_file.unlink(missing_ok=True)
        outside = Path(self.temporary.name) / "outside.json"
        outside.write_text('{"installed":{}}', encoding="utf-8")
        self.installer.state_file.symlink_to(outside)
        with self.assertRaisesRegex(Reaper2Error, "symbolic link"):
            self.installer.installed()


if __name__ == "__main__":
    unittest.main()
