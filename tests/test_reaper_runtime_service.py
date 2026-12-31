from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper.web_runtime import ReaperWebApplication


ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "deploy" / "reaper-runtime" / "app.rpr"


class ReaperAlwaysOnRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = ReaperWebApplication(APP)

    def request(self, method: str, target: str):
        return self.application.dispatch(
            method,
            target,
            headers={"Host": "127.0.0.1"},
            body=b"",
        )

    def test_health_route_returns_machine_readable_contract(self) -> None:
        response = self.request("GET", "/healthz")
        self.assertEqual(response.status, 200)
        payload = json.loads(response.body)
        self.assertEqual(payload["status"], "ok")
        self.assertEqual(payload["service"], "Reaper")
        self.assertEqual(payload["contract"], "reaper.runtime.health.v1")

    def test_status_route_reports_reference_runtime(self) -> None:
        response = self.request("GET", "/api/status")
        self.assertEqual(response.status, 200)
        payload = json.loads(response.body)
        self.assertEqual(payload["status"], "online")
        self.assertEqual(payload["runtime"], "python-reference")
        self.assertEqual(payload["health_path"], "/healthz")

    def test_home_route_renders_reaper_authored_page(self) -> None:
        response = self.request("GET", "/")
        self.assertEqual(response.status, 200)
        self.assertIn(b"Reaper", response.body)
        self.assertIn(b"Always ready", response.body)
        self.assertIn(b"/healthz", response.body)

    def test_health_route_is_read_only(self) -> None:
        response = self.request("POST", "/healthz")
        self.assertEqual(response.status, 405)

    def test_service_policy_restarts_process_and_health_timer_is_periodic(self) -> None:
        service = (
            ROOT / "deploy" / "reaper-runtime" / "systemd" /
            "reaper-runtime.service"
        ).read_text(encoding="utf-8")
        timer = (
            ROOT / "deploy" / "reaper-runtime" / "systemd" /
            "reaper-runtime-healthcheck.timer"
        ).read_text(encoding="utf-8")
        self.assertIn("Restart=always", service)
        self.assertIn("RestartSec=3", service)
        self.assertIn("OnUnitActiveSec=60s", timer)
        self.assertIn("/healthz", (
            ROOT / "deploy" / "reaper-runtime" / "healthcheck.sh"
        ).read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
