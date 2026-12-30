from __future__ import annotations

import base64
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from tools.compile_web_app import compile_plan
from tools.generate_web_host import generate


ROOT = Path(__file__).resolve().parents[1]


class WebPackageTests(unittest.TestCase):
    def test_reaper_source_compiles_to_the_browser_plan(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-web-") as temporary:
            output_dir = Path(temporary)
            generate(output_dir)
            plan_path = compile_plan(
                ROOT / "examples" / "web_browser_conformance.rpr",
                "compiled_plan",
                output_dir,
            )

            plan_bytes = plan_path.read_bytes()
            plan = json.loads(plan_bytes.decode("utf-8"))
            self.assertEqual(plan[0], "reaper.web.render-plan.v2")
            self.assertEqual(plan[1], "browser.conformance")

            instructions = plan[2]
            opcodes = [instruction[0] for instruction in instructions]
            self.assertIn("create_node", opcodes)
            self.assertIn("set_property", opcodes)
            self.assertIn("set_style", opcodes)
            self.assertIn("bind_event", opcodes)
            self.assertIn("append_child", opcodes)
            self.assertIn("bind_signal", opcodes)
            self.assertIn("register_route", opcodes)

            handlers = [
                instruction[3]
                for instruction in instructions
                if instruction[0] == "bind_event"
            ]
            self.assertEqual(handlers, ["run_action", "search_changed"])

            actions = plan[6]
            self.assertEqual(
                [action[1] for action in actions],
                ["run_action", "search_changed"],
            )
            self.assertEqual(actions[0][2], [["signal_add", "count", 1]])
            self.assertEqual(actions[1][2], [["signal_from_event", "query", "value"]])


            manifest = json.loads(
                (output_dir / "reaper_web_package.v1.json").read_text(encoding="utf-8")
            )
            self.assertEqual(manifest["render_plan_schema"], "reaper.web.render-plan.v2")
            self.assertEqual(manifest["render_plan"]["schema"], "reaper.web.render-plan.v2")
            self.assertEqual(plan_path.name, "reaper_web_plan.v2.json")
            self.assertEqual(manifest["render_plan"]["application_id"], "browser.conformance")
            self.assertEqual(
                manifest["render_plan"]["sha256"],
                hashlib.sha256(plan_bytes).hexdigest(),
            )
            self.assertFalse(manifest["render_plan"]["native_aot"])
            self.assertIn("host", manifest)
            self.assertIn("bootstrap", manifest)
            self.assertIn("styles", manifest)
            self.assertEqual(manifest["bootstrap"]["path"], "reaper_web_bootstrap.js")
            index = (output_dir / "index.html").read_text(encoding="utf-8")
            self.assertIn('name="reaper-web-plan" content="reaper.web.render-plan.v2"', index)
            bootstrap_bytes = (output_dir / manifest["bootstrap"]["path"]).read_bytes()
            self.assertEqual(manifest["bootstrap"]["sha256"], hashlib.sha256(bootstrap_bytes).hexdigest())

    def test_generated_browser_package_uses_runtime_sources_only(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-web-host-") as temporary:
            output_dir = Path(temporary)
            manifest = generate(output_dir)

            self.assertTrue((output_dir / "index.html").is_file())
            self.assertTrue((output_dir / "reaper_web_host.js").is_file())
            self.assertTrue((output_dir / "reaper_web_bootstrap.js").is_file())
            self.assertTrue((output_dir / "reaper_web_host.css").is_file())
            self.assertEqual(manifest["render_plan_schema"], "reaper.web.render-plan.v1")

            host = (output_dir / "reaper_web_host.js").read_text(encoding="utf-8")
            self.assertIn("createElement", host)
            self.assertIn("textContent", host)
            self.assertNotIn("innerHTML", host)
            self.assertNotIn("eval(", host)

            bootstrap = (output_dir / "reaper_web_bootstrap.js").read_text(encoding="utf-8")
            self.assertIn("reaper.web.render-plan.v1", bootstrap)
            self.assertIn("reaper:action", bootstrap)
            self.assertIn("crypto.subtle.digest", bootstrap)
            self.assertIn("application origin", bootstrap)
            self.assertNotIn("innerHTML", bootstrap)
            self.assertNotIn("eval(", bootstrap)

            index = (output_dir / "index.html").read_text(encoding="utf-8")
            self.assertIn("reaper_web_host.js", index)
            self.assertIn("reaper_web_bootstrap.js", index)
            self.assertIn("reaper_web_host.css", index)
            self.assertIn("Content-Security-Policy", index)
            self.assertIn("script-src 'self'", index)
            self.assertIn("style-src-attr 'unsafe-inline'", index)

            for filename in ("reaper_web_host.js", "reaper_web_bootstrap.js", "reaper_web_host.css"):
                artifact = (output_dir / filename).read_bytes()
                sri = "sha256-" + base64.b64encode(hashlib.sha256(artifact).digest()).decode("ascii")
                self.assertIn('integrity="' + sri + '"', index)


    def test_reaper_studio_workbench_compiles_to_the_generated_package(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-studio-web-") as temporary:
            output_dir = Path(temporary)
            generate(output_dir)
            plan_path = compile_plan(
                ROOT / "studio" / "web" / "reaper_studio.rpr",
                "compiled_plan",
                output_dir,
            )

            plan_bytes = plan_path.read_bytes()
            plan = json.loads(plan_bytes.decode("utf-8"))
            self.assertEqual(plan[0], "reaper.web.render-plan.v1")
            self.assertEqual(plan[1], "reaper.studio.workbench.2027")

            instructions = plan[2]
            node_ids = {
                instruction[1]
                for instruction in instructions
                if instruction[0] == "create_node"
            }
            self.assertTrue({
                "reaper-studio-root",
                "project-explorer",
                "source-editor",
                "type-inspector",
                "output-console",
                "workspace-search",
                "build-button",
                "run-button",
                "save-button",
            }.issubset(node_ids))

            handlers = [
                instruction[3]
                for instruction in instructions
                if instruction[0] == "bind_event"
            ]
            self.assertEqual(
                handlers,
                [
                    "studio_search_changed",
                    "studio_build_requested",
                    "studio_run_requested",
                    "studio_save_requested",
                ],
            )
            bindings = [instruction for instruction in instructions if instruction[0] == "bind_signal"]
            self.assertEqual(bindings, [["bind_signal", "workspace_query", "workspace-search", "value"]])

            manifest = json.loads(
                (output_dir / "reaper_web_package.v1.json").read_text(encoding="utf-8")
            )
            self.assertEqual(manifest["render_plan"]["application_id"], plan[1])
            self.assertEqual(
                manifest["render_plan"]["sha256"],
                hashlib.sha256(plan_bytes).hexdigest(),
            )
            self.assertFalse(manifest["render_plan"]["native_aot"])


if __name__ == "__main__":
    unittest.main()
