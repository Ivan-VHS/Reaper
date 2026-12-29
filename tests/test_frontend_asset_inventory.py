from __future__ import annotations

from pathlib import Path
import unittest

from reaper.runtime import Interpreter


ROOT = Path(__file__).resolve().parents[1]


class FrontendAssetInventoryTests(unittest.TestCase):
    def test_reaper_inventory_contract_executes(self) -> None:
        source_path = ROOT / "tests" / "frontend_asset_inventory.rpr"
        output: list[str] = []
        interpreter = Interpreter(output=output.append)

        interpreter.run(
            source_path.read_text(encoding="utf-8"),
            filename=str(source_path),
            engine="treewalk",
        )

        self.assertEqual(output, ["REAPER_FRONTEND_ASSET_INVENTORY_V1:PASS"])


if __name__ == "__main__":
    unittest.main()
