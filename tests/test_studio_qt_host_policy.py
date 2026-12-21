from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioQtHostPolicyTests(unittest.TestCase):
    def test_reaper_native_qt_host_policy(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "studio_qt_host_policy.rpr"
        fixture = repository / "tests" / "studio_qt_host_policy_conformance.rpr"
        output: list[str] = []

        program = (
            module.read_text(encoding="utf-8")
            + "\n\n"
            + fixture.read_text(encoding="utf-8")
        )
        Interpreter(output=output.append, max_steps=150_000).run(
            program,
            str(fixture),
        )

        self.assertEqual(output, ["REAPER_STUDIO_QT_HOST_POLICY_V1_OK"])


if __name__ == "__main__":
    unittest.main()
