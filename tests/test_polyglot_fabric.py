from __future__ import annotations

import json
import tempfile
import threading
import time
import unittest
from pathlib import Path
import sys

from reaper.polyglot_fabric import (
    FabricError,
    TaskResult,
    execute_graph,
    extract_loom,
    load_fleet_tasks,
    parse_loom,
    parse_project_manifest,
)


class LoomContainerTests(unittest.TestCase):
    def test_parses_multiple_languages_and_unescapes_reserved_markers(self) -> None:
        source = "\n".join((
            "#!vhs-loom/1",
            '%%vhs:unit {"id":"policy","language":"reaper","path":"src/policy.rpr"}',
            'export craft answer() { yield 42 }',
            "%%vhs:end",
            '%%vhs:unit {"id":"helper","language":"python","path":"tools/helper.py"}',
            'print("mixed")',
            r"\%%vhs:end",
            "%%vhs:end",
        ))
        units = parse_loom(source)
        self.assertEqual([unit.language for unit in units], ["reaper", "python"])
        self.assertEqual(units[0].path, "src/policy.rpr")
        self.assertEqual(units[1].source, 'print("mixed")\n%%vhs:end')

    def test_extracts_sources_without_overwriting_existing_files(self) -> None:
        source = "\n".join((
            "#!vhs-loom/1",
            '%%vhs:unit {"id":"core","language":"c11","path":"native/core.c"}',
            "int core(void) { return 42; }",
            "%%vhs:end",
            '%%vhs:unit {"id":"tool","language":"python","path":"tools/run.py"}',
            'print("ready")',
            "%%vhs:end",
        ))
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            bundle = root / "sample.loom"
            destination = root / "out"
            bundle.write_text(source, encoding="utf-8")
            extracted = extract_loom(bundle, destination)
            self.assertEqual(len(extracted), 2)
            self.assertIn("return 42", (destination / "native" / "core.c").read_text(encoding="utf-8"))
            with self.assertRaises(FabricError):
                extract_loom(bundle, destination)

    def test_rejects_path_traversal_duplicate_ids_and_language_mismatch(self) -> None:
        cases = (
            "\n".join(("#!vhs-loom/1",
                      '%%vhs:unit {"id":"x","language":"python","path":"../outside.py"}',
                      "print(1)", "%%vhs:end")),
            "\n".join(("#!vhs-loom/1",
                      '%%vhs:unit {"id":"x","language":"python","path":"a.py"}',
                      "print(1)", "%%vhs:end",
                      '%%vhs:unit {"id":"x","language":"python","path":"b.py"}',
                      "print(2)", "%%vhs:end")),
            "\n".join(("#!vhs-loom/1",
                      '%%vhs:unit {"id":"x","language":"rust","path":"a.py"}',
                      "fn main() {}", "%%vhs:end")),
        )
        for source in cases:
            with self.subTest(source=source):
                with self.assertRaises(FabricError):
                    parse_loom(source)

    def test_accepts_slint_and_archival_language_units(self) -> None:
        source = "\n".join((
            "#!vhs-loom/1",
            '%%vhs:unit {"id":"view","language":"slint","path":"ui/main.slint"}',
            "export component MainWindow {}",
            "%%vhs:end",
            '%%vhs:unit {"id":"archive","language":"malbolge","path":"archive/seed.mb"}',
            "('&%:# !~}|{",
            "%%vhs:end",
        ))
        units = parse_loom(source)
        self.assertEqual([unit.language for unit in units], ["slint", "malbolge"])

    def test_rejects_unclosed_and_nested_units(self) -> None:
        with self.assertRaises(FabricError):
            parse_loom("\n".join((
                "#!vhs-loom/1",
                '%%vhs:unit {"id":"a","language":"python","path":"a.py"}',
                "print(1)",
            )))
        with self.assertRaises(FabricError):
            parse_loom("\n".join((
                "#!vhs-loom/1",
                '%%vhs:unit {"id":"a","language":"python","path":"a.py"}',
                '%%vhs:unit {"id":"b","language":"rust","path":"b.rs"}',
                "fn main() {}",
                "%%vhs:end",
            )))


class FleetGraphTests(unittest.TestCase):
    def test_aggregates_namespaced_tasks_and_reports_missing_checkouts(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            workspace = Path(temp)
            for repo_name, output in (("Reaper", "build/reaper"), ("Pytyliki", "build/pytyliki")):
                checkout = workspace / repo_name
                (checkout / ".git").mkdir(parents=True)
                polyglot = checkout / "polyglot"
                polyglot.mkdir()
                document = {
                    "schema": "vhs.polyglot-project.v1",
                    "languages": [{"id": "python", "role": "test host", "maturity": "partial"}],
                    "tasks": [{
                        "id": "test",
                        "language": "python",
                        "argv": [sys.executable, "-c", "pass"],
                        "outputs": [output],
                    }],
                }
                (polyglot / "project.v1.json").write_text(
                    json.dumps(document), encoding="utf-8"
                )
            fleet = {
                "schema": "vhs.polyglot-fleet.v1",
                "repositories": [
                    {"id": "reaper", "path": "Reaper"},
                    {"id": "pytyliki", "path": "Pytyliki"},
                    {"id": "dind", "path": "DIND"},
                ],
            }
            manifest = workspace / "fleet.json"
            manifest.write_text(json.dumps(fleet), encoding="utf-8")

            tasks, skipped = load_fleet_tasks(workspace, manifest)
            self.assertEqual([task.task_id for task in tasks], ["pytyliki.test", "reaper.test"])
            self.assertEqual(
                {task.outputs[0] for task in tasks},
                {"Pytyliki/build/pytyliki", "Reaper/build/reaper"},
            )
            self.assertEqual(skipped, (("dind", "checkout directory is missing"),))


class TaskGraphTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def manifest(self, tasks: list[dict[str, object]]) -> dict[str, object]:
        return {
            "schema": "vhs.polyglot-project.v1",
            "languages": [{"id": "python"}, {"id": "c11"}, {"id": "reaper"}],
            "tasks": tasks,
        }

    def test_parallel_branches_join_only_after_dependencies_finish(self) -> None:
        tasks = parse_project_manifest(self.manifest([
            {"id": "python-tests", "language": "python", "argv": [sys.executable, "-c", "pass"],
             "outputs": ["build/python"]},
            {"id": "native-build", "language": "c11", "argv": [sys.executable, "-c", "pass"],
             "outputs": ["build/native"]},
            {"id": "package", "language": "reaper", "argv": [sys.executable, "-c", "pass"],
             "depends_on": ["python-tests", "native-build"], "outputs": ["dist/app"]},
        ]), self.root)

        lock = threading.Lock()
        active = 0
        peak = 0
        finished: set[str] = set()
        package_started_after = False

        def fake_execute(task):
            nonlocal active, peak, package_started_after
            with lock:
                if task.task_id == "package":
                    package_started_after = {"python-tests", "native-build"}.issubset(finished)
                active += 1
                peak = max(peak, active)
            time.sleep(0.05)
            with lock:
                active -= 1
                finished.add(task.task_id)
            return TaskResult(task.task_id, "passed", returncode=0)

        results = execute_graph(tasks, max_workers=2, execute=fake_execute)
        self.assertEqual([item.status for item in results], ["passed", "passed", "passed"])
        self.assertGreaterEqual(peak, 2)
        self.assertTrue(package_started_after)

    def test_failed_dependency_skips_only_its_downstream_branch(self) -> None:
        tasks = parse_project_manifest(self.manifest([
            {"id": "bad", "language": "python", "argv": ["fake-python"], "outputs": ["build/bad"]},
            {"id": "good", "language": "c11", "argv": ["fake-c"], "outputs": ["build/good"]},
            {"id": "blocked", "language": "reaper", "argv": ["fake-reaper"],
             "depends_on": ["bad"], "outputs": ["build/blocked"]},
            {"id": "continues", "language": "reaper", "argv": ["fake-reaper"],
             "depends_on": ["good"], "outputs": ["build/continues"]},
        ]), self.root)
        called: list[str] = []

        def fake_execute(task):
            called.append(task.task_id)
            status = "failed" if task.task_id == "bad" else "passed"
            return TaskResult(task.task_id, status, returncode=1 if status == "failed" else 0)

        results = {item.task_id: item for item in execute_graph(tasks, max_workers=3, execute=fake_execute)}
        self.assertEqual(results["bad"].status, "failed")
        self.assertEqual(results["blocked"].status, "skipped")
        self.assertEqual(results["good"].status, "passed")
        self.assertEqual(results["continues"].status, "passed")
        self.assertNotIn("blocked", called)

    def test_serializes_tasks_that_share_undeclared_outputs(self) -> None:
        tasks = parse_project_manifest(self.manifest([
            {"id": "first", "language": "python", "argv": ["fake"], "cwd": "."},
            {"id": "second", "language": "c11", "argv": ["fake"], "cwd": "."},
        ]), self.root)
        lock = threading.Lock()
        active = 0
        peak = 0

        def fake_execute(task):
            nonlocal active, peak
            with lock:
                active += 1
                peak = max(peak, active)
            time.sleep(0.02)
            with lock:
                active -= 1
            return TaskResult(task.task_id, "passed")

        execute_graph(tasks, max_workers=2, execute=fake_execute)
        self.assertEqual(peak, 1)

    def test_validates_unknown_dependency_and_cycle(self) -> None:
        with self.assertRaises(FabricError):
            parse_project_manifest(self.manifest([
                {"id": "a", "language": "python", "argv": ["x"], "depends_on": ["missing"]},
            ]), self.root)
        with self.assertRaises(FabricError):
            parse_project_manifest(self.manifest([
                {"id": "a", "language": "python", "argv": ["x"], "depends_on": ["b"]},
                {"id": "b", "language": "c11", "argv": ["x"], "depends_on": ["a"]},
            ]), self.root)

    def test_rejects_shell_command_strings(self) -> None:
        for argv in (["bash", "-lc", "echo unsafe"], ["cmd.exe", "/c", "echo unsafe"],
                     ["powershell", "-Command", "Write-Host unsafe"],
                     [r"C:\Windows\System32\cmd.exe", "/c", "echo unsafe"],
                     ["env", "bash", "-c", "echo unsafe"],
                     ["sudo", "--", "sh", "-c", "echo unsafe"]):
            with self.subTest(argv=argv):
                with self.assertRaises(FabricError):
                    parse_project_manifest(self.manifest([
                        {"id": "shell", "language": "python", "argv": argv},
                    ]), self.root)

    def test_rejects_workspace_escape_and_undeclared_language(self) -> None:
        with self.assertRaises(FabricError):
            parse_project_manifest(self.manifest([
                {"id": "escape", "language": "python", "argv": ["x"], "cwd": "../"},
            ]), self.root)
        with self.assertRaises(FabricError):
            parse_project_manifest({
                "schema": "vhs.polyglot-project.v1",
                "languages": [{"id": "python"}],
                "tasks": [{"id": "bad", "language": "rust", "argv": ["x"]}],
            }, self.root)

    def test_executes_real_argv_without_a_shell(self) -> None:
        tasks = parse_project_manifest(self.manifest([
            {"id": "python-smoke", "language": "python",
             "argv": [sys.executable, "-c", "print('polyglot-ok')"]},
        ]), self.root)
        result = execute_graph(tasks, max_workers=1)[0]
        self.assertEqual(result.status, "passed")
        self.assertIn("polyglot-ok", result.stdout)


if __name__ == "__main__":
    unittest.main()
