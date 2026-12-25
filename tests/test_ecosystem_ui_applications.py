from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from tools.compile_web_app import compile_plan
from tools.generate_web_host import generate


ROOT = Path(__file__).resolve().parents[1]
APPLICATIONS = (
    ("applications/duck/mora/desktop.rpr", "duck.mora.desktop", {
        "open_launcher", "search_changed", "open_settings", "open_files",
        "switch_workspace", "open_reaper_studio", "open_kaskad",
        "open_notifications",
    }),
    ("applications/kaskad/matrix_studio.rpr", "kaskad.matrix.studio", {
        "solve_matrix", "export_matrix_result", "open_project",
        "create_matrix", "expression_changed", "matrix_name_changed",
        "open_method_reference",
    }),
)


class EcosystemUiApplicationTests(unittest.TestCase):
    def test_product_frontends_compile_from_reaper_source(self) -> None:
        for relative_source, application_id, expected_handlers in APPLICATIONS:
            with self.subTest(application=application_id):
                source = ROOT / relative_source
                self.assertTrue(source.is_file(), f"Missing Reaper application source: {relative_source}")
                with tempfile.TemporaryDirectory(prefix="reaper-product-ui-") as temporary:
                    output_dir = Path(temporary)
                    generate(output_dir)
                    plan_path = compile_plan(source, "compiled_plan", output_dir)
                    plan = json.loads(plan_path.read_text(encoding="utf-8"))

                    self.assertEqual(plan[0], "reaper.web.render-plan.v1")
                    self.assertEqual(plan[1], application_id)
                    instructions = plan[2]
                    opcodes = [item[0] for item in instructions]
                    self.assertIn("create_node", opcodes)
                    self.assertIn("set_property", opcodes)
                    self.assertIn("set_style", opcodes)
                    self.assertIn("bind_event", opcodes)
                    self.assertIn("bind_signal", opcodes)
                    self.assertIn("register_route", opcodes)
                    self.assertGreaterEqual(opcodes.count("create_node"), 20)

                    handlers = {
                        item[3] for item in instructions
                        if item[0] == "bind_event"
                    }
                    self.assertTrue(expected_handlers.issubset(handlers))

                    manifest = json.loads(
                        (output_dir / "reaper_web_package.v1.json").read_text(encoding="utf-8")
                    )
                    self.assertEqual(manifest["render_plan"]["application_id"], application_id)
                    self.assertEqual(manifest["application_source"], "Reaper .rpr")
                    self.assertEqual(manifest["design_tokens"]["schema"], "ivhs.ui.tokens.v1")


if __name__ == "__main__":
    unittest.main()
