from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class HopeYouRiseGameplayPackTests(unittest.TestCase):
    def test_policy_bundle_matches_treewalk_and_vm(self) -> None:
        root = Path(__file__).resolve().parents[1]
        source_path = root / "tests" / "hope_you_rise_gameplay_rpr_pack.rpr"
        source = source_path.read_text(encoding="utf-8")
        observed = {}
        for engine in ("treewalk", "vm"):
            output = []
            result = Interpreter(output=output.append).run(
                source, "tests/hope_you_rise_gameplay_rpr_pack.rpr", engine=engine
            )
            self.assertIsNone(result)
            observed[engine] = output
        self.assertEqual(observed["treewalk"], ["HOPE_YOU_RISE_GAMEPLAY_RPR_PACK_V1:PASS"])
        self.assertEqual(observed["vm"], observed["treewalk"])


if __name__ == "__main__":
    unittest.main()
