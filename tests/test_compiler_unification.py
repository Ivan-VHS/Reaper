from __future__ import annotations

import io
import json
from contextlib import redirect_stdout
from pathlib import Path
import tempfile
import unittest

from reaper.backend_service import BackendService
from reaper.cli import main as cli_main
from reaper.language_service import LanguageService
from reaper.parser import parse
from reaper.typecheck import check_source, check_tree


INVALID_TYPED_SOURCE = 'emit "text" * 2'


def make_backend() -> BackendService:
    return BackendService(
        max_steps=10_000,
        max_call_depth=128,
        max_collection_items=1_000,
        max_text_length=10_000,
        max_heap_bytes=1_000_000,
        max_output_chars=10_000,
    )


class CompilerUnificationTests(unittest.TestCase):
    def test_source_and_existing_ast_entrypoints_are_identical(self) -> None:
        filename = "shared-check.rpr"
        from_source = check_source(INVALID_TYPED_SOURCE, filename)
        from_tree = check_tree(parse(INVALID_TYPED_SOURCE, filename), filename)
        self.assertEqual(from_source.as_dict(), from_tree.as_dict())

    def test_language_service_uses_the_canonical_type_diagnostics(self) -> None:
        uri = "file:///shared-check.rpr"
        service = LanguageService()
        self.addCleanup(service.shutdown)
        service.open(uri, INVALID_TYPED_SOURCE)
        actual = service.analyze(uri)
        expected = check_source(INVALID_TYPED_SOURCE, uri)

        expected_items = [
            (item.code, item.severity, item.message)
            for item in expected.diagnostics
        ]
        actual_items = [
            (item.code, item.severity, item.message)
            for item in actual.diagnostics
            if item.stage == "typecheck"
        ]
        self.assertEqual(actual_items, expected_items)

    def test_backend_check_uses_the_canonical_type_diagnostics(self) -> None:
        status, response = make_backend().check_source(INVALID_TYPED_SOURCE)
        expected = check_source(INVALID_TYPED_SOURCE, "<backend-request>")
        self.assertEqual(status, 200)
        self.assertEqual(
            [
                (item["code"], item["severity"], item["message"])
                for item in response["diagnostics"]
            ],
            [
                (item.code, item.severity, item.message)
                for item in expected.diagnostics
            ],
        )

    def test_backend_syntax_errors_include_a_stable_diagnostic(self) -> None:
        status, response = make_backend().check_source("emit (")
        self.assertEqual(status, 422)
        self.assertEqual(response["diagnostics"][0]["code"], "RPR-E0013")
        self.assertEqual(response["diagnostics"][0]["stage"], "parser")

    def test_cli_check_uses_the_canonical_source_checker(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            source_path = Path(temporary) / "invalid.rpr"
            source_path.write_text(INVALID_TYPED_SOURCE, encoding="utf-8")
            output = io.StringIO()
            with redirect_stdout(output):
                exit_code = cli_main([str(source_path), "--check", "--json"])
            payload = json.loads(output.getvalue())

        expected = check_source(INVALID_TYPED_SOURCE, str(source_path))
        self.assertEqual(exit_code, 1)
        self.assertEqual(
            [item["code"] for item in payload["diagnostics"]],
            [item.code for item in expected.diagnostics],
        )


if __name__ == "__main__":
    unittest.main()
