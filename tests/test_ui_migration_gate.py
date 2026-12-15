from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from tools.ui_migration_gate import validate_changes

INVENTORY = {
    "surfaces": [
        {
            "id": "legacy-web",
            "status": "legacy_compatibility",
            "source_files": ["control-center/index.html", "control-center/app.js"],
        }
    ]
}


class UiMigrationGateTests(unittest.TestCase):
    def test_existing_inventory_frontend_may_be_changed_during_transition(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "control-center" / "app.js"
            path.parent.mkdir(parents=True)
            path.write_text("document.querySelector('#app')", encoding="utf-8")
            errors = validate_changes([("M", "control-center/app.js")], INVENTORY, root)
        self.assertEqual(errors, [])

    def test_new_html_frontend_is_blocked_even_when_added_to_current_inventory(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "new-ui" / "index.html"
            path.parent.mkdir(parents=True)
            path.write_text("<main>new UI</main>", encoding="utf-8")
            current = {
                "surfaces": INVENTORY["surfaces"] + [
                    {"id": "new-ui", "source_files": ["new-ui/index.html"]}
                ]
            }
            errors = validate_changes([("A", "new-ui/index.html")], current, root, INVENTORY)
        self.assertEqual(len(errors), 1)
        self.assertIn("new foreign frontend source is blocked", errors[0])

    def test_new_browser_javascript_is_blocked_but_general_javascript_is_not(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            ui = root / "app" / "view.js"
            ui.parent.mkdir(parents=True)
            ui.write_text("document.createElement('main')", encoding="utf-8")
            logic = root / "app" / "policy.js"
            logic.write_text("export const allowed = true;", encoding="utf-8")
            ui_errors = validate_changes([("A", "app/view.js")], INVENTORY, root)
            logic_errors = validate_changes([("A", "app/policy.js")], INVENTORY, root)
        self.assertEqual(len(ui_errors), 1)
        self.assertEqual(logic_errors, [])

    def test_new_react_component_is_blocked_without_dom_calls(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "app" / "widget.jsx"
            path.parent.mkdir(parents=True)
            path.write_text('import React from "react"; export const Widget = () => null;', encoding="utf-8")
            errors = validate_changes([("A", "app/widget.jsx")], INVENTORY, root)
        self.assertEqual(len(errors), 1)

    def test_new_browser_ui_inside_tools_is_not_exempt(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "tools" / "preview.js"
            path.parent.mkdir(parents=True)
            path.write_text("document.createElement('main')", encoding="utf-8")
            errors = validate_changes([("A", "tools/preview.js")], INVENTORY, root)
        self.assertEqual(len(errors), 1)

    def test_new_python_tkinter_frontend_is_blocked(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "app" / "window.py"
            path.parent.mkdir(parents=True)
            path.write_text("from tkinter.ttk import Frame\n", encoding="utf-8")
            errors = validate_changes([("A", "app/window.py")], INVENTORY, root)
        self.assertEqual(len(errors), 1)

    def test_new_cargo_manifest_with_slint_dependency_is_blocked(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "apps" / "Cargo.toml"
            path.parent.mkdir(parents=True)
            path.write_text('[dependencies]\\nslint = "1.19.0"\\n', encoding="utf-8")
            errors = validate_changes([("A", "apps/Cargo.toml")], INVENTORY, root)
        self.assertEqual(len(errors), 1)

    def test_new_rust_slint_host_is_blocked(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "apps" / "main.rs"
            path.parent.mkdir(parents=True)
            path.write_text("use slint::ComponentHandle;\n", encoding="utf-8")
            errors = validate_changes([("A", "apps/main.rs")], INVENTORY, root)
        self.assertEqual(len(errors), 1)

    def test_documentation_and_tests_html_are_not_application_frontends(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for relative in ("docs/example.html", "tests/fixture.html"):
                path = root / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("<main>fixture</main>", encoding="utf-8")
            errors = validate_changes(
                [("A", "docs/example.html"), ("A", "tests/fixture.html")],
                INVENTORY,
                root,
            )
        self.assertEqual(errors, [])

    def test_legacy_frontend_cannot_be_deleted_without_full_retirement_receipt(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            current = {"surfaces": []}
            errors = validate_changes(
                [("D", "control-center/index.html")], current, root, INVENTORY
            )
        self.assertEqual(len(errors), 1)
        self.assertIn("legacy frontend removal is blocked", errors[0])

    def test_uninventoried_existing_frontend_deletion_is_also_blocked(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            current = {"surfaces": []}
            errors = validate_changes(
                [("D", "legacy/untracked.html")],
                current,
                root,
                base_inventory={"surfaces": []},
                base_frontend_paths={"legacy/untracked.html"},
            )
        self.assertEqual(len(errors), 1)

    def test_retirement_requires_all_eleven_evidence_items(self) -> None:
        receipt = {
            "status": "verified",
            "evidence": [
                "source_inventory", "internal_parse", "semantic_parity", "typed_ir",
                "renderer_parity", "interaction_parity", "accessibility_parity",
                "resource_and_capability_policy", "differential_tests",
                "target_build", "rollback_validation",
            ],
        }
        inventory = {
            "surfaces": INVENTORY["surfaces"],
            "retirement_receipts": {"control-center/index.html": receipt},
        }
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            errors = validate_changes(
                [("D", "control-center/index.html")], inventory, root, INVENTORY
            )
        self.assertEqual(errors, [])

    def test_partial_retirement_receipt_does_not_allow_deletion(self) -> None:
        inventory = {
            "surfaces": INVENTORY["surfaces"],
            "retirement_receipts": {
                "control-center/index.html": {
                    "status": "verified",
                    "evidence": ["source_inventory", "typed_ir"],
                }
            },
        }
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            errors = validate_changes(
                [("D", "control-center/index.html")], inventory, root, INVENTORY
            )
        self.assertEqual(len(errors), 1)


if __name__ == "__main__":
    unittest.main()
