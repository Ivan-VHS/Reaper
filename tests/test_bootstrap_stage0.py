from __future__ import annotations

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class BootstrapStage0SmokeTests(unittest.TestCase):
    def test_function_loop_list_import_and_emit_work_together(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-stage0-") as folder:
            project = Path(folder)
            helper = project / "helper.rpr"
            source = project / "main.rpr"

            helper.write_text(
                "export craft double(value) {\n"
                "    yield value * 2\n"
                "}\n",
                encoding="utf-8",
            )
            source.write_text(
                'import "helper.rpr" as helper\n'
                "make values := [1, 2, 3]\n"
                "vary index := 0\n"
                "vary total := 0\n"
                "loop while index < size(values) {\n"
                '    change total := total + helper["double"](values[index])\n'
                "    change index := index + 1\n"
                "}\n"
                "emit total\n",
                encoding="utf-8",
            )

            result = subprocess.run(
                [sys.executable, "-m", "reaper", str(source)],
                cwd=ROOT,
                capture_output=True,
                text=True,
                check=False,
                timeout=30,
            )

            self.assertEqual(
                result.returncode,
                0,
                msg=f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}",
            )
            self.assertEqual(result.stdout.strip(), "12")


if __name__ == "__main__":
    unittest.main()
