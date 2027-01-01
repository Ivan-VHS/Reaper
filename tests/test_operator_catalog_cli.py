from __future__ import annotations

import json
import unittest

from reaper.cli import build_parser


class OperatorCatalogCLIArgumentTests(unittest.TestCase):
    def test_operator_catalog_flags_are_registered(self) -> None:
        parser = build_parser()
        args = parser.parse_args(["--operators"])
        self.assertTrue(args.operators)
        self.assertFalse(args.operators_json)

        args = parser.parse_args(["--operators-json"])
        self.assertTrue(args.operators_json)
        self.assertFalse(args.operators)

    def test_operator_json_command_runs_without_missing_namespace_fields(self) -> None:
        parser = build_parser()
        args = parser.parse_args(["--operators-json"])
        self.assertTrue(hasattr(args, "operators"))
        self.assertTrue(hasattr(args, "operators_json"))
