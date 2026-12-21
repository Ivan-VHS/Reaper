from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class StudioQtBridgeContractTests(unittest.TestCase):
    def test_reaper_native_qt_bridge_contract(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "frameworks" / "studio_qt_bridge_contract.rpr"
        fixture = repository / "tests" / "studio_qt_bridge_contract_conformance.rpr"
        output: list[str] = []

        program = (
            module.read_text(encoding="utf-8")
            + "\n\n"
            + fixture.read_text(encoding="utf-8")
        )
        Interpreter(output=output.append, max_steps=100_000).run(
            program,
            str(fixture),
        )

        self.assertEqual(output, ["REAPER_STUDIO_QT_BRIDGE_V1_OK"])


if __name__ == "__main__":
    unittest.main()
