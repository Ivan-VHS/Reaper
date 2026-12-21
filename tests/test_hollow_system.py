from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
HOLLOW_DIR = ROOT / "examples" / "concepts" / "hollow"


def run_reaper_file(name: str) -> list[str]:
    output: list[str] = []
    path = HOLLOW_DIR / name
    Interpreter(output=output.append).run(path.read_text(encoding="utf-8"), str(path))
    return output


class HollowSystemTests(unittest.TestCase):
    def test_runtime_boots_scene_and_runs_growth_calculation(self) -> None:
        self.assertEqual(
            run_reaper_file("system.rpr"),
            [
                "Hollow = active",
                "Scene = scene_01 / running",
                "Calculate +++ g(5) = 25",
                "Events = 1",
                "Traces = 1",
            ],
        )

    def test_all_96_pseudocode_patterns_execute(self) -> None:
        self.assertEqual(
            run_reaper_file("variants.rpr"),
            ["Hollow variant patterns = 96"],
        )

    def test_catalogues_have_exact_declared_sizes(self) -> None:
        vocabulary_path = ROOT / "language" / "hollow_vocabulary.v1.json"
        subsystems_path = ROOT / "language" / "hollow_subsystems.v1.json"
        vocabulary = json.loads(vocabulary_path.read_text(encoding="utf-8"))
        subsystems = json.loads(subsystems_path.read_text(encoding="utf-8"))

        aliases = [
            item["alias"]
            for term in vocabulary["terms"]
            for item in term["synonyms"]
        ]
        self.assertEqual(vocabulary["synonym_count"], 128)
        self.assertEqual(len(aliases), 128)
        self.assertEqual(len(set(aliases)), 128)
        self.assertEqual(len(vocabulary["terms"]), 16)
        self.assertEqual(len(subsystems["subsystems"]), 16)

    def test_all_128_synonyms_resolve_through_lexicon_atlas(self) -> None:
        vocabulary_path = ROOT / "language" / "hollow_vocabulary.v1.json"
        vocabulary = json.loads(vocabulary_path.read_text(encoding="utf-8"))
        source_path = HOLLOW_DIR / "system.rpr"
        source = source_path.read_text(encoding="utf-8")
        aliases = [
            (term["id"], item["alias"])
            for term in vocabulary["terms"]
            for item in term["synonyms"]
        ]
        source += "\n" + "\n".join(
            f'emit hollow_resolve_term("{alias}")'
            for _term_id, alias in aliases
        ) + "\n"
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(source_path))
        resolved = output[-len(aliases):]
        self.assertEqual(len(resolved), 128)
        for rendered, (term_id, _alias) in zip(resolved, aliases):
            self.assertIn(term_id, rendered)
            self.assertIn("HOLLOW_TERM_RESOLVED", rendered)

    def test_unknown_term_is_not_guessed(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\n' + 'emit hollow_resolve_term("calculation-ish")' + '\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertIn("HOLLOW_TERM_UNKNOWN", output[-1])

    def test_division_by_zero_returns_a_failure_envelope(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\n' + 'emit hollow_calculate(12, 0, "divide")' + '\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertIn("HOLLOW_CALC_DIV_ZERO", output[-1])
        self.assertIn("CalcCore", output[-1])

    def test_event_queue_rejects_append_at_capacity(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\n' + 'make event_probe := hollow_event_create("overflow", "scene_01", "scene.enter", "payload")' + '\n'
        source += 'emit hollow_event_append([["occupied"]], event_probe, 1)' + '\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertIn("HOLLOW_EVENT_LIMIT", output[-1])
        self.assertIn("ResourceGovernor", output[-1])

    def test_state_machine_rejects_skipped_phase(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\n' + 'emit hollow_state_advance(["zero", 0, "baseline"], "active")' + '\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertIn("HOLLOW_STATE_TRANSITION_DENIED", output[-1])

    def test_invalid_concept_is_a_structured_failure(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\nemit hollow_concept_create("", "dust", "zero", 0)\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertEqual(
            output[-1],
            "[false, error, HOLLOW_BAD_CONCEPT_ID, concept id must be non-empty text, ConceptForge]",
        )

    def test_disallowed_scene_transition_is_rejected(self) -> None:
        path = HOLLOW_DIR / "system.rpr"
        source = path.read_text(encoding="utf-8")
        source += '\nemit hollow_scene_transition(["scene_01", "dormant", "origin", 0], "closed")\n'
        output: list[str] = []
        Interpreter(output=output.append).run(source, str(path))
        self.assertIn("HOLLOW_TRANSITION_DENIED", output[-1])


if __name__ == "__main__":
    unittest.main()
