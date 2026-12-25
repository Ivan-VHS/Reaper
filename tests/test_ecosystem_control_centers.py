from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from tools.compile_web_app import compile_plan
from tools.generate_web_host import generate


ROOT = Path(__file__).resolve().parents[1]
CONTROL_CENTERS = (
    ("applications/duck/control_center.rpr", "duck.control-center", {
        "open_workspaces", "open_application_launcher", "open_file_manager",
        "open_system_settings", "open_system_health",
    }),
    ("applications/kaskad/control_center.rpr", "kaskad.control-center", {
        "open_research_library", "open_matrix_studio", "open_methods_reference",
        "open_research_projects", "run_evidence_validation",
    }),
    ("applications/pytyliki/control_center.rpr", "pytyliki.control-center", {
        "open_diagnostics", "open_system_utilities", "open_native_workbench",
        "run_selftest_suite", "open_release_builder",
    }),
    ("applications/oplague/control_center.rpr", "oplague.control-center", {
        "open_device_inventory", "open_driver_inspection", "open_firmware_records",
        "open_diagnostic_reports", "open_inspection_policy",
    }),
    ("applications/ventusample/control_center.rpr", "ventusample.control-center", {
        "open_sample_generator", "open_cohesive_packs", "open_stem_workspace",
        "open_render_queue", "open_export_manager",
    }),
    ("applications/potreby/control_center.rpr", "potreby.control-center", {
        "open_arcade_arena", "open_fighter_roster", "open_combo_lab",
        "open_stage_select", "open_training_mode",
    }),
    ("applications/sam/control_center.rpr", "sam.control-center", {
        "open_repository_health", "open_merge_queue", "open_ci_diagnostics",
        "open_release_matrix", "open_merge_policy",
    }),
    ("applications/kungen/control_center.rpr", "kungen.control-center", {
        "open_curriculum", "open_technique_library", "open_forms_archive",
        "open_publications", "open_method_crosswalks",
    }),
    ("applications/reaper/control_center.rpr", "reaper.control-center", {
        "open_project_workspaces", "open_language_diagnostics", "open_compiler_toolchain",
        "open_module_packages", "open_reaper_studio",
    }),
)

PRODUCT_APPLICATIONS = (
    ("applications/duck/mora/desktop.rpr", "duck.mora.desktop"),
    ("applications/kaskad/matrix_studio.rpr", "kaskad.matrix.studio"),
)


class EcosystemControlCenterTests(unittest.TestCase):
    def test_every_repository_control_center_compiles_from_reaper(self) -> None:
        for relative_source, application_id, expected_handlers in CONTROL_CENTERS:
            with self.subTest(application=application_id):
                source = ROOT / relative_source
                self.assertTrue(source.is_file(), f"Missing Reaper source: {relative_source}")
                with tempfile.TemporaryDirectory(prefix="reaper-control-center-") as temporary:
                    output_dir = Path(temporary)
                    generate(output_dir)
                    plan_path = compile_plan(source, "compiled_plan", output_dir)
                    plan = json.loads(plan_path.read_text(encoding="utf-8"))

                    self.assertEqual(plan[0], "reaper.web.render-plan.v1")
                    self.assertEqual(plan[1], application_id)
                    instructions = plan[2]
                    opcodes = [instruction[0] for instruction in instructions]
                    self.assertGreaterEqual(opcodes.count("create_node"), 20)
                    self.assertIn("set_style", opcodes)
                    self.assertIn("bind_event", opcodes)
                    self.assertIn("register_route", opcodes)

                    handlers = {
                        instruction[3]
                        for instruction in instructions
                        if instruction[0] == "bind_event"
                    }
                    self.assertEqual(handlers, expected_handlers)

                    manifest = json.loads(
                        (output_dir / "reaper_web_package.v1.json").read_text(encoding="utf-8")
                    )
                    self.assertEqual(manifest["render_plan"]["application_id"], application_id)
                    self.assertEqual(manifest["design_tokens"]["schema"], "ivhs.ui.tokens.v1")

    def test_duck_and_kaskad_product_pilots_still_compile(self) -> None:
        for relative_source, application_id in PRODUCT_APPLICATIONS:
            with self.subTest(application=application_id):
                with tempfile.TemporaryDirectory(prefix="reaper-product-ui-") as temporary:
                    output_dir = Path(temporary)
                    generate(output_dir)
                    plan = json.loads(
                        compile_plan(ROOT / relative_source, "compiled_plan", output_dir)
                        .read_text(encoding="utf-8")
                    )
                    self.assertEqual(plan[0], "reaper.web.render-plan.v1")
                    self.assertEqual(plan[1], application_id)
                    self.assertIn("create_node", [instruction[0] for instruction in plan[2]])


if __name__ == "__main__":
    unittest.main()
