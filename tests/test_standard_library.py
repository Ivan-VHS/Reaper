from __future__ import annotations

import unittest
from importlib.resources import files

from reaper.runtime import Interpreter


class StandardLibraryTests(unittest.TestCase):
    def run_source(self, source: str) -> list[str]:
        output: list[str] = []
        runtime = Interpreter(output=output.append)
        runtime.run(source, filename="<stdlib-test>")
        return output

    def test_pure_modules_import_and_export_their_public_functions(self) -> None:
        source = """import "stdlib/core.rpr" as core
import "stdlib/option.rpr" as option
import "stdlib/result.rpr" as result
import "stdlib/numeric.rpr" as numeric
import "stdlib/collections.rpr" as collections
import "stdlib/text.rpr" as textlib
import "stdlib/json.rpr" as jsonlib

emit core["kind_of"](42)
emit option["option_or_default"](option["option_some"](7), 0)
emit result["is_success"](result["success"]("ready"))
emit numeric["greatest_common_divisor"](84, 30)
emit numeric["least_common_multiple"](12, 18)
emit numeric["clamp"](12, 0, 10)
emit collections["take_items"]([1, 2, 3, 4], 2)
emit collections["unique_items"]([2, 1, 2, 3, 1])
emit textlib["uppercase"]("Reaper")
emit textlib["join_text"]("-", ["Duck", "Reaper"])
emit jsonlib["decode_json"](jsonlib["encode_json"]({"answer": 42}))
"""
        self.assertEqual(
            self.run_source(source),
            [
                "integer",
                "7",
                "true",
                "6",
                "36",
                "10",
                "[1, 2]",
                "[2, 1, 3]",
                "REAPER",
                "Duck-Reaper",
                "{'answer': 42}",
            ],
        )

    def test_io_and_path_modules_are_lazy_and_importable(self) -> None:
        source = """import "stdlib/io.rpr" as io
import "stdlib/path.rpr" as pathlib
emit pathlib["name"]("examples/flow.rpr")
emit pathlib["suffix"]("examples/flow.rpr")
emit io["with_text_file"] == io["with_text_file"]
"""
        self.assertEqual(
            self.run_source(source),
            ["flow.rpr", ".rpr", "true"],
        )

    def test_standard_library_sources_are_in_package_data(self) -> None:
        package_root = files("reaper")
        for name in (
            "core.rpr",
            "option.rpr",
            "result.rpr",
            "numeric.rpr",
            "collections.rpr",
            "text.rpr",
            "json.rpr",
            "io.rpr",
            "path.rpr",
            "system.rpr",
        ):
            with self.subTest(module=name):
                self.assertTrue(
                    package_root.joinpath("stdlib", name).is_file(),
                    f"packaged standard-library module is missing: {name}",
                )


if __name__ == "__main__":
    unittest.main()
