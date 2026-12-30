"""Regression tests for the repository-wide Markdown audit."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "markdown_implementation_audit_2026.py"
SPEC = importlib.util.spec_from_file_location("markdown_implementation_audit_2026", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)

class MarkdownAuditTests(unittest.TestCase):
    def test_path_categories(self):
        self.assertEqual(MODULE.path_category("README.md"), "readme")
        self.assertEqual(MODULE.path_category("LICENSE.md"), "legal")
        self.assertEqual(MODULE.path_category("archive/old/plan.md"), "archive")

    def test_normative_lines_and_checklists(self):
        result = MODULE.extract_requirements(
            "The loader MUST validate input.\n"
            "- [ ] Add a regression test\n"
            "REQ-102: preserve the stable ABI"
        )
        self.assertEqual(len(result), 3)
        self.assertEqual(result[-1]["requirement_ids"], ["REQ-102"])

    def test_code_and_relative_links(self):
        text = "See src/runtime/loader.c, tests/test_loader.py and [design](../design.md)."
        self.assertEqual(
            MODULE.extract_code_references(text),
            ["src/runtime/loader.c", "tests/test_loader.py"],
        )
        self.assertEqual(MODULE.extract_links(text), ["../design.md"])

    def test_implementation_is_unverified_by_default(self):
        self.assertEqual(
            MODULE.inspect_document(ROOT, MODULE_PATH)["implementation_status"],
            "unverified",
        )

if __name__ == "__main__":
    unittest.main()
