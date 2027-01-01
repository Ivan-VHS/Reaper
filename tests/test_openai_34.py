from __future__ import annotations

from pathlib import Path
import unittest

from reaper import Interpreter

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "integrations" / "openai-34" / "tests" / "conformance.rpr"


class UTKAOpenAI34RegistryTests(unittest.TestCase):
    def test_registry_conformance_in_reference_runtime(self) -> None:
        output: list[str] = []
        Interpreter(output=output.append).run(
            FIXTURE.read_text(encoding="utf-8"),
            filename=str(FIXTURE),
        )
        self.assertEqual(output, ["UTKA_OPENAI_34_REGISTRY_V1:PASS"])


if __name__ == "__main__":
    unittest.main()
