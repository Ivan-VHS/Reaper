from __future__ import annotations
import unittest
from reaper.diagnostic_catalog import diagnose_exception, diagnostic_definitions, explain_diagnostic
from reaper.errors import FAILURE_KINDS, LexError, ParseError, ExecutionLimitError, ReaperRuntimeError
from reaper.diagnostic_contract import DiagnosticContractError, validate_diagnostic

class DiagnosticCatalogTests(unittest.TestCase):
    def test_registry_codes_are_unique_and_stable(self):
        definitions = diagnostic_definitions()
        codes = [item["code"] for item in definitions]
        self.assertEqual(len(codes), len(set(codes)))
        self.assertTrue(all(code.startswith("RPR-") for code in codes))

    def test_explain_returns_actionable_help(self):
        item = explain_diagnostic("RPR-E0013")
        self.assertIsNotNone(item)
        self.assertIn("delimiter", item["help"])
        self.assertIsNone(explain_diagnostic("RPR-E9999"))

    def test_ukrainian_diagnostic_catalog_and_source_inference(self):
        item = explain_diagnostic("RPR-E0013", "uk")
        self.assertIsNotNone(item)
        self.assertIn("синтаксис", item["title"])
        self.assertIn("Перевірте", item["help"])
        error = LexError("помилка", locale="uk")
        self.assertIn("Перевірте", diagnose_exception(error).help)
        self.assertIn("Перевірте", diagnose_exception(ParseError("failure"), "main.ka").help)
        self.assertEqual(len(diagnostic_definitions("uk")), len(diagnostic_definitions()))

    def test_parse_diagnostic_preserves_source_range(self):
        item = diagnose_exception(ParseError("examples/flow.rpr:7:12: expected a closing brace"), "fallback.rpr")
        payload = item.to_dict()
        self.assertEqual(payload["code"], "RPR-E0013")
        self.assertEqual(payload["file"], "examples/flow.rpr")
        self.assertEqual(payload["range"]["start"], {"line":6,"character":11})
        self.assertEqual(payload["range"]["end"], {"line":6,"character":12})
        self.assertIn("closing brace", payload["message"])

    def test_effect_contract_diagnostics_have_actionable_guidance(self):
        missing = explain_diagnostic("RPR-EFF0002")
        undeclared = explain_diagnostic("RPR-EFF0003", "uk")
        self.assertIn("effects(...)", missing["help"])
        self.assertIn("capability", missing["help"])
        self.assertIn("effects(...)", undeclared["help"])
        self.assertIn("контракт", undeclared["summary"])

    def test_diagnostic_contract_rejects_incomplete_or_non_integer_offsets(self):
        base = {"code": "RPR-E0998", "severity": "error", "message": "invalid span"}
        invalid_spans = (
            {"start": 4},
            {"end": 8},
            {"start": "4", "end": 8},
            {"start": 4, "end": False},
            {"start": -1, "end": 2},
            {"start": 9, "end": 8},
        )
        for span in invalid_spans:
            with self.subTest(span=span), self.assertRaises(DiagnosticContractError):
                validate_diagnostic({**base, "span": span})

    def test_diagnostic_contract_accepts_ordered_integer_offsets(self):
        record = validate_diagnostic({
            "code": "RPR-E0997",
            "severity": "warning",
            "message": "valid span",
            "span": {"start": 3, "end": 7},
        })
        self.assertEqual(record.span, {"start": 3, "end": 7})

    def test_lexer_and_budget_errors_have_distinct_codes(self):
        self.assertEqual(diagnose_exception(LexError("bad token")).code, "RPR-E0001")
        limit_error = ExecutionLimitError("step limit")
        self.assertEqual(diagnose_exception(limit_error).code, "RPR-E0101")
        self.assertEqual(limit_error.code, "RPR-E0101")
        self.assertEqual(limit_error.as_failure_context().code, "RPR-E0101")

    def test_runtime_failure_kinds_keep_their_stable_codes_and_metadata(self):
        for kind, spec in FAILURE_KINDS.items():
            with self.subTest(kind=kind):
                error = ReaperRuntimeError("runtime fixture", kind=kind)
                diagnostic = diagnose_exception(error)
                self.assertEqual(error.code, spec["code"])
                self.assertEqual(diagnostic.code, spec["code"])
                self.assertEqual(error.retryable, spec["retryable"])
                self.assertEqual(diagnostic.severity, spec["severity"])
                self.assertEqual(error.action, spec["action"])
                self.assertEqual(error.as_failure_context().code, spec["code"])

    def test_explicit_runtime_metadata_overrides_defaults_without_changing_code(self):
        error = ReaperRuntimeError(
            "temporary failure",
            kind="glitch",
            retryable=False,
            severity="error",
            action="inspect",
        )
        self.assertEqual(error.code, FAILURE_KINDS["glitch"]["code"])
        self.assertFalse(error.retryable)
        self.assertEqual(error.severity, "error")
        self.assertEqual(error.action, "inspect")
        self.assertFalse(diagnose_exception(error).details["failure"]["retryable"])

class DiagnosticSpanContractTests(unittest.TestCase):
    def test_offset_spans_require_a_complete_integer_pair(self):
        from reaper.diagnostic_contract import (
            DiagnosticContractError,
            validate_diagnostic,
        )

        base = {"code": "RPR-E0001", "severity": "error", "message": "bad token"}
        for span in (
            {"start": 2},
            {"end": 4},
            {"start": 1.5, "end": 4},
            {"start": 1, "end": True},
            {"start": -1, "end": 2},
            {"start": 4, "end": 3},
        ):
            with self.subTest(span=span):
                with self.assertRaises(DiagnosticContractError):
                    validate_diagnostic({**base, "span": span})

    def test_valid_offset_span_and_editor_range_are_preserved(self):
        from reaper.diagnostic_contract import validate_diagnostic

        record = validate_diagnostic({
            "code": "RPR-E0001",
            "severity": "error",
            "message": "bad token",
            "span": {
                "start": 2,
                "end": 5,
                "range": {
                    "start": {"line": 0, "character": 2},
                    "end": {"line": 0, "character": 5},
                },
            },
        })
        self.assertEqual(record.span["start"], 2)
        self.assertEqual(record.span["end"], 5)


if __name__ == "__main__":
    unittest.main()
