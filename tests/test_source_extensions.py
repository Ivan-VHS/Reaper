from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.source_extensions import (
    EssenceRule, SourceExtensionError, assign_two_letter_by_essence,
    build_merged_rpr_name, compose_extension_codes, get_composition_extension,
    get_extension_pairs, get_two_letter_ext, infer_two_letter_by_essence,
    merge_reaper_sources, sum_two_exts_into_four, tag_reaper_source_file,
)


class SourceExtensionTests(unittest.TestCase):
    def test_names_and_ordered_pair_composition(self) -> None:
        self.assertEqual(get_two_letter_ext("a.NE.rpr"), "ne")
        self.assertIsNone(get_two_letter_ext("code.neka.rpr"))
        self.assertEqual(get_composition_extension("code.NEKA.RPR"), "neka")
        self.assertEqual(get_extension_pairs("code.nekacp.rpr"), ("ne", "ka", "cp"))
        self.assertIsNone(get_composition_extension("code.abc.rpr"))
        self.assertEqual(sum_two_exts_into_four("NE", "ka"), "neka")
        self.assertEqual(build_merged_rpr_name("code", "ne", "ka"), "code.neka.rpr")
        self.assertEqual(compose_extension_codes("neka", "CP"), "nekacp")
        for pair in ("n", "a3", "abc", "éa"):
            with self.subTest(pair=pair), self.assertRaises(SourceExtensionError):
                assign_two_letter_by_essence(pair)

    def test_role_chain_length_and_source_size_bounds(self) -> None:
        from reaper.source_extensions import compose_extension_codes

        maximum = "ne" * 32
        self.assertEqual(get_composition_extension(f"code.{maximum}.rpr"), maximum)
        self.assertIsNone(get_composition_extension(f"code.{maximum}ne.rpr"))
        with self.assertRaisesRegex(SourceExtensionError, "exceeds 64"):
            compose_extension_codes(maximum, "ne")

        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "bounded.rpr"
            source.write_text("# reaper-role: ne\nemit 1\n", encoding="utf-8")
            with self.assertRaisesRegex(SourceExtensionError, "exceeds the 1-byte limit"):
                tag_reaper_source_file(source, max_source_bytes=1)
            self.assertTrue(source.exists())

    def test_marker_classifier_and_rules_support_open_code_space(self) -> None:
        self.assertEqual(infer_two_letter_by_essence("# reaper-role: qz\nemit 1"), "qz")
        self.assertEqual(infer_two_letter_by_essence("neural tensor inference"), "ne")
        self.assertEqual(infer_two_letter_by_essence("нехай число := 2"), "ka")
        self.assertEqual(infer_two_letter_by_essence("compiler parser canonical IR"), "cp")
        self.assertEqual(
            infer_two_letter_by_essence("whatever", classifier=lambda _text: "QX"), "qx"
        )
        self.assertEqual(
            infer_two_letter_by_essence("quartz", rules=(EssenceRule("zz", ("quartz",)),)),
            "zz",
        )
        with self.assertRaisesRegex(SourceExtensionError, "ambiguous"):
            infer_two_letter_by_essence("neural inference compiler parser")
        with self.assertRaisesRegex(SourceExtensionError, "unknown"):
            infer_two_letter_by_essence("emit 42")
        with self.assertRaisesRegex(SourceExtensionError, "conflicting"):
            infer_two_letter_by_essence("# reaper-role: ne\n# reaper-role: ka")

    def test_tagging_preserves_content_and_never_overwrites(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "module.rpr"
            contents = "# reaper-role: qz\nemit 42\n"
            source.write_text(contents, encoding="utf-8")
            tagged = tag_reaper_source_file(source)
            self.assertEqual(tagged.name, "module.qz.rpr")
            self.assertEqual(tagged.read_text(encoding="utf-8"), contents)
            self.assertFalse(source.exists())
            collision = Path(directory) / "duplicate.rpr"
            collision.write_text("emit 1\n", encoding="utf-8")
            (Path(directory) / "duplicate.ne.rpr").write_text("emit 2\n", encoding="utf-8")
            with self.assertRaisesRegex(SourceExtensionError, "already exists"):
                tag_reaper_source_file(collision, code="ne")
            self.assertTrue(collision.exists())

    def test_merge_writes_ordered_four_letter_result_without_execution(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            first = Path(directory) / "a.ne.rpr"
            second = Path(directory) / "b.ka.rpr"
            first.write_text("emit 1\n", encoding="utf-8")
            second.write_text("emit 2\n", encoding="utf-8")
            with patch("reaper.source_extensions.parse") as parser:
                artifact = merge_reaper_sources(first, second, base_name="code")
            result = artifact.output_path.read_text(encoding="utf-8")
            self.assertEqual(artifact.output_path.name, "code.neka.rpr")
            self.assertEqual(artifact.extension_code, "neka")
            self.assertLess(result.index("emit 1"), result.index("emit 2"))
            self.assertIn("sha256=", result)
            self.assertEqual(parser.call_count, 3)
            self.assertTrue(first.exists() and second.exists())

    def test_merge_rejects_collision_self_input_and_external_output_dir(self) -> None:
        with tempfile.TemporaryDirectory() as directory, tempfile.TemporaryDirectory() as other:
            first = Path(directory) / "a.ne.rpr"
            second = Path(directory) / "b.ka.rpr"
            first.write_text("emit 1\n", encoding="utf-8")
            second.write_text("emit 2\n", encoding="utf-8")
            with patch("reaper.source_extensions.parse"):
                with self.assertRaisesRegex(SourceExtensionError, "distinct"):
                    merge_reaper_sources(first, first)
                with self.assertRaisesRegex(SourceExtensionError, "output directory"):
                    merge_reaper_sources(first, second, output_dir=other)
                (Path(directory) / "code.neka.rpr").write_text("emit 3\n", encoding="utf-8")
                with self.assertRaisesRegex(SourceExtensionError, "already exists"):
                    merge_reaper_sources(first, second)


if __name__ == "__main__":
    unittest.main()
