from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
MEMENTO_DIR = ROOT / "applications" / "memento"
POLICY_SOURCE = MEMENTO_DIR / "policy.rpr"
POLICY_VECTORS = MEMENTO_DIR / "policy-vectors.v1.json"


def render_expected(value: object) -> str:
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, list):
        return "[" + ", ".join(render_expected(item) for item in value) + "]"
    return str(value)


class MementoPolicyConformanceTests(unittest.TestCase):
    def test_reaper_policy_matches_every_shared_vector(self) -> None:
        vectors = json.loads(POLICY_VECTORS.read_text(encoding="utf-8"))
        output: list[str] = []
        source = POLICY_SOURCE.read_text(encoding="utf-8")
        Interpreter(output=output.append).run(source, str(POLICY_SOURCE))
        expected = [render_expected(case["expected"]) for case in vectors["cases"]]
        self.assertEqual(output, expected)

    def test_policy_and_vectors_are_versioned_together(self) -> None:
        vectors = json.loads(POLICY_VECTORS.read_text(encoding="utf-8"))
        self.assertEqual(vectors["schema"], "memento.policy-vectors/v1")
        self.assertEqual(vectors["record"], [
            "state", "minutes_until_due", "base_priority", "snooze_count",
            "notification_consent", "quiet_hours",
        ])
        self.assertGreaterEqual(len(vectors["cases"]), 14)
        self.assertIn("follow_up_due", POLICY_SOURCE.read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
