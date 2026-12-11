from __future__ import annotations
import json
import unittest
from kontexa.linguistics import analyze_text, concordance, linguistic_catalog, normalize_text, parse_task_response, tokenize_text, transliterate_text, unicode_profile

class LinguisticsTests(unittest.TestCase):
    def test_unicode_token_offsets(self):
        text="Мова, language!"
        rows=tokenize_text(text)["tokens"]
        self.assertEqual(text[rows[0]["start"]:rows[0]["end"]],"Мова")
        self.assertEqual(rows[1]["kind"],"punctuation")
    def test_scripts_are_not_language_id(self):
        result=analyze_text("Український text 日本語")
        self.assertTrue({"CYRILLIC","LATIN","CJK"} <= {x["script"] for x in result["scripts"]})
        self.assertTrue(any("not language identification" in x for x in result["review_notes"]))
    def test_nfc_normalization(self):
        self.assertEqual(normalize_text("e\u0301")["result"],"é")
    def test_ukrainian_romanization(self):
        self.assertEqual(transliterate_text("Європа, Україна, Київ")["result"],"Yevropa, Ukraina, Kyiv")
    def test_russian_romanization(self):
        self.assertEqual(transliterate_text("Щука и Ёж","russian_gost")["result"],"Shchuka i Yozh")
    def test_reverse_is_lossy(self):
        result=transliterate_text("Shchuka","russian_gost","to_cyrillic")
        self.assertEqual(result["result"],"Щука")
        self.assertTrue(result["lossy"])
    def test_concordance_literal(self):
        self.assertEqual(concordance("a.b axb a.b","a.b")["match_count_returned"],2)
    def test_unicode_profile(self):
        self.assertEqual([x["code_point"] for x in unicode_profile("AБ🙂")["characters"]],["U+0041","U+0411","U+1F642"])
    def test_task_catalog(self):
        catalog=linguistic_catalog()
        ids={x["id"] for x in catalog["tasks"]}
        self.assertTrue({"morphology","syntax","semantics","pragmatics","phonetics","subtitles","dubbing"} <= ids)
        self.assertFalse(catalog["speech_io"]["recognition_available"])
    def test_structured_provider_response(self):
        result=parse_task_response(json.dumps({"result":"Edited","items":[],"notes":[],"warnings":[]}))
        self.assertTrue(result["review_required"])
    def test_provider_json_is_required(self):
        with self.assertRaisesRegex(ValueError,"valid linguistic-task JSON"): parse_task_response("bad")
if __name__=="__main__": unittest.main()
