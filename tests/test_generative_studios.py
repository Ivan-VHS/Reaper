from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
GENERATOR_ROOT = ROOT / "applications" / "generative"
ENGINE_ROOT = ROOT / "reaper" / "generative"


class GenerativeStudiosTests(unittest.TestCase):
    def test_reaper_native_workbench_executes(self) -> None:
        source_path = GENERATOR_ROOT / "workbench.rpr"
        source = source_path.read_text(encoding="utf-8")
        output: list[str] = []
        Interpreter(output=output.append, max_steps=250_000).run(
            source, str(source_path), engine="treewalk"
        )
        self.assertEqual(output, ["GENERATIVE_STUDIOS_V1_OK"])

    def test_manifest_has_seven_independent_products(self) -> None:
        manifest = json.loads(
            (ENGINE_ROOT / "manifest.v1.json").read_text(encoding="utf-8")
        )
        self.assertEqual(manifest["schema"], "reaper.generative-studios.manifest.v1")
        self.assertEqual(len(manifest["products"]), 7)
        self.assertEqual(
            {item["id"] for item in manifest["products"]},
            {"glyphloom", "markforge", "surfacecraft", "diagramica", "kinetica", "monolith-vision-xl", "hanami-xl"},
        )
        self.assertTrue(all(item["entrypoint"].endswith(".rpr") for item in manifest["products"]))

    def test_source_ideas_have_individual_coverage_records(self) -> None:
        coverage = json.loads(
            (ENGINE_ROOT / "capability-map.v1.json").read_text(encoding="utf-8")
        )
        capabilities = coverage["capabilities"]
        self.assertEqual(len(capabilities), 100)
        self.assertEqual({item["idea_id"] for item in capabilities}, set(range(1, 101)))
        allowed = {"implemented_core", "partial", "adapter_required", "not_implemented"}
        self.assertTrue(all(item["status"] in allowed for item in capabilities))
        self.assertTrue(all(item["studio"] for item in capabilities))

    def test_generators_do_not_claim_host_execution_or_privileged_access(self) -> None:
        for path in ENGINE_ROOT.glob("*.rpr"):
            source = path.read_text(encoding="utf-8")
            self.assertNotIn("ffi_open(", source, path.name)
            self.assertNotIn("system_exec(", source, path.name)
            self.assertNotIn("http_request(", source, path.name)


if __name__ == "__main__":
    unittest.main()
