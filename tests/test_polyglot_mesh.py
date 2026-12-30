from __future__ import annotations

import asyncio
import json
import sys
import tempfile
import unittest
from pathlib import Path

from reaper.polyglot_mesh import MeshError, RuntimeMesh


class PolyglotMeshTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / ".vhs").mkdir()
        (self.root / "peer" / ".vhs").mkdir(parents=True)
        peer = {
            "schema": "vhs.polyglot-mesh.peer.v1",
            "version": 1,
            "repository": "test/fixture",
            "runtimes": [{
                "id": "python",
                "language": "Python",
                "probe_any": [[sys.executable, "--version"]],
                "max_parallel": 2,
                "tasks": {
                    "echo": {
                        "cwd": ".",
                        "files": {"smoke.py": "print('mesh-ok')\n"},
                        "source_file": "smoke.py",
                        "steps": [["{toolchain}", "{source}"]],
                        "timeout_ms": 2000,
                    },
                    "slow": {
                        "cwd": ".",
                        "argv": [sys.executable, "-c", "import time; time.sleep(2)"],
                        "timeout_ms": 50,
                    },
                },
            }],
        }
        (self.root / "peer" / ".vhs" / "polyglot-mesh.peer.v1.json").write_text(
            json.dumps(peer), encoding="utf-8"
        )
        central = {
            "schema": "vhs.polyglot-mesh.v1",
            "version": 1,
            "service": {
                "host": "127.0.0.1",
                "port": 18765,
                "max_parallel": 2,
                "max_pending": 8,
                "default_timeout_ms": 1000,
                "max_timeout_ms": 5000,
                "max_output_bytes": 1024,
                "probe_interval_seconds": 30,
                "probe_timeout_ms": 1000,
            },
            "peer_manifests": ["peer/.vhs/polyglot-mesh.peer.v1.json"],
        }
        self.manifest = self.root / ".vhs" / "polyglot-mesh.v1.json"
        self.manifest.write_text(json.dumps(central), encoding="utf-8")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def test_probe_and_task_execution(self) -> None:
        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            runtime_id = "fixture/python"
            status = await mesh.probe_runtime(runtime_id)
            self.assertEqual(status["status"], "online")
            self.assertEqual(status["toolchain"], sys.executable)
            result = await mesh.run_task(runtime_id, "echo")
            self.assertEqual(result["status"], "ok")
            self.assertIn("mesh-ok", result["stdout"])
        asyncio.run(run())

    def test_timeout_is_reported_and_child_is_reaped(self) -> None:
        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            await mesh.probe_all()
            result = await mesh.run_task("fixture/python", "slow")
            self.assertEqual(result["status"], "timeout")
        asyncio.run(run())

    def test_run_all_dispatches_online_peers_concurrently(self) -> None:
        peer_path = self.root / "peer" / ".vhs" / "polyglot-mesh.peer.v1.json"
        peer = json.loads(peer_path.read_text(encoding="utf-8"))
        second = json.loads(json.dumps(peer["runtimes"][0]))
        second["id"] = "python-alt"
        peer["runtimes"].append(second)
        peer_path.write_text(json.dumps(peer), encoding="utf-8")

        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            await mesh.probe_all()
            report = await mesh.handle_request({"op": "run_all", "task": "echo"})
            self.assertEqual(report["summary"].get("ok"), 2)
            self.assertEqual(len(report["results"]), 2)
        asyncio.run(run())

    def test_cancelled_task_reaps_and_releases_pending_slot(self) -> None:
        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            await mesh.probe_all()
            task = asyncio.create_task(mesh.run_task("fixture/python", "slow"))
            await asyncio.sleep(0.05)
            task.cancel()
            with self.assertRaises(asyncio.CancelledError):
                await task
            self.assertEqual(mesh._pending, 0)
        asyncio.run(run())

    def test_run_all_reports_offline_runtimes_without_launching_them(self) -> None:
        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            state = mesh.states["fixture/python"]
            state.status = "offline"
            state.diagnostic = "python is not installed"
            report = await mesh.handle_request({"op": "run_all", "task": "echo"})
            self.assertEqual(report["summary"], {"offline": 1})
            self.assertEqual(report["results"][0]["status"], "offline")
            self.assertEqual(report["results"][0]["diagnostic"], "python is not installed")
        asyncio.run(run())

    def test_task_manifest_uses_selected_toolchain_placeholder(self) -> None:
        mesh = RuntimeMesh.from_manifest(self.manifest)
        task = mesh.states["fixture/python"].runtime.tasks["echo"]
        self.assertEqual(task.steps[0][0], "{toolchain}")

    def test_invalid_service_limits_are_rejected(self) -> None:
        central = json.loads(self.manifest.read_text(encoding="utf-8"))
        central["service"]["probe_interval_seconds"] = 0
        self.manifest.write_text(json.dumps(central), encoding="utf-8")
        with self.assertRaises(MeshError):
            RuntimeMesh.from_manifest(self.manifest)

    def test_non_loopback_bind_is_rejected(self) -> None:
        central = json.loads(self.manifest.read_text(encoding="utf-8"))
        central["service"]["host"] = "0.0.0.0"
        self.manifest.write_text(json.dumps(central), encoding="utf-8")
        with self.assertRaises(MeshError):
            RuntimeMesh.from_manifest(self.manifest)

    def test_task_path_escape_is_rejected(self) -> None:
        peer_path = self.root / "peer" / ".vhs" / "polyglot-mesh.peer.v1.json"
        peer = json.loads(peer_path.read_text(encoding="utf-8"))
        peer["runtimes"][0]["tasks"]["escape"] = {
            "cwd": "../../outside",
            "argv": [sys.executable, "--version"],
        }
        peer_path.write_text(json.dumps(peer), encoding="utf-8")
        with self.assertRaises(MeshError):
            RuntimeMesh.from_manifest(self.manifest)

    def test_jsonl_control_server_health(self) -> None:
        async def run() -> None:
            mesh = RuntimeMesh.from_manifest(self.manifest)
            server = await asyncio.start_server(
                mesh._handle_connection, "127.0.0.1", 0,
                limit=65_537,
            )
            port = server.sockets[0].getsockname()[1]
            try:
                reader, writer = await asyncio.open_connection("127.0.0.1", port)
                writer.write(b'{"op":"health"}\n')
                await writer.drain()
                response = json.loads(await reader.readline())
                self.assertTrue(response["ok"])
                self.assertEqual(response["service"], "vhs-polyglot-mesh")
                writer.close()
                await writer.wait_closed()
            finally:
                server.close()
                await server.wait_closed()
        asyncio.run(run())


if __name__ == "__main__":
    unittest.main()
