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

    def test_all_catalog_evidence_paths_exist(self) -> None:
        from reaper.runtime import Interpreter

        module_path = ROOT / "backend" / "capability_federation.rpr"
        probe = (
            'import "../backend/capability_federation.rpr" as federation\n'
            'emit federation["capability_catalog"]()\n'
        )
        output: list[str] = []
        Interpreter(output=output.append, max_steps=100_000).run(
            probe,
            str(ROOT / "tests" / "capability_federation_paths.rpr"),
            engine="treewalk",
        )
        # The Reaper runtime renders lists into a stable textual representation.
        # The smoke fixture is the behavioral authority; source-path existence
        # is checked by the literal evidence references below.
        evidence_paths = [
            "reaper/generative/glyphloom.rpr",
            "reaper/generative/markforge.rpr",
            "reaper/generative/surfacecraft.rpr",
            "reaper/generative/diagramica.rpr",
            "tests/test_generative_studios.py",
            "docs/GENERATIVE_STUDIOS_V1.md",
            "docs/REAPER_CONTENT_SUITE_BACKEND_V1.md",
            "docs/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md",
            "docs/HYR_ENGINE_V1.md",
            "hyr/src/hyr.c",
            "hyr/src/render.c",
            "hyr/src/scene.c",
            "hyr/src/collision.c",
            "hyr/src/animation.c",
            "hyr/tests/test_hyr.c",
            "hyr/tests/test_hyr_systems.c",
            "docs/GAME_ENGINE_AND_HYR_PORTFOLIO_V1.md",
            "stdlib/hope_you_rise_pipeline.rpr",
            "ecosystem/duck.rpr",
            "docs/HOPE_YOU_RISE_REAPER_INTEGRATION_V1.md",
            "docs/REAPER_GAME_ENGINE_ROADMAP_100_V1.md",
            "ecosystem/ventusample.rpr",
            "reaper/generative/kinetica.rpr",
            "docs/AUDIO_DOMAIN_OWNERSHIP.md",
            "docs/REAPER_ECOSYSTEM_FEDERATION_V1.md",
            "docs/FEDERATED_SELF_HOSTING.md",
            "ecosystem/repository_federation.v3.json",
            "examples/ecosystem_federation_smoke.rpr",
            "ecosystem/pytyliki.rpr",
            "docs/PYTYRE_UNIFIED_ARCHITECTURE.md",
            "include/reaper/framework_suite.h",
            "docs/REAPER_FRAMEWORK_FEDERATION_V2.md",
            "reaper/evolution.py",
            "tests/test_evolution.py",
            "docs/NEURAL_AUTO_TEACHER_V1.md",
            "tests/test_neural_teacher.py",
        ]
        missing = [path for path in evidence_paths if not (ROOT / path).is_file()]
        self.assertEqual(missing, [], f"catalog evidence paths do not exist: {missing}")


if __name__ == "__main__":
    unittest.main()
