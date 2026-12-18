from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper import Interpreter


class ModuleLoaderReloadTests(unittest.TestCase):
    def test_packaged_system_standard_library_resolves_outside_source_tree(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            importer = root / "main.rpr"
            source = '''
import "stdlib/system.rpr" as system
emit size(system["revision_log"]())
'''
            for engine in ("treewalk", "vm"):
                output: list[str] = []
                interpreter = Interpreter(output=output.append)
                interpreter.run(source, str(importer), engine=engine)
                self.assertEqual(output, ["0"])

    def test_import_works_and_reload_replaces_cached_exports(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            module_path = root / "module.rpr"
            importer_path = root / "main.rpr"
            interpreter = Interpreter(output=lambda _line: None)

            module_path.write_text("export make answer := 1\n", encoding="utf-8")
            first = interpreter.module_loader.load("module.rpr", str(importer_path))
            self.assertEqual(first["answer"], 1)

            module_path.write_text("export make answer := 2\n", encoding="utf-8")
            cached = interpreter.module_loader.load("module.rpr", str(importer_path))
            self.assertEqual(cached["answer"], 1)

            refreshed = interpreter.module_loader.load(
                "module.rpr", str(importer_path), reload=True
            )
            self.assertEqual(refreshed["answer"], 2)
            self.assertEqual(
                interpreter.module_loader.load("module.rpr", str(importer_path))["answer"],
                2,
            )


if __name__ == "__main__":
    unittest.main()
