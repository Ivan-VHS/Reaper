from __future__ import annotations

from pathlib import Path
import unittest

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
SMOKE_SOURCE = ROOT / "examples" / "runtime_evolution_policy_smoke.rpr"


class RuntimeEvolutionPolicyTests(unittest.TestCase):
    def test_policy_modules_through_reference_runtime(self) -> None:
        output: list[str] = []
        source = SMOKE_SOURCE.read_text(encoding="utf-8")

        Interpreter(output=output.append).run(
            source,
            filename=str(SMOKE_SOURCE),
        )

        self.assertEqual(output, ["Runtime evolution policy checks passed"])


if __name__ == "__main__":
    unittest.main()
