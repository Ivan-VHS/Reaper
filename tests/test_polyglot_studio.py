from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.polyglot_studio import (
    FLEET,
    LANGUAGES,
    StudioError,
    detect_language,
    find_project_root,
    git_command,
    resolve_workspace_path,
    search_workspace,
    task_plan,
    toolchain_inventory,
)


class LanguageDetectionTests(unittest.TestCase):
    def test_detects_polyglot_source_extensions(self) -> None:
        samples = {
            "main.rpr": "Reaper",
            "main.ka": "Reaper",
            "main.c": "C",
            "main.cpp": "C++",
            "main.cs": "C#",
            "main.ts": "TypeScript",
            "main.rs": "Rust",
            "main.go": "Go",
            "main.swift": "Swift",
            "main.erl": "Erlang",
            "query.sql": "SQL",
            "script.ps1": "PowerShell",
        }
        for filename, expected in samples.items():
            with self.subTest(filename=filename):
                self.assertEqual(detect_language(filename), expected)

    def test_detects_special_project_files(self) -> None:
        self.assertEqual(detect_language("Dockerfile"), "Dockerfile")
        self.assertEqual(detect_language("CMakeLists.txt"), "CMake")
        self.assertEqual(detect_language("Makefile"), "C/C++ Build")
        self.assertEqual(detect_language("unknown.xyz"), "Plain Text")

    def test_fleet_and_language_registry_are_stable_and_unique(self) -> None:
        names = [repo.name for repo in FLEET]
        languages = [adapter.name for adapter in LANGUAGES]
        self.assertEqual(len(names), 10)
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual(set(names), {
            "Reaper", "Pytyliki", "OPlague", "VentuSample", "DAK",
            "Kaskad", "SAM", "Kungen", "Potreby", "DIND",
        })
        self.assertGreaterEqual(len(languages), 25)
        self.assertEqual(len(languages), len(set(languages)))
        self.assertTrue(all(repo.url.startswith("https://github.com/Ivan-VHS/") for repo in FLEET))


class WorkspaceBoundaryTests(unittest.TestCase):
    def test_resolves_workspace_relative_file(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            target = resolve_workspace_path(root, "src/main.py")
            self.assertEqual(target, (root / "src" / "main.py").resolve())

    def test_rejects_parent_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "workspace"
            root.mkdir()
            outside = Path(temp) / "secret.txt"
            outside.write_text("private", encoding="utf-8")
            with self.assertRaises(StudioError):
                resolve_workspace_path(root, "../secret.txt")

    def test_rejects_symlink_escape_when_supported(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "workspace"
            root.mkdir()
            outside = Path(temp) / "outside"
            outside.mkdir()
            try:
                (root / "external").symlink_to(outside, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("symlink creation is unavailable on this host")
            with self.assertRaises(StudioError):
                resolve_workspace_path(root, "external/data.txt")


class ProjectRootTests(unittest.TestCase):
    def test_finds_nearest_nested_project_root(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            workspace = Path(temp)
            project = workspace / "SAM"
            source = project / "src" / "main.rs"
            source.parent.mkdir(parents=True)
            source.write_text("fn main() {}\\n", encoding="utf-8")
            (project / "Cargo.toml").write_text("[package]\\nname='sam'\\n", encoding="utf-8")
            self.assertEqual(find_project_root(workspace, source), project.resolve())

    def test_falls_back_to_workspace_when_no_project_marker_exists(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            workspace = Path(temp)
            source = workspace / "notes" / "readme.md"
            source.parent.mkdir()
            source.write_text("notes\\n", encoding="utf-8")
            self.assertEqual(find_project_root(workspace, source), workspace.resolve())


class TaskPlanningTests(unittest.TestCase):
    def test_reaper_check_uses_the_existing_reference_runtime(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "sample.rpr"
            source.write_text("emit 1\n", encoding="utf-8")
            plan = task_plan(root, "check", source)
            self.assertEqual(len(plan), 1)
            self.assertEqual(plan[0][1:4], ("-m", "reaper", "--check"))
            self.assertEqual(plan[0][-1], str(source.resolve()))

    def test_python_compile_plan_is_shell_free(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "pyproject.toml").write_text("[project]\nname='sample'\n", encoding="utf-8")
            plan = task_plan(root, "build")
            self.assertEqual(len(plan), 1)
            self.assertEqual(plan[0][1:3], ("-m", "compileall"))
            self.assertTrue(all(isinstance(part, str) for part in plan[0]))

    def test_cmake_test_plan_builds_before_testing(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "CMakeLists.txt").write_text("project(sample)\n", encoding="utf-8")
            fake_tools = {"cmake": "/tools/cmake", "ctest": "/tools/ctest"}
            plan = task_plan(root, "test", lookup=lambda name: fake_tools.get(name))
            self.assertEqual(len(plan), 3)
            self.assertEqual(plan[0][0], "/tools/cmake")
            self.assertEqual(plan[1][1], "--build")
            self.assertEqual(plan[2][0], "/tools/ctest")

    def test_sql_is_not_executed_without_a_database_contract(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "migration.sql"
            source.write_text("DROP TABLE data;\n", encoding="utf-8")
            self.assertEqual(task_plan(root, "run", source), ())

    def test_custom_project_command_expands_paths_without_a_shell(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "src" / "main.rs"
            source.parent.mkdir()
            source.write_text("fn main() {}\n", encoding="utf-8")
            manifest = {
                "schema": "vhs.polyglot-workspace.v1",
                "commands": {"build": ["cargo", "build", "--manifest-path", "{workspace}/Cargo.toml"],
                             "run": ["runner", "{file}"]},
            }
            (root / ".vhs-ide.json").write_text(json.dumps(manifest), encoding="utf-8")
            self.assertEqual(task_plan(root, "run", source), (("runner", str(source.resolve())),))
            self.assertEqual(task_plan(root, "build")[0][-1], str(root.resolve() / "Cargo.toml"))

    def test_custom_project_command_rejects_wrong_schema_and_invalid_argv(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".vhs-ide.json").write_text(
                json.dumps({"schema": "other", "commands": {"build": ["make"]}}),
                encoding="utf-8",
            )
            with self.assertRaises(StudioError):
                task_plan(root, "build")
            (root / ".vhs-ide.json").write_text(
                json.dumps({"schema": "vhs.polyglot-workspace.v1", "commands": {"build": [""]}}),
                encoding="utf-8",
            )
            with self.assertRaises(StudioError):
                task_plan(root, "build")

    def test_unknown_task_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(StudioError):
                task_plan(temp, "deploy")


class WorkspaceSearchTests(unittest.TestCase):
    def test_search_finds_text_and_skips_generated_folders(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            (root / "build").mkdir()
            (root / "src" / "main.py").write_text("def shared_contract():\n    return True\n", encoding="utf-8")
            (root / "build" / "generated.py").write_text("shared_contract()\n", encoding="utf-8")
            results = search_workspace(root, "shared_contract")
            self.assertEqual(len(results), 1)
            self.assertEqual(results[0][0], "src/main.py")

    def test_empty_search_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(StudioError):
                search_workspace(temp, "   ")


class GitCommandTests(unittest.TestCase):
    def test_stage_command_targets_one_file_only(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            source = root / "main.py"
            source.write_text("print('ok')\n", encoding="utf-8")
            with patch("reaper.polyglot_studio.shutil.which", return_value="/tools/git"):
                command = git_command(root, "stage-file", file_path=source)
            self.assertEqual(command, ("/tools/git", "add", "--", "main.py"))
            self.assertNotIn("-A", command)
            self.assertNotIn("--all", command)

    def test_commit_requires_a_message_and_only_commits_staged_content(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            with patch("reaper.polyglot_studio.shutil.which", return_value="/tools/git"):
                with self.assertRaises(StudioError):
                    git_command(root, "commit")
                command = git_command(root, "commit", message="add IDE panel")
            self.assertEqual(command, ("/tools/git", "commit", "-m", "add IDE panel"))

    def test_unsupported_git_action_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            with patch("reaper.polyglot_studio.shutil.which", return_value="/tools/git"):
                with self.assertRaises(StudioError):
                    git_command(root, "force-push")


class ToolchainInventoryTests(unittest.TestCase):
    def test_inventory_is_path_only_and_has_a_stable_schema(self) -> None:
        inventory = toolchain_inventory(search_path="")
        self.assertEqual(inventory["schema"], "vhs.polyglot.toolchain-inventory.v1")
        self.assertIn("PATH lookup only", inventory["probe"])
        self.assertTrue(inventory["tools"])
        self.assertTrue(all("available" in item and "path" in item for item in inventory["tools"]))


if __name__ == "__main__":
    unittest.main()
