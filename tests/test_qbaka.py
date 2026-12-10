from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.qbaka import QbakaEngine, QbakaError, QbakaProposal, ensure_installed_profiles
from reaper.parser import parse
from reaper.syntax_profiles import get_syntax_profile


class QbakaProfileTests(unittest.TestCase):
    @classmethod
    def _ast_shape(cls, node):
        return (
            node.kind,
            node.value,
            tuple(cls._ast_shape(child) for child in (node.children or [])),
        )

    def _proposal(self, *, profile_id="uk-classic-test", extension=".qbk", **overrides):
        data = {
            "profile_id": profile_id,
            "version": "1.0.0",
            "extensions": [extension],
            "extends": ["ka", "classic"],
            "keyword_aliases": {
                "створити": "make",
                "показати": "emit",
            },
            "description": "Ukrainian and classic syntax composed through Q-baka.",
            "locale": "uk",
            "unicode_identifiers": True,
        }
        data.update(overrides)
        return QbakaProposal.from_mapping(data)

    def test_qbaka_composes_two_profiles_and_uses_the_canonical_runtime(self):
        with tempfile.TemporaryDirectory() as temporary:
            engine = QbakaEngine(Path(temporary) / "registry.v1.json")
            report = engine.validate(self._proposal())
            self.assertTrue(report["valid"], report["errors"])
            self.assertEqual(report["effective_keyword_aliases"]["let"], "make")
            self.assertEqual(report["effective_keyword_aliases"]["нехай"], "make")
            self.assertEqual(report["effective_keyword_aliases"]["показати"], "emit")
            installed = engine.install(self._proposal())
            self.assertTrue(installed["installed"])
            profile = get_syntax_profile("qbaka-uk-classic-test")
            self.assertEqual(profile.grammar_id, "reaper-core-v1")

            source = "створити результат := 40 + 2\nпоказати результат\n"
            composed_ast = parse(source, "program.qbk")
            canonical_ast = parse(
                "make result := 40 + 2\nemit result\n",
                "program.rpr",
            )
            self.assertEqual(self._ast_shape(composed_ast), self._ast_shape(canonical_ast))

    def test_alias_cannot_change_an_inherited_meaning(self):
        proposal = self._proposal(keyword_aliases={"нехай": "emit"})
        report = QbakaEngine("unused-registry.json").validate(proposal)
        self.assertFalse(report["valid"])
        self.assertTrue(any("conflicts with inherited" in item for item in report["errors"]))

    def test_aliases_must_resolve_to_existing_reaper_keywords(self):
        proposal = self._proposal(keyword_aliases={"нове_слово": "invented_statement"})
        report = QbakaEngine("unused-registry.json").validate(proposal)
        self.assertFalse(report["valid"])
        self.assertTrue(any("supported by the current Reaper parser" in item for item in report["errors"]))

    def test_new_alias_cannot_shadow_a_builtin_keyword(self):
        proposal = self._proposal(keyword_aliases={"make": "emit"})
        report = QbakaEngine("unused-registry.json").validate(proposal)
        self.assertFalse(report["valid"])
        self.assertTrue(any("cannot shadow a reserved Reaper spelling" in item for item in report["errors"]))

    def test_existing_extensions_cannot_be_taken_over(self):
        proposal = self._proposal(extensions=[".rpr"])
        report = QbakaEngine("unused-registry.json").validate(proposal)
        self.assertFalse(report["valid"])
        self.assertTrue(any("already assigned" in item for item in report["errors"]))

    def test_validation_does_not_write_or_register_a_profile(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "registry.v1.json"
            proposal = self._proposal(profile_id="uk-validation-only", extension=".qbv")
            report = QbakaEngine(path).validate(proposal)
            self.assertTrue(report["valid"], report["errors"])
            self.assertFalse(path.exists())

    def test_registry_is_data_only_and_can_be_loaded_by_a_fresh_engine(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "registry.v1.json"
            QbakaEngine(path).install(
                self._proposal(profile_id="uk-classic-roundtrip", extension=".qbr")
            )
            stored = json.loads(path.read_text(encoding="utf-8"))
            self.assertEqual(stored["schema"], "reaper.qbaka.registry.v1")
            self.assertNotIn("entrypoint", stored["profiles"][0])
            result = ensure_installed_profiles(path, force=True)
            self.assertIn("qbaka-uk-classic-roundtrip", result["loaded"])
            self.assertEqual(
                get_syntax_profile("qbaka-uk-classic-roundtrip").extensions,
                (".qbr",),
            )

    def test_qbaka_profiles_can_extend_previously_installed_qbaka_profiles(self):
        with tempfile.TemporaryDirectory() as temporary:
            engine = QbakaEngine(Path(temporary) / "registry.v1.json")
            base = QbakaProposal.from_mapping({
                "profile_id": "uk-first-generation",
                "version": "1.0.0",
                "extensions": [".qbg"],
                "extends": ["ka"],
                "keyword_aliases": {"створювати": "make"},
                "locale": "uk",
                "unicode_identifiers": True,
            })
            engine.install(base)

            child = QbakaProposal.from_mapping({
                "profile_id": "uk-second-generation",
                "version": "1.0.0",
                "extensions": [".qbh"],
                "extends": ["qbaka-uk-first-generation", "classic"],
                "keyword_aliases": {"показувати": "emit"},
                "locale": "uk",
                "unicode_identifiers": True,
            })
            report = engine.validate(child)
            self.assertTrue(report["valid"], report["errors"])
            self.assertEqual(report["effective_keyword_aliases"]["створювати"], "make")
            engine.install(child)

            source = "створювати число := 21\nпоказувати число\n"
            composed_ast = parse(source, "program.qbh")
            canonical_ast = parse(
                "make number := 21\nemit number\n",
                "program.rpr",
            )
            self.assertEqual(self._ast_shape(composed_ast), self._ast_shape(canonical_ast))

    def test_malformed_registry_profile_is_reported_and_skipped(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "registry.v1.json"
            path.write_text(json.dumps({
                "schema": "reaper.qbaka.registry.v1",
                "profiles": [{
                    "profile_id": " invalid id ",
                    "version": "not-semver",
                    "extensions": [".qbi"],
                    "extends": [],
                    "keyword_aliases": {},
                    "description": "Malformed profile for loader test.",
                    "locale": "en",
                    "unicode_identifiers": False,
                }],
            }), encoding="utf-8")
            report = ensure_installed_profiles(path, force=True)
            self.assertEqual(report["loaded"], [])
            self.assertTrue(report["errors"])
            self.assertIn("profile_id", report["errors"][0])

    def test_duplicate_profile_ids_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            engine = QbakaEngine(Path(temporary) / "registry.v1.json")
            proposal = self._proposal(profile_id="uk-classic-duplicate", extension=".qbd")
            engine.install(proposal)
            with self.assertRaises(QbakaError):
                engine.install(proposal)


if __name__ == "__main__":
    unittest.main()
