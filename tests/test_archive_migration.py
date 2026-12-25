from __future__ import annotations

import json
import unittest
from pathlib import Path

from reaper import Interpreter


ROOT = Path(__file__).resolve().parents[1]
EXAMPLES = ROOT / "examples" / "archive_migration"
MANIFEST = ROOT / ".vhs" / "archive-migration.v1.json"


class ArchiveMigrationTests(unittest.TestCase):
    def _run(self, name: str, engine: str) -> list[str]:
        source = (EXAMPLES / name).read_text(encoding="utf-8")
        output: list[str] = []
        Interpreter(output=output.append).run(source, engine=engine)
        return output

    def test_flow_first_archive_example_uses_canonical_pipeline(self) -> None:
        source = (EXAMPLES / "hello_world.rpr").read_text(encoding="utf-8")
        self.assertIn("::", source)
        self.assertNotIn("|>", source)
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self._run("hello_world.rpr", engine), ["20"])

    def test_recursive_fibonacci_archive_example_runs_in_both_engines(self) -> None:
        expected = ["0", "1", "1", "2", "3", "5", "8", "13", "21", "34"]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self._run("fibonacci.rpr", engine), expected)

    def test_migration_inventory_accounts_for_every_archive_entry(self) -> None:
        inventory = json.loads(MANIFEST.read_text(encoding="utf-8"))
        self.assertEqual(inventory["schema"], "reaper.archive-migration.v1")
        entries = inventory["entries"]
        self.assertEqual(inventory["source_entry_count"], len(entries))
        self.assertEqual(len(entries), 44)
        keys = [(item["archive"], item["path"]) for item in entries]
        self.assertEqual(len(keys), len(set(keys)))
        self.assertTrue(all(item["disposition"] for item in entries))
        self.assertTrue(all(item["target"] for item in entries))


if __name__ == "__main__":
    unittest.main()
