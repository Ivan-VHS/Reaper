from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.module_extensions import (
    ExtensionError,
    analyze_module,
    build_bundle,
    compose_extension,
    execute_bundle,
    parse_extension_filename,
)


class ExtensionNameTests(unittest.TestCase):
    def test_two_and_four_character_suffixes(self) -> None:
        parsed = parse_extension_filename("src/code.neka.rpr")
        self.assertTrue(parsed.is_rpr)
        self.assertEqual(parsed.base_name, "code")
        self.assertEqual(parsed.parts, ("ne", "ka"))
        self.assertEqual(parsed.composite, "neka")
        self.assertTrue(parsed.has_neuro)
        self.assertTrue(parsed.has_cascade)

        self.assertEqual(parse_extension_filename("input.ne.rpr").parts, ("ne",))
        self.assertEqual(parse_extension_filename("ordinary.rpr").parts, ())
        self.assertEqual(parse_extension_filename("custom.zz.rpr").base_name, "custom.zz")
        self.assertEqual(compose_extension("NE", ".ka"), "neka")
        with self.assertRaises(ExtensionError):
            compose_extension("xx", "ka")


class NeuroBundleTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        (self.root / "input_gate.ne.rpr").write_text(
            "# @neuro function=input_gate stage=1 input=Number output=Number\n"
            "export craft input_gate(value) { yield value * 2 }\n",
            encoding="utf-8",
        )
        (self.root / "stabilizer.ne.rpr").write_text(
            "# @neuro function=stabilizer stage=2 input=Number output=Number\n"
            "export craft stabilizer(value) { yield value + 1 }\n",
            encoding="utf-8",
        )
        (self.root / "cascade_links.ka.rpr").write_text(
            "# @link input_gate -> stabilizer\n",
            encoding="utf-8",
        )

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_analyzer_uses_ast_and_directive_metadata(self) -> None:
        report = analyze_module(self.root / "input_gate.ne.rpr")
        self.assertGreaterEqual(report["neuro_score"], 0.60)
        self.assertTrue(report["is_neuro_dominant"])
        self.assertEqual(report["neuro_declarations"][0]["function"], "input_gate")

    def test_neka_build_is_valid_reaper_module_and_executes(self) -> None:
        target = self.root / "code.neka.rpr"
        artifact = build_bundle(target)
        self.assertTrue(target.exists())
        self.assertEqual(artifact.entry_function, "code_neka")
        self.assertEqual([item.name for item in artifact.stages], ["input_gate", "stabilizer"])
        self.assertIn('import "input_gate.ne.rpr" as', artifact.generated_source)
        self.assertEqual(execute_bundle(target, 3), 7)

    def test_neka_rejects_cycle(self) -> None:
        (self.root / "cascade_links.ka.rpr").write_text(
            "# @link input_gate -> stabilizer\n# @link stabilizer -> input_gate\n",
            encoding="utf-8",
        )
        with self.assertRaisesRegex(ExtensionError, "cycle"):
            build_bundle(self.root / "cyclic.neka.rpr", write=False)

    def test_neka_rejects_disconnected_link_graph(self) -> None:
        (self.root / "third.ne.rpr").write_text(
            "# @neuro function=third stage=3 input=Number output=Number\n"
            "export craft third(value) { yield value - 1 }\n",
            encoding="utf-8",
        )
        (self.root / "cascade_links.ka.rpr").write_text(
            "# @link input_gate -> stabilizer\n", encoding="utf-8"
        )
        with self.assertRaisesRegex(ExtensionError, "one connected cascade"):
            build_bundle(self.root / "disconnected.neka.rpr", write=False)

    def test_neka_rejects_adjacent_contract_mismatch(self) -> None:
        (self.root / "stabilizer.ne.rpr").write_text(
            "# @neuro function=stabilizer stage=2 input=Text output=Text\n"
            "export craft stabilizer(value) { yield value }\n",
            encoding="utf-8",
        )
        with self.assertRaisesRegex(ExtensionError, "contract mismatch"):
            build_bundle(self.root / "mismatch.neka.rpr", write=False)

    def test_necp_parallel_sum(self) -> None:
        target = self.root / "joined.necp.rpr"
        artifact = build_bundle(target, write=True)
        self.assertEqual(artifact.mode, "parallel-compose")
        self.assertEqual(execute_bundle(target, 3), 10)

    def test_low_density_tag_is_reported(self) -> None:
        path = self.root / "plain.ne.rpr"
        path.write_text("export craft pass(value) { yield value }\n", encoding="utf-8")
        report = analyze_module(path)
        self.assertFalse(report["is_neuro_dominant"])
        self.assertTrue(report["diagnostics"])


if __name__ == "__main__":
    unittest.main()
