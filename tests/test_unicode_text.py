from __future__ import annotations

import unicodedata
import unittest

from reaper import Interpreter


class UnicodeTextTests(unittest.TestCase):
    def capture(self, source: str, **limits: int) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append, **limits).run(source)
        return output

    def test_scalar_iteration_codepoints_and_round_trip(self) -> None:
        source = "Aя漢🙂"
        self.assertEqual(
            self.capture(
                'make value := "Aя漢🙂"\n'
                'emit len(unicode_chars(value))\n'
                'emit unicode_chars(value)[0]\n'
                'emit unicode_chars(value)[1]\n'
                'emit unicode_chars(value)[2]\n'
                'emit unicode_chars(value)[3]\n'
                'emit unicode_codepoints(value)\n'
                'emit unicode_from_codepoints(unicode_codepoints(value))\n'
                'emit utf8_text(utf8_bytes(value))\n'
            ),
            ["4", "A", "я", "漢", "🙂", "[65, 1103, 28450, 128578]", source, source],
        )

    def test_profile_reports_scalar_and_utf8_byte_offsets(self) -> None:
        self.assertEqual(
            self.capture(
                'make profile := unicode_profile("Aя漢")\n'
                'emit profile[0]["utf8_start"]\n'
                'emit profile[0]["utf8_end"]\n'
                'emit profile[1]["utf8_start"]\n'
                'emit profile[1]["utf8_end"]\n'
                'emit profile[2]["utf8_start"]\n'
                'emit profile[2]["utf8_end"]\n'
                'emit profile[1]["hex"]\n'
                'emit profile[1]["category"]\n'
            ),
            ["0", "1", "1", "3", "3", "6", "U+044F", "Ll"],
        )

    def test_explicit_unicode_normalization_and_casefold(self) -> None:
        decomposed = "e\u0301"
        self.assertEqual(
            self.capture(
                'make value := "é"\n'
                'emit unicode_normalize(value)\n'
                'emit unicode_normalize("é", "NFD")\n'
                'emit unicode_is_normalized("é", "NFC")\n'
                'emit unicode_is_normalized(value, "NFC")\n'
                'emit unicode_casefold("Straße")\n'
            ),
            ["é", decomposed, "true", "false", "strasse"],
        )

    def test_unicode_database_version_is_reported(self) -> None:
        self.assertEqual(
            self.capture("emit unicode_data_version()"),
            [unicodedata.unidata_version],
        )

    def test_invalid_scalar_values_are_rejected(self) -> None:
        for source, message in (
            ("emit unicode_from_codepoints([55296])", "surrogate"),
            ("emit unicode_from_codepoints([1114112])", "outside Unicode range"),
            ("emit unicode_from_codepoints([true])", "must be an integer"),
        ):
            with self.subTest(source=source):
                with self.assertRaisesRegex(Exception, message):
                    self.capture(source)

    def test_malformed_utf8_and_invalid_byte_values_are_rejected(self) -> None:
        for source, message in (
            ("emit utf8_text([255])", "invalid UTF-8 sequence"),
            ("emit utf8_text([65, true])", "must be an integer"),
            ("emit utf8_text([256])", "range 0..255"),
        ):
            with self.subTest(source=source):
                with self.assertRaisesRegex(Exception, message):
                    self.capture(source)

    def test_unsupported_normalization_form_is_rejected(self) -> None:
        with self.assertRaisesRegex(Exception, "must be NFC, NFD, NFKC or NFKD"):
            self.capture('emit unicode_normalize("x", "NONE")')

    def test_collection_and_text_limits_apply(self) -> None:
        with self.assertRaisesRegex(Exception, "collection item limit"):
            Interpreter(output=lambda _line: None, max_collection_items=2).run(
                'emit unicode_chars("abc")'
            )
        with self.assertRaisesRegex(Exception, "collection item limit"):
            Interpreter(output=lambda _line: None, max_collection_items=2).run(
                'emit utf8_bytes("Aя")'
            )
        with self.assertRaisesRegex(Exception, "text length limit"):
            Interpreter(output=lambda _line: None, max_text_length=2).run(
                'emit unicode_casefold("ABC")'
            )


if __name__ == "__main__":
    unittest.main()
