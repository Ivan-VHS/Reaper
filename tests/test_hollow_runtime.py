from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter
from reaper.errors import ReaperRuntimeError

ROOT = Path(__file__).resolve().parents[1]
HOLLOW_SOURCE = (ROOT / "stdlib" / "hollow.rpr").read_text(encoding="utf-8")


class HollowRuntimeTests(unittest.TestCase):
    def run_hollow(self, source: str) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(HOLLOW_SOURCE + "\n" + source)
        return output

    def test_absence_is_distinct_from_zero_empty_text_and_empty_list(self) -> None:
        output = self.run_hollow("""
make zero := hollow_present(0, "counter")
make empty_text := hollow_present("", "label")
make empty_list := hollow_present([], "items")
make absent := hollow_vacant("missing", "optional-field")
emit hollow_is_present(zero)
emit hollow_value_or(zero, 99)
emit hollow_is_present(empty_text)
emit hollow_is_present(empty_list)
emit hollow_is_present(absent)
emit hollow_reason(absent)
""")
        self.assertEqual(output, ["true", "0", "true", "true", "false", "missing"])

    def test_vacancy_reason_and_provenance_survive_read(self) -> None:
        output = self.run_hollow("""
make value := hollow_vacant("expired", "cache.entry")
make inspected := hollow_read(value)
make optional := hollow_to_option(value)
emit inspected[0]
emit inspected[1]
emit hollow_origin(value)
emit option_is_none(optional)
""")
        self.assertEqual(output, ["false", "expired", "cache.entry", "true"])

    def test_present_value_round_trips_without_truthiness_coercion(self) -> None:
        output = self.run_hollow("""
make value := hollow_present(false, nothing)
make inspected := hollow_read(value)
make optional := hollow_to_option(value)
emit hollow_valid(value)
emit inspected[0]
emit inspected[1]
emit option_is_some(optional)
emit option_value(optional)
""")
        self.assertEqual(output, ["true", "true", "false", "true", "false"])

    def test_unknown_vacancy_reason_is_rejected(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "Hollow reason is not registered"):
            self.run_hollow('make invalid := hollow_vacant("mystery", nothing)')

    def test_invalid_external_record_is_not_accepted(self) -> None:
        output = self.run_hollow("""
make invalid := {schema: HOLLOW_SCHEMA, state: "vacant", value: 0, reason: "missing", origin: nothing}
emit hollow_valid(invalid)
""")
        self.assertEqual(output, ["false"])


if __name__ == "__main__":
    unittest.main()
