from __future__ import annotations

from pathlib import Path
import unittest

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
SMOKE_SOURCE = ROOT / "tests" / "openai_plugin_fabric_smoke.rpr"


class OpenAIPluginFabricTests(unittest.TestCase):
    def test_catalog_routing_and_safety_policy_in_reference_runtime(self) -> None:
        output: list[str] = []
        source = SMOKE_SOURCE.read_text(encoding="utf-8")

        Interpreter(output=output.append).run(
            source,
            filename=str(SMOKE_SOURCE),
        )

        self.assertEqual(output, ["OPENAI_PLUGIN_CAPABILITY_FABRIC_V1:PASS"])


if __name__ == "__main__":
    unittest.main()
