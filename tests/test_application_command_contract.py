from __future__ import annotations

import io
import json
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

from reaper.apps_cli import main as apps_main
from reaper.cli import main as reaper_main


class ApplicationCommandContractTests(unittest.TestCase):
    def invoke(self, callback, argv):
        output = io.BytesIO()
        error = io.StringIO()
        with redirect_stdout(_BinaryStdout(output)), redirect_stderr(error):
            status = callback(argv)
        return status, json.loads(output.getvalue()), error.getvalue()

    def test_list_and_describe_use_the_same_versioned_envelope(self):
        status, listed, _ = self.invoke(apps_main, ["list"])
        self.assertEqual(status, 0)
        self.assertEqual(listed["schema"], "reaper.application-command.v1")
        self.assertTrue(listed["ok"])
        self.assertEqual(listed["command"], "list")
        self.assertEqual(listed["data"]["schema"], "reaper.application-suite.v1")

        status, described, _ = self.invoke(apps_main, ["describe", "telemetry_guard"])
        self.assertEqual(status, 0)
        self.assertEqual(described["schema"], listed["schema"])
        self.assertEqual(described["data"]["id"], "telemetry_guard")

    def test_run_uses_the_same_envelope_and_preserves_domain_result(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "input.json"
            source.write_text(json.dumps({
                "readings": [{"id": "cpu", "temp_c": 20, "voltage_v": 5, "current_a": 2}]
            }), encoding="utf-8")
            status, result, _ = self.invoke(
                apps_main, ["run", "telemetry_guard", "--input", str(source)]
            )
        self.assertEqual(status, 0)
        self.assertEqual(result["schema"], "reaper.application-command.v1")
        self.assertEqual(result["app_id"], "telemetry_guard")
        self.assertEqual(result["data"]["schema"], "reaper.application-result.v1")
        self.assertEqual(result["data"]["result"]["accepted"][0]["power_w"], 10)

    def test_invalid_application_returns_machine_readable_error(self):
        status, result, _ = self.invoke(apps_main, ["describe", "missing-app"])
        self.assertEqual(status, 2)
        self.assertFalse(result["ok"])
        self.assertEqual(result["schema"], "reaper.application-command.v1")
        self.assertEqual(result["error"]["code"], "RPR-A0101")
        self.assertEqual(result["error"]["phase"], "validation")

    def test_top_level_cli_delegates_to_the_same_application_router(self):
        status, result, _ = self.invoke(reaper_main, ["apps", "list"])
        self.assertEqual(status, 0)
        self.assertEqual(result["schema"], "reaper.application-command.v1")
        self.assertEqual(result["command"], "list")

    def test_decode_failure_is_stable_and_does_not_run_handler(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "invalid.json"
            source.write_text('{"readings": [], "readings": []}', encoding="utf-8")
            status, result, _ = self.invoke(
                apps_main, ["run", "telemetry_guard", "--input", str(source)]
            )
        self.assertEqual(status, 2)
        self.assertEqual(result["error"]["code"], "RPR-A0102")
        self.assertEqual(result["error"]["phase"], "decode")


class _BinaryStdout:
    """Minimal stdout adapter so the CLI can keep its binary-safe JSON writer."""

    def __init__(self, target: io.BytesIO) -> None:
        self.buffer = target


if __name__ == "__main__":
    unittest.main()
