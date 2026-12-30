from __future__ import annotations

import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
SMOKE_PATH = ROOT / "examples" / "capability_federation_smoke.rpr"


class CapabilityFederationTests(unittest.TestCase):
    def test_catalog_and_provider_receipts_match_on_both_reference_engines(self) -> None:
        source = SMOKE_PATH.read_text(encoding="utf-8")
        observed: dict[str, list[str]] = {}
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            Interpreter(output=output.append, max_steps=200_000).run(
                source,
                str(SMOKE_PATH),
                engine=engine,
            )
            observed[engine] = output

        self.assertEqual(observed["treewalk"], ["REAPER_CAPABILITY_FEDERATION_V1_OK"])
        self.assertEqual(observed["vm"], observed["treewalk"])

    def test_every_catalog_evidence_path_exists(self) -> None:
        probe = (
            'import "../backend/capability_federation.rpr" as federation\n'
            'make catalog := federation["capability_catalog"]()\n'
            'each row in catalog {\n'
            '    each evidence_path in row[9] {\n'
            '        emit evidence_path\n'
            '    }\n'
            '}\n'
        )
        output: list[str] = []
        Interpreter(output=output.append, max_steps=200_000).run(
            probe,
            str(ROOT / "tests" / "capability_federation_paths.rpr"),
            engine="treewalk",
        )
        missing = [path for path in output if not (ROOT / path).is_file()]
        self.assertEqual(missing, [], f"catalog evidence paths do not exist: {missing}")


if __name__ == "__main__":
    unittest.main()
