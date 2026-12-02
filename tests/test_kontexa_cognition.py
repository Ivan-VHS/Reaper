from __future__ import annotations

import json
import unittest

from kontexa.cognition import (
    analyze_cognition,
    normalize_editorial_decisions,
    parse_counterfactual_branches,
)
from kontexa.engine import translate_document
from kontexa.cognition import _mask


class CognitionAnalysisTests(unittest.TestCase):
    def test_masking_compiles_patterns_and_preserves_newlines(self):
        source = (
            "# Opening\n\nReadable prose.\n\n"
            "~~~python\n"
            "cold water secret_symbol = 'not prose'\n"
            "~~~\n\n"
            "Closing prose."
        )
        masked = _mask(source)
        self.assertEqual(masked.count("\n"), source.count("\n"))
        self.assertNotIn("cold water secret_symbol", masked)
        self.assertIn("Readable prose.", masked)
        self.assertIn("Closing prose.", masked)

    def test_counterpoint_timeline_tracks_recurring_motif_between_sections(self):
        source = (
            "# Opening\n\nCold water held the room still.\n\n"
            "# Final choice\n\nThe cold water sealed the irreversible decision."
        )
        profile = analyze_cognition(source)
        motif = next(item for item in profile["meaning_timeline"]["motifs"] if item["motif"] == "cold water")
        self.assertEqual(motif["section_count"], 2)
        self.assertEqual(motif["confidence"], "structural_signal_not_semantic_proof")
        self.assertEqual(len(profile["meaning_timeline"]["vector_trail"]), 1)

    def test_score_layer_declares_its_heuristic_limit(self):
        profile = analyze_cognition("A soft line, a slower sound.\nA softer line, a lower tone.")
        score = profile["score_layer"]
        self.assertGreater(score["syllables_estimate"], 0)
        self.assertEqual(score["confidence"], "approximate_reading_rhythm_not_phonetic_scansion")
        self.assertIn("language-dependent", score["method"])

    def test_tension_map_exposes_polysemy_and_figurative_signals(self):
        profile = analyze_cognition("The bank was quiet.\n\nIt was like a locked room.")
        kinds = {item["kind"] for item in profile["tension_map"]}
        self.assertIn("polysemy", kinds)
        self.assertIn("figurative_signal", kinds)

    def test_sync_anchor_changes_when_content_changes_without_length_change(self):
        first = "# Chapter\n\nThe cold river waits."
        second = "# Chapter\n\nThe warm river waits."
        self.assertEqual(len(first), len(second))
        self.assertNotEqual(analyze_cognition(first)["sync_anchor"], analyze_cognition(second)["sync_anchor"])

    def test_document_limit_is_enforced(self):
        with self.assertRaises(ValueError):
            analyze_cognition("x" * 60001)

    def test_editorial_decisions_are_approved_and_deduplicated(self):
        row = {
            "scope": "motif",
            "source_anchor": "cold water",
            "target_anchor": "холодная вода",
            "rule": "Preserve the recurring image across the document.",
            "approved": True,
        }
        self.assertEqual(len(normalize_editorial_decisions([row, row])), 1)
        with self.assertRaises(ValueError):
            normalize_editorial_decisions([{**row, "approved": False}])
        with self.assertRaises(ValueError):
            normalize_editorial_decisions([{key: value for key, value in row.items() if key != "approved"}])

    def test_counterfactual_schema_requires_exactly_four_distinct_strategies(self):
        rows = [
            {"strategy": strategy, "text": strategy, "meaning_gain": "gain",
             "meaning_loss": "loss", "adjacent_effect": "effect"}
            for strategy in ("literal", "idiomatic", "subtext", "terminological")
        ]
        parsed = parse_counterfactual_branches(json.dumps({"branches": rows}))
        self.assertEqual([item["strategy"] for item in parsed],
                         ["literal", "idiomatic", "subtext", "terminological"])
        with self.assertRaises(ValueError):
            parse_counterfactual_branches(json.dumps({"branches": rows[:2]}))


class _CaptureProvider:
    model = "test-model"
    endpoint = "http://127.0.0.1/test"

    def __init__(self):
        self.calls = []
    def translate(self, messages):
        self.calls.append(messages)
        content = messages[1]["content"]
        start = content.find("<KONTEXA_SOURCE_SEGMENT>\n")
        end = content.find("\n</KONTEXA_SOURCE_SEGMENT>", start)
        self.assert_valid_payload = start >= 0 and end >= 0
        if not self.assert_valid_payload:
            raise AssertionError("Source segment delimiters missing")
        return content[start + len("<KONTEXA_SOURCE_SEGMENT>\n"):end]


class _Cache:
    def __init__(self):
        self.data = {}
    def get(self, key):
        return self.data.get(key)
    def set(self, key, value):
        self.data[key] = value


class ResonanceContractTests(unittest.TestCase):
    def test_approved_editorial_decisions_enter_translation_context(self):
        provider = _CaptureProvider()
        decision = {
            "scope": "motif", "source_anchor": "cold water",
            "target_anchor": "холодна вода",
            "rule": "Keep the image linked across chapters.",
            "approved": True,
        }
        translated, report = translate_document(
            "# Opening\n\nCold water waits.", provider=provider,
            source_lang="English", target_lang="Ukrainian",
            editorial_decisions=[decision],
        )
        self.assertIn("cold water", provider.calls[0][1]["content"])
        self.assertIn("Keep the image linked", provider.calls[0][1]["content"])
        self.assertEqual(report.status, "complete")
        self.assertTrue(translated)

    def test_local_edit_keeps_unaffected_early_segment_cache_entries(self):
        provider = _CaptureProvider()
        cache = _Cache()
        block = "The cold water holds a quiet memory. " * 70
        source = "# Opening\n\n" + block + "\n\n# Middle\n\n" + block + "\n\n# Ending\n\n" + block + "."
        translate_document(source, provider=provider, source_lang="English", target_lang="Ukrainian", cache=cache, chunk_chars=800)
        calls_before = len(provider.calls)
        revised = source[:-1] + "!"
        _, report = translate_document(revised, provider=provider, source_lang="English", target_lang="Ukrainian", cache=cache, chunk_chars=800)
        self.assertGreater(report.cache_hits, 0)
        self.assertLess(len(provider.calls) - calls_before, report.chunk_count)

    def test_editorial_change_invalidates_cached_translation(self):
        provider = _CaptureProvider()
        cache = _Cache()
        source = "# One\n\nCold water waits."
        translate_document(source, provider=provider, source_lang="English",
                           target_lang="Ukrainian", cache=cache)
        before = len(provider.calls)
        translate_document(source, provider=provider, source_lang="English",
                           target_lang="Ukrainian", cache=cache,
                           editorial_decisions=[{
                               "scope": "voice", "source_anchor": "document voice",
                               "target_anchor": "", "rule": "Keep the prose restrained.",
                               "approved": True,
                           }])
        self.assertGreater(len(provider.calls), before)


if __name__ == "__main__":
    unittest.main()