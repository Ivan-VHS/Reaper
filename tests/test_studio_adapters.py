"""Tests for Reaper Studio's shared adapter registry."""
from __future__ import annotations

import unittest

from reaper.studio_adapters import StudioAdapter, StudioAdapterError, StudioAdapterRegistry


class StudioAdapterRegistryTests(unittest.TestCase):
    def setUp(self) -> None:
        self.registry = StudioAdapterRegistry()

    def test_register_dispatch_and_stable_order(self) -> None:
        calls: list[str] = []
        self.registry.register(
            StudioAdapter("reaper.editor", "Editor", "Workspace", "Main source editor."),
            lambda: calls.append("opened"),
        )
        self.registry.register(
            StudioAdapter("reaper.ast", "AST Inspector", "Analysis", "Read-only AST view."),
        )

        self.assertEqual([item.adapter_id for item in self.registry.all()], ["reaper.ast", "reaper.editor"])
        self.assertTrue(self.registry.can_launch("reaper.editor"))
        self.assertFalse(self.registry.can_launch("reaper.ast"))
        self.registry.dispatch("reaper.editor")
        self.assertEqual(calls, ["opened"])

    def test_duplicate_ids_are_rejected(self) -> None:
        item = StudioAdapter("reaper.editor", "Editor", "Workspace", "Main editor.")
        self.registry.register(item)
        with self.assertRaises(StudioAdapterError):
            self.registry.register(item)

    def test_metadata_only_adapter_cannot_be_dispatched(self) -> None:
        self.registry.register(
            StudioAdapter("reaper.lsp", "LSP endpoint", "Protocol", "Separate stdio server.", "protocol")
        )
        with self.assertRaisesRegex(StudioAdapterError, "informational"):
            self.registry.dispatch("reaper.lsp")

    def test_search_matches_title_category_and_description(self) -> None:
        self.registry.register(
            StudioAdapter("reaper.workbench", "Native Workbench", "Analysis", "AST and program flow.")
        )
        self.assertEqual([item.adapter_id for item in self.registry.search("program flow")], ["reaper.workbench"])
        self.assertEqual([item.adapter_id for item in self.registry.search("analysis")], ["reaper.workbench"])

    def test_invalid_maturity_and_identifier_are_rejected(self) -> None:
        with self.assertRaises(StudioAdapterError):
            StudioAdapter("Reaper IDE", "Editor", "Workspace", "Description")
        with self.assertRaises(StudioAdapterError):
            StudioAdapter("reaper.bad", "Bad", "Workspace", "Description", "ready")


if __name__ == "__main__":
    unittest.main()
