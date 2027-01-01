import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EDITOR = ROOT / "editors" / "vscode"


def load_json(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as handle:
        value = json.load(handle)
    if not isinstance(value, dict):
        raise AssertionError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


class EditorLanguageManifestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.package = load_json(EDITOR / "package.json")
        contributions = cls.package["contributes"]
        cls.languages = {item["id"]: item for item in contributions["languages"]}
        cls.grammars = {item["language"]: item for item in contributions["grammars"]}

    def test_reaper_has_dedicated_id_and_extensions(self) -> None:
        language = self.languages["reaper"]
        self.assertEqual(language["extensions"], [".rpr", ".rpr2"])
        self.assertNotIn(".rpr", self.languages["most"]["extensions"])
        grammar_entry = self.grammars["reaper"]
        self.assertEqual(grammar_entry["scopeName"], "source.reaper")
        grammar = load_json(EDITOR / grammar_entry["path"].removeprefix("./"))
        self.assertEqual(grammar["scopeName"], "source.reaper")
        self.assertEqual(grammar["fileTypes"], ["rpr", "rpr2"])

    def test_most_is_separate_and_uses_reaper_comments(self) -> None:
        self.assertEqual(self.languages["most"]["extensions"], [".most"])
        grammar_entry = self.grammars["most"]
        self.assertEqual(grammar_entry["scopeName"], "source.most")
        grammar = load_json(EDITOR / grammar_entry["path"].removeprefix("./"))
        self.assertEqual(grammar["scopeName"], "source.most")
        self.assertEqual(grammar["fileTypes"], ["most"])
        comments = grammar["repository"]["comments"]["patterns"]
        self.assertTrue(any(item.get("match") == "#[^\\\\n]*$" for item in comments))

    def test_ka_and_genreflow_are_registered(self) -> None:
        self.assertEqual(self.languages["ka"]["extensions"], [".ka"])
        self.assertEqual(self.grammars["ka"]["scopeName"], "source.ka")
        self.assertEqual(self.languages["genreflow"]["extensions"], [".gen"])
        self.assertEqual(self.grammars["genreflow"]["scopeName"], "source.genreflow")


if __name__ == "__main__":
    unittest.main()
