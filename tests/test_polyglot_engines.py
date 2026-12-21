from __future__ import annotations

import json
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.polyglot_engines import (
    DapSession,
    EngineError,
    LspSession,
    TaskEngine,
    parse_diagnostics,
    resolve_debug_launch,
    resolve_protocol_command,
    workspace_dependencies,
    workspace_health,
)


FAKE_LSP_SERVER = r"""
import json
import sys

while True:
    headers = {}
    while True:
        line = sys.stdin.buffer.readline()
        if not line:
            sys.exit(0)
        if line in (b"\r\n", b"\n"):
            break
        key, value = line.decode("ascii").split(":", 1)
        headers[key.strip().lower()] = value.strip()
    length = int(headers["content-length"])
    message = json.loads(sys.stdin.buffer.read(length).decode("utf-8"))
    if "id" not in message:
        if message.get("method") == "textDocument/didOpen":
            uri = message.get("params", {}).get("textDocument", {}).get("uri", "")
            notification = {
                "jsonrpc": "2.0",
                "method": "textDocument/publishDiagnostics",
                "params": {
                    "uri": uri,
                    "diagnostics": [{
                        "range": {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 5}},
                        "severity": 2,
                        "code": "FAKE001",
                        "message": "fake language-server diagnostic",
                    }],
                },
            }
            payload = json.dumps(notification).encode("utf-8")
            sys.stdout.buffer.write(f"Content-Length: {len(payload)}\r\n\r\n".encode("ascii") + payload)
            sys.stdout.buffer.flush()
        continue
    method = message.get("method")
    result = {
        "initialize": {"capabilities": {"completionProvider": True, "hoverProvider": True}},
        "textDocument/completion": [{"label": "polyglotCompletion", "kind": 3}],
        "textDocument/hover": {"contents": {"kind": "plaintext", "value": "fake hover"}},
        "textDocument/definition": [],
        "textDocument/references": [],
        "textDocument/documentSymbol": [{"name": "main", "kind": 12, "range": {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 10}}, "selectionRange": {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 4}}}],
        "workspace/symbol": [{"name": "main", "kind": 12, "location": {"uri": "file:///main.py", "range": {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 4}}}}],
        "textDocument/codeAction": [{"title": "Apply safe fix", "kind": "quickfix", "edit": {}}],
        "textDocument/rename": {"changes": {"file:///main.py": [{"range": {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 5}}, "newText": "renamed"}]}},
        "textDocument/semanticTokens/full": {"data": [0, 0, 5, 1, 0]},
        "shutdown": None,
    }.get(method, {})
    payload = json.dumps({"jsonrpc": "2.0", "id": message["id"], "result": result}).encode("utf-8")
    sys.stdout.buffer.write(f"Content-Length: {len(payload)}\r\n\r\n".encode("ascii") + payload)
    sys.stdout.buffer.flush()
"""

FAKE_DAP_SERVER = r"""
import json
import sys

next_seq = 1
while True:
    headers = {}
    while True:
        line = sys.stdin.buffer.readline()
        if not line:
            sys.exit(0)
        if line in (b"\r\n", b"\n"):
            break
        key, value = line.decode("ascii").split(":", 1)
        headers[key.strip().lower()] = value.strip()
    length = int(headers["content-length"])
    message = json.loads(sys.stdin.buffer.read(length).decode("utf-8"))
    if message.get("type") != "request":
        continue
    command = message.get("command")
    body = {
        "initialize": {"supportsTerminateRequest": True, "supportsConfigurationDoneRequest": True},
        "launch": {},
        "configurationDone": {},
        "threads": {"threads": [{"id": 1, "name": "main"}]},
        "stackTrace": {"stackFrames": [{"id": 100, "name": "main", "line": 3, "column": 1}], "totalFrames": 1},
        "scopes": {"scopes": [{"name": "Locals", "variablesReference": 200}]},
        "variables": {"variables": [{"name": "answer", "value": "42", "variablesReference": 0}]},
        "continue": {"allThreadsContinued": True},
        "next": {},
        "stepIn": {},
        "stepOut": {},
        "pause": {},
        "terminate": {},
        "disconnect": {},
    }.get(command, {})
    response = {
        "seq": next_seq,
        "type": "response",
        "request_seq": message["seq"],
        "command": command,
        "success": True,
        "body": body,
    }
    next_seq += 1
    payload = json.dumps(response).encode("utf-8")
    sys.stdout.buffer.write(f"Content-Length: {len(payload)}\r\n\r\n".encode("ascii") + payload)
    sys.stdout.buffer.flush()
"""


class ProtocolCommandTests(unittest.TestCase):
    def test_debug_launch_expands_workspace_and_program_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "src" / "main.rpr"
            source.parent.mkdir()
            source.write_text("emit 1\\n", encoding="utf-8")
            (root / ".vhs-ide.json").write_text(json.dumps({
                "schema": "vhs.polyglot-workspace.v1",
                "debugLaunch": {"Reaper": {
                    "program": "{file}",
                    "cwd": "{workspace}",
                    "args": ["--workspace", "{workspace}"],
                    "stopOnEntry": True,
                }},
            }), encoding="utf-8")
            config = resolve_debug_launch(root, "Reaper", source)
            self.assertEqual(config["program"], str(source.resolve()))
            self.assertEqual(config["cwd"], str(root.resolve()))
            self.assertEqual(config["args"][1], str(root.resolve()))

    def test_manifest_configured_lsp_and_dap_argv_are_resolved(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".vhs-ide.json").write_text(json.dumps({
                "schema": "vhs.polyglot-workspace.v1",
                "languageServers": {"Python": ["python-lsp", "--stdio"]},
                "debugAdapters": {"Python": ["python-dap", "--port", "0"]},
            }), encoding="utf-8")
            lookup = lambda name: f"/tools/{name}" if name in {"python-lsp", "python-dap"} else None
            self.assertEqual(
                resolve_protocol_command(root, "Python", "lsp", lookup=lookup),
                ("/tools/python-lsp", "--stdio"),
            )
            self.assertEqual(
                resolve_protocol_command(root, "Python", "dap", lookup=lookup),
                ("/tools/python-dap", "--port", "0"),
            )

    def test_protocol_command_rejects_shell_string_configuration(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".vhs-ide.json").write_text(json.dumps({
                "schema": "vhs.polyglot-workspace.v1",
                "languageServers": {"Python": "python-lsp --stdio"},
            }), encoding="utf-8")
            with self.assertRaises(EngineError):
                resolve_protocol_command(root, "Python", "lsp", lookup=lambda _name: "/tools/server")


class TaskEngineTests(unittest.TestCase):
    def test_native_python_lint_plan_is_an_argv_array(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "pyproject.toml").write_text("[project]\nname = 'demo'\n", encoding="utf-8")
            plan = TaskEngine.plan(root, "lint", lookup=lambda name: "/tools/ruff" if name == "ruff" else None)
            self.assertEqual(plan, (("/tools/ruff", "check", str(root.resolve())),))

    def test_custom_extended_task_uses_workspace_and_file_placeholders(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "main.rs"
            source.write_text("fn main() {}\n", encoding="utf-8")
            (root / ".vhs-ide.json").write_text(json.dumps({
                "schema": "vhs.polyglot-workspace.v1",
                "commands": {"security": ["scanner", "--root", "{workspace}", "{file}"]},
            }), encoding="utf-8")
            self.assertEqual(
                TaskEngine.plan(root, "security", source),
                (("scanner", "--root", str(root.resolve()), str(source.resolve())),),
            )

    def test_unknown_extra_task_has_no_guessed_command(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            self.assertEqual(TaskEngine.plan(temp, "security"), ())

    def test_clang_tidy_requires_and_targets_a_source_file(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "main.c"
            source.write_text("int main(void) { return 0; }\\n", encoding="utf-8")
            lookup = lambda name: "/tools/clang-tidy" if name == "clang-tidy" else None
            plan = TaskEngine.plan(root, "analyze", source, lookup=lookup)
            self.assertEqual(plan, (("/tools/clang-tidy", str(source.resolve())),))

    def test_python_benchmark_builds_a_complete_argv_plan(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "bench.py"
            source.write_text("value = sum(range(10))\\n", encoding="utf-8")
            lookup = lambda name: "/tools/pyperf" if name == "pyperf" else None
            plan = TaskEngine.plan(root, "benchmark", source, lookup=lookup)
            self.assertEqual(plan[0][0], "/tools/pyperf")
            self.assertIn("timeit", plan[0])
            self.assertIn(f"runpy.run_path({str(source.resolve())!r})", plan[0])



class FleetPlanningTests(unittest.TestCase):
    def test_plan_fleet_returns_native_argv_for_each_local_checkout(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            workspace = Path(temp)
            for name in ("Reaper", "SAM"):
                project = workspace / name
                (project / ".git").mkdir(parents=True)
                (project / ".vhs-ide.json").write_text(json.dumps({
                    "schema": "vhs.polyglot-workspace.v1",
                    "commands": {"build": ["builder", "--root", "{workspace}"]},
                }), encoding="utf-8")
            planned, skipped = TaskEngine.plan_fleet(
                workspace,
                (("Reaper", "Reaper"), ("SAM", "SAM"), ("Kungen", "Kungen")),
                "build",
                lookup=lambda _name: None,
            )
            self.assertEqual([entry[0] for entry in planned], ["Reaper", "SAM"])
            self.assertEqual(planned[0][2][0][0], "builder")
            self.assertEqual(planned[0][2][0][-1], str((workspace / "Reaper").resolve()))
            self.assertEqual(skipped, [("Kungen", "not cloned")])

    def test_plan_fleet_rejects_checkout_symlinks_leaving_workspace(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            parent = Path(temp)
            workspace = parent / "workspace"
            outside = parent / "outside"
            workspace.mkdir()
            (outside / ".git").mkdir(parents=True)
            try:
                (workspace / "Escape").symlink_to(outside, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("symlink creation is unavailable on this host")
            planned, skipped = TaskEngine.plan_fleet(
                workspace, (("Escape", "Escape"),), "build",
            )
            self.assertEqual(planned, [])
            self.assertEqual(skipped, [("Escape", "checkout path escapes selected workspace")])


class DiagnosticsTests(unittest.TestCase):
    def test_normalizes_native_compiler_diagnostics(self) -> None:
        output = "\n".join([
            "src/main.c:12:4: error: expected ';' before return",
            "src/lib.rs:9:2: warning[unused_variables]: unused variable",
        ])
        items = parse_diagnostics(output, root="/workspace", source="build")
        self.assertEqual(len(items), 2)
        self.assertEqual(items[0].severity, "error")
        self.assertEqual(items[0].line, 12)
        self.assertTrue(items[0].path.endswith("src/main.c"))
        self.assertEqual(items[1].severity, "warning")
        self.assertEqual(items[1].line, 9)

    def test_python_traceback_file_line_is_normalized(self) -> None:
        items = parse_diagnostics('  File "src/app.py", line 17, in run', root="/workspace")
        self.assertEqual(len(items), 1)
        self.assertEqual(items[0].line, 17)
        self.assertTrue(items[0].path.endswith("src/app.py"))


class DependencyAndHealthTests(unittest.TestCase):
    def test_reads_local_node_python_and_rust_manifests(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            (root / "package.json").write_text(json.dumps({
                "dependencies": {"typescript": "^5.7.0"},
                "devDependencies": {"vitest": "^2.0.0"},
            }), encoding="utf-8")
            (root / "pyproject.toml").write_text(
                "[project]\nname = 'sample'\ndependencies = ['requests>=2.31', 'pydantic']\n",
                encoding="utf-8",
            )
            (root / "Cargo.toml").write_text(
                "[package]\nname = 'sample'\nversion = '0.1.0'\n[dependencies]\nserde = '1.0'\n",
                encoding="utf-8",
            )
            dependencies = workspace_dependencies(root)
            names = {item.name for item in dependencies}
            self.assertTrue({"typescript", "vitest", "requests", "pydantic", "serde"}.issubset(names))
            self.assertTrue(all(item.manifest for item in dependencies))

    def test_python310_toml_fallback_reads_simple_dependency_arrays(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            (root / "pyproject.toml").write_text(
                "[project]\\nname = 'sample'\\ndependencies = ['requests>=2.31', 'pydantic']\\n",
                encoding="utf-8",
            )
            with patch("reaper.polyglot_engines.tomllib", None):
                dependencies = workspace_dependencies(root)
            self.assertEqual({item.name for item in dependencies}, {"requests", "pydantic"})

    def test_workspace_health_reports_structural_facts(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / ".git").mkdir()
            (root / "README.md").write_text("# Project\n", encoding="utf-8")
            (root / "src").mkdir()
            (root / "src" / "main.py").write_text("# TODO\nprint('ok')\n", encoding="utf-8")
            (root / "tests").mkdir()
            (root / "tests" / "test_main.py").write_text("def test_ok(): pass\n", encoding="utf-8")
            report = workspace_health(root)
            self.assertEqual(report["repositories"], 1)
            self.assertGreaterEqual(report["source_files"], 2)
            self.assertGreaterEqual(report["todo_markers"], 1)
            self.assertEqual(report["readmes"], 1)


class LspTransportTests(unittest.TestCase):
    def test_lsp_initialize_open_completion_hover_and_shutdown(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "main.py"
            source.write_text("value = 42\n", encoding="utf-8")
            session = LspSession([sys.executable, "-u", "-c", FAKE_LSP_SERVER], root, timeout=3.0)
            capabilities = session.start()
            self.assertTrue(capabilities.get("completionProvider"))
            uri = session.open_document(source, source.read_text(encoding="utf-8"), "python")
            second_source = root / "other.py"
            second_source.write_text("answer = 7\\n", encoding="utf-8")
            second_uri = session.open_document(second_source, second_source.read_text(encoding="utf-8"), "python")
            session.change_document(uri, "value = 43\\n", 2)
            deadline = time.monotonic() + 2.0
            while session.diagnostic_revision(uri) == 0 and time.monotonic() < deadline:
                time.sleep(0.01)
            self.assertGreater(session.diagnostic_revision(uri), 0)
            self.assertEqual(session.diagnostics(uri)[0]["code"], "FAKE001")
            session.close_document(second_uri)
            completions = session.completion(uri, 0, 1)
            self.assertEqual(completions[0]["label"], "polyglotCompletion")
            hover = session.hover(uri, 0, 1)
            self.assertIn("fake hover", hover["contents"]["value"])
            symbols = session.document_symbols(uri)
            self.assertEqual(symbols[0]["name"], "main")
            workspace_symbols = session.workspace_symbols("main")
            self.assertEqual(workspace_symbols[0]["name"], "main")
            actions = session.code_actions(
                uri,
                {"start": {"line": 0, "character": 0}, "end": {"line": 0, "character": 5}},
                session.diagnostics(uri),
            )
            self.assertEqual(actions[0]["title"], "Apply safe fix")
            rename = session.rename(uri, 0, 0, "renamed")
            self.assertIn("changes", rename)
            tokens = session.semantic_tokens(uri)
            self.assertEqual(tokens["data"][0], 0)
            session.shutdown()


class DapTransportTests(unittest.TestCase):
    def test_dap_initialize_launch_threads_stack_variables_and_stop(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "main.rpr"
            source.write_text("emit 42\n", encoding="utf-8")
            session = DapSession([sys.executable, "-u", "-c", FAKE_DAP_SERVER], root, timeout=3.0)
            capabilities = session.start()
            self.assertTrue(capabilities.get("supportsTerminateRequest"))
            session.launch(source)
            session.configuration_done()
            threads = session.threads()
            self.assertEqual(threads["threads"][0]["id"], 1)
            stack = session.stack_trace(1)
            self.assertEqual(stack["stackFrames"][0]["line"], 3)
            scopes = session.scopes(100)
            variables = session.variables(scopes["scopes"][0]["variablesReference"])
            self.assertEqual(variables["variables"][0]["value"], "42")
            session.control("next")
            session.disconnect()


if __name__ == "__main__":
    unittest.main()
