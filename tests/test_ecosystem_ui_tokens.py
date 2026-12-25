from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


class EcosystemUiTokenTests(unittest.TestCase):
    def test_visual_token_contract_conformance(self) -> None:
        repository = Path(__file__).resolve().parents[1]
        module = repository / "stdlib" / "ecosystem_ui_tokens.rpr"
        fixture = repository / "tests" / "ecosystem_ui_tokens_conformance.rpr"
        output: list[str] = []

        program = module.read_text(encoding="utf-8") + "\n\n" + fixture.read_text(encoding="utf-8")
        Interpreter(output=output.append, max_steps=250_000).run(program, str(fixture))

        self.assertEqual(output, ["IVHS_ECOSYSTEM_UI_TOKENS_V1_OK"])


if __name__ == "__main__":
    unittest.main()
