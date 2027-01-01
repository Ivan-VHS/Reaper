from __future__ import annotations
import json
import tempfile
import unittest
import zipfile
from pathlib import Path

from reaper import Interpreter
from reaper.markdown_corpus import (
    CorpusError, CorpusIntegrityError, build_corpus_bundle, verify_corpus_bundle,
)


class MarkdownCorpusTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.source = self.root / "source"
        self.source.mkdir()
        self.output = self.root / "bundle"

    def tearDown(self) -> None:
        self.temp.cleanup()

    def write_sources(self) -> dict[str, bytes]:
        files = {
            "README.md": "Latin A, Cyrillic А, decomposed e\u0308, emoji 😀.\r\n".encode("utf-8"),
            "nested/notes.MDX": "Latin A and a; Cyrillic Ё and е\u0308.\n".encode("utf-8"),
        }
        for name, raw in files.items():
            path = self.source / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
        return files

    def test_preserves_source_bytes_and_unicode_scalars(self) -> None:
        files = self.write_sources()
        report = build_corpus_bundle(self.source, self.output, expected_documents=2)
        self.assertEqual(report["document_count"], 2)
        with zipfile.ZipFile(self.output / "markdown_documents.zip") as archive:
            for name, raw in files.items():
                self.assertEqual(archive.read(f"documents/{name}"), raw)
            manifest = json.loads(archive.read("manifest.json"))
        rows = {row["character"]: row for row in manifest["letters"]}
        self.assertEqual(rows["A"]["occurrences"], 2)
        self.assertEqual(rows["A"]["documents"], 2)
        self.assertEqual(rows["А"]["occurrences"], 1)
        self.assertIn("\u0308", rows)
        self.assertIn("Ё", rows)

    def test_generated_module_runs_in_reaper(self) -> None:
        self.write_sources()
        build_corpus_bundle(self.source, self.output, expected_documents=2)
        program = "\n".join([
            'import "markdown_corpus.rpr" as corpus',
            'emit corpus["document_count"]()',
            'emit corpus["letter_frequency"]("A")',
            'emit corpus["letter_document_frequency"]("A")',
            'emit corpus["letter_frequency"]("😀")',
        ])
        main = self.output / "main.rpr"
        main.write_text(program, encoding="utf-8")
        output: list[str] = []
        Interpreter(output=output.append).run(program, str(main))
        self.assertEqual(output, ["2", "2", "2", "0"])

    def test_verifier_recomputes_index(self) -> None:
        self.write_sources()
        build_corpus_bundle(self.source, self.output, expected_documents=2)
        self.assertTrue(verify_corpus_bundle(self.output, expected_documents=2)["verified"])

    def test_wrong_count_writes_nothing(self) -> None:
        (self.source / "one.md").write_text("one", encoding="utf-8")
        with self.assertRaisesRegex(CorpusError, "expected exactly 2"):
            build_corpus_bundle(self.source, self.output, expected_documents=2)
        self.assertFalse(self.output.exists())

    def test_invalid_utf8_is_rejected(self) -> None:
        (self.source / "broken.md").write_bytes(b"bad\xffutf8")
        with self.assertRaisesRegex(CorpusError, "invalid UTF-8"):
            build_corpus_bundle(self.source, self.output, expected_documents=1)
        self.assertFalse(self.output.exists())

    def test_modified_module_is_detected(self) -> None:
        self.write_sources()
        build_corpus_bundle(self.source, self.output, expected_documents=2)
        path = self.output / "markdown_corpus.rpr"
        path.write_text(path.read_text(encoding="utf-8") + "# altered\n", encoding="utf-8")
        with self.assertRaisesRegex(CorpusIntegrityError, "does not match"):
            verify_corpus_bundle(self.output, expected_documents=2)


if __name__ == "__main__":
    unittest.main()
