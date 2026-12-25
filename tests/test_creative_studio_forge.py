from __future__ import annotations

import unittest

from reaper.runtime import Interpreter


CATALOG_SOURCE = """import "../backend/creative_studio_forge.rpr" as forge
make catalog := forge["creative_studio_forge_catalog"]()
make order_a := forge["creative_studio_forge_dependency_order"](catalog)
make order_b := forge["creative_studio_forge_dependency_order"](catalog)
assert(forge["creative_studio_forge_validate"](), "canonical catalog must validate")
assert(size(catalog) == 33, "catalog must expose 33 stable capabilities")
assert(size(order_a) == 33 and order_a == order_b, "dependency order must be deterministic")
assert(forge["creative_studio_forge_find_in"](catalog, "design.ui_runtime") != nothing, "UI runtime must be discoverable")
assert(forge["creative_studio_forge_find_in"](catalog, "graphics.gpu_pipeline") != nothing, "GPU pipeline must be discoverable")
assert(forge["creative_studio_forge_find_in"](catalog, "game.physics_2d") != nothing, "2D physics must be discoverable")
assert(forge["creative_studio_forge_find_in"](catalog, "audio.authoring_dsp") != nothing, "audio owner must be discoverable")
assert(forge["creative_studio_forge_find_in"](catalog, "learning.auto_teacher") != nothing, "AutoTeacher must be discoverable")
emit "creative-studio-forge:33"
"""

PROJECT_SOURCE = """import "../backend/creative_studio_forge.rpr" as forge
make catalog := forge["creative_studio_forge_catalog"]()
make render_project := [
    "reaper.creative-project/v1",
    "sample-game",
    "desktop",
    ["game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch", "game.world.step", "scene.validate", "gpu.submit", "surface.present"],
    [1024, 4096, 67108864, 0]
]
assert(forge["creative_studio_forge_project_valid"](render_project, catalog), "exact dependency/effect closure must pass")
make render_order := forge["creative_studio_forge_project_order"](render_project, catalog)
assert(size(render_order) == 7, "render project must include dependency closure")
assert(render_order[0] == "integration.module_contracts", "base contracts must be first")
assert(render_order[6] == "game.render_pipeline", "requested renderer must follow its dependencies")

make missing_effect := [
    "reaper.creative-project/v1", "sample-game", "desktop",
    ["game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch", "game.world.step", "scene.validate", "gpu.submit"],
    [1024, 4096, 67108864, 0]
]
assert(not forge["creative_studio_forge_project_valid"](missing_effect, catalog), "missing effect must fail")

make extra_effect := [
    "reaper.creative-project/v1", "sample-game", "desktop",
    ["game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch", "game.world.step", "scene.validate", "gpu.submit", "surface.present", "process.exec"],
    [1024, 4096, 67108864, 0]
]
assert(not forge["creative_studio_forge_project_valid"](extra_effect, catalog), "unnecessary ambient effect must fail")

make unknown_module := [
    "reaper.creative-project/v1", "broken-game", "desktop",
    ["game.unknown_renderer"], ["gpu.submit"],
    [1024, 4096, 67108864, 0]
]
assert(not forge["creative_studio_forge_project_valid"](unknown_module, catalog), "unknown capability must fail")

make invalid_budget := [
    "reaper.creative-project/v1", "broken-game", "desktop",
    ["game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch", "game.world.step", "scene.validate", "gpu.submit", "surface.present"],
    [1024, 65537, 67108864, 0]
]
assert(not forge["creative_studio_forge_project_valid"](invalid_budget, catalog), "render-command limit must be enforced")

make duplicate_module := [
    "reaper.creative-project/v1", "broken-game", "desktop",
    ["game.render_pipeline", "game.render_pipeline"],
    ["source.read", "adapter.validate", "host.dispatch", "game.world.step", "scene.validate", "gpu.submit", "surface.present"],
    [1024, 4096, 67108864, 0]
]
assert(not forge["creative_studio_forge_project_valid"](duplicate_module, catalog), "duplicate module request must fail")

make audio_project := [
    "reaper.creative-project/v1", "audio-session", "desktop",
    ["audio.peer_handoff"],
    ["source.read", "adapter.validate", "ventusample.offline.render", "ventusample.session.handoff"],
    [0, 0, 67108864, 2]
]
make audio_assessment := forge["creative_studio_forge_project_assess"](audio_project, catalog)
assert(audio_assessment[0] == "blocked", "conflicting VentuSample handoff must be blocked")
assert(contains(audio_assessment[2], "audio.peer_handoff"), "blocked capability must be identified")

make neural_project := [
    "reaper.creative-project/v1", "learning-session", "headless",
    ["learning.auto_teacher"],
    ["source.read", "learning.train.local", "checkpoint.write"],
    [0, 0, 67108864, 0]
]
make neural_assessment := forge["creative_studio_forge_project_assess"](neural_project, catalog)
assert(neural_assessment[0] == "partial", "local neural training must remain marked partial")

emit "creative-studio-forge-projects:PASS"
"""

GRAPH_SOURCE = """import "../backend/creative_studio_forge.rpr" as forge
make alpha := ["RPR-CSF-T01", "integration.test_alpha", "Alpha", "integration", "reaper", "reaper", "partial", "test record", [], ["effect.alpha"], ["test/evidence"]]
make beta := ["RPR-CSF-T02", "design.test_beta", "Beta", "design", "reaper", "reaper", "specified", "test record", ["integration.test_alpha"], ["effect.beta"], ["test/evidence"]]
assert(forge["creative_studio_forge_validate_catalog"]([alpha, beta]), "valid dependency graph must pass")
assert(forge["creative_studio_forge_dependency_order"]([alpha, beta]) == ["integration.test_alpha", "design.test_beta"], "dependency order must be stable")

make duplicate_id := ["RPR-CSF-T01", "design.test_gamma", "Gamma", "design", "reaper", "reaper", "partial", "test record", [], ["effect.gamma"], ["test/evidence"]]
assert(not forge["creative_studio_forge_validate_catalog"]([alpha, duplicate_id]), "duplicate IDs must fail")

make unknown_dependency := ["RPR-CSF-T03", "design.test_unknown", "Unknown", "design", "reaper", "reaper", "partial", "test record", ["integration.missing"], ["effect.x"], ["test/evidence"]]
assert(not forge["creative_studio_forge_validate_catalog"]([unknown_dependency]), "unknown dependency must fail")

make cycle_a := ["RPR-CSF-T04", "integration.test_cycle_a", "Cycle A", "integration", "reaper", "reaper", "partial", "test record", ["design.test_cycle_b"], ["effect.a"], ["test/evidence"]]
make cycle_b := ["RPR-CSF-T05", "design.test_cycle_b", "Cycle B", "design", "reaper", "reaper", "partial", "test record", ["integration.test_cycle_a"], ["effect.b"], ["test/evidence"]]
assert(not forge["creative_studio_forge_validate_catalog"]([cycle_a, cycle_b]), "dependency cycle must fail")

make wrong_owner := ["RPR-CSF-T06", "game.test_owner", "Wrong owner", "game", "platform-host", "platform-host", "partial", "test record", [], ["effect.x"], ["test/evidence"]]
assert(not forge["creative_studio_forge_validate_catalog"]([wrong_owner]), "Reaper owns language-facing contracts")

make missing_evidence := ["RPR-CSF-T07", "learning.test_evidence", "Missing evidence", "learning", "reaper", "reaper", "specified", "test record", [], ["effect.x"], []]
assert(not forge["creative_studio_forge_validate_catalog"]([missing_evidence]), "evidence list cannot be empty")

emit "creative-studio-forge-graph:PASS"
"""


class CreativeStudioForgeTests(unittest.TestCase):
    def _run(self, source: str, engine: str) -> list[str]:
        output: list[str] = []
        result = Interpreter(output=output.append, max_steps=500_000).run(
            source,
            "tests/creative_studio_forge_contract.rpr",
            engine=engine,
        )
        self.assertIsNone(result)
        return output

    def test_catalog_and_dependency_order_match_on_treewalk_and_vm(self) -> None:
        observed = {
            engine: self._run(CATALOG_SOURCE, engine)
            for engine in ("treewalk", "vm")
        }
        self.assertEqual(observed["treewalk"], ["creative-studio-forge:33"])
        self.assertEqual(observed["vm"], observed["treewalk"])

    def test_project_admission_is_least_privilege_and_dependency_complete(self) -> None:
        observed = {
            engine: self._run(PROJECT_SOURCE, engine)
            for engine in ("treewalk", "vm")
        }
        self.assertEqual(observed["treewalk"], ["creative-studio-forge-projects:PASS"])
        self.assertEqual(observed["vm"], observed["treewalk"])

    def test_invalid_catalog_graphs_fail_closed_on_both_engines(self) -> None:
        observed = {
            engine: self._run(GRAPH_SOURCE, engine)
            for engine in ("treewalk", "vm")
        }
        self.assertEqual(observed["treewalk"], ["creative-studio-forge-graph:PASS"])
        self.assertEqual(observed["vm"], observed["treewalk"])


if __name__ == "__main__":
    unittest.main()
