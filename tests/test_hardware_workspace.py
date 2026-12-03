from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class HardwareWorkspaceContractTests(unittest.TestCase):
    def test_reaper_native_contract_suite(self) -> None:
        root = Path(__file__).resolve().parents[1]
        module = (root / "selfhost" / "hardware_workspace.rpr").read_text(encoding="utf-8")
        fixtures = (root / "tests" / "hardware_workspace_conformance.rpr").read_text(encoding="utf-8")
        output: list[str] = []
        program = module + "\n\n" + fixtures
        Interpreter(output=output.append, max_steps=250_000).run(
            program,
            "hardware_workspace_conformance.rpr",
        )
        self.assertEqual(output, ["REAPER_HARDWARE_WORKSPACE_V1_OK"])


if __name__ == "__main__":
    unittest.main()
