from __future__ import annotations

import json
import tempfile
import unittest
from importlib.resources import files
from pathlib import Path

from reaper.runtime import Interpreter


class StandardLibraryTests(unittest.TestCase):
    def run_source(self, source: str, *, engine: str = "treewalk") -> list[str]:
        output: list[str] = []
        runtime = Interpreter(output=output.append)
        runtime.run(source, filename="<stdlib-test>", engine=engine)
        return output

    def test_pure_modules_import_and_export_their_public_functions(self) -> None:
        source = """\
import "stdlib/core.rpr" as core
import "stdlib/option.rpr" as option
import "stdlib/result.rpr" as result
import "stdlib/numeric.rpr" as numeric
import "stdlib/collections.rpr" as collections
import "stdlib/text.rpr" as textlib
import "stdlib/json.rpr" as jsonlib

emit core["to_text"](42)
emit option["option_or_default"](option["option_some"](7), 0)
emit result["is_success"](result["success"]("ready"))
emit numeric["greatest_common_divisor"](84, 30)
emit numeric["least_common_multiple"](12, 18)
emit numeric["clamp"](12, 0, 10)
emit collections["take_items"]([1, 2, 3, 4], 2)
emit collections["count_items"](collections["unique_items"]([2, 1, 2, 3, 1]))
emit textlib["uppercase"]("Reaper")
emit textlib["join_text"]("-", ["Duck", "Reaper"])
emit get(jsonlib["decode_json"](jsonlib["encode_json"]({"answer": 42})), "answer")
"""
        self.assertEqual(
            self.run_source(source),
            [
                "42",
                "7",
                "true",
                "6",
                "36",
                "10",
                "[1, 2]",
                "3",
                "REAPER",
                "Duck-Reaper",
                "42",
            ],
        )


    def test_arithmetic_module_executes_on_treewalk_and_vm(self) -> None:
        source = """\
import "stdlib/arithmetic.rpr" as arithmetic
emit arithmetic.multiply(6, 7)
emit arithmetic.product([2, 3, 4])
emit arithmetic.compute(7, 5, "divide")
emit arithmetic.factor(360)
emit arithmetic.convolve([1, 2, 3], [1, 1])
emit arithmetic.cartesianize(["a", "b"], [1, 2])
"""
        expected = [
            "42",
            "24",
            "1.4",
            "[2, 2, 2, 3, 3, 5]",
            "[1, 3, 5, 3]",
            '[["a", 1], ["a", 2], ["b", 1], ["b", 2]]',
        ]
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine):
                self.assertEqual(self.run_source(source, engine=engine), expected)


    def test_arithmetic_reaper_fixture_passes_on_both_engines(self) -> None:
        fixture = Path(__file__).resolve().parent / "arithmetic_stdlib_v1.rpr"
        source = fixture.read_text(encoding="utf-8")
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            runtime = Interpreter(output=output.append)
            runtime.run(source, filename=str(fixture), engine=engine)
            with self.subTest(engine=engine):
                self.assertEqual(output, ["REAPER_STDLIB_ARITHMETIC_V1:PASS"])

    def test_io_module_uses_managed_handles_and_closes_resources(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-stdlib-") as folder:
            target = Path(folder) / "message.txt"
            source = (
                'import "stdlib/io.rpr" as io\n'
                "craft write_message(handle) {\n"
                '    file_write(handle, "managed text")\n'
                "}\n"
                "craft read_message(handle) {\n"
                "    yield file_read(handle)\n"
                "}\n"
                f"io[\"with_text_file\"]({json.dumps(str(target))}, \"w\", write_message)\n"
                f'emit io["with_text_file"]({json.dumps(str(target))}, "r", read_message)\n'
            )
            self.assertEqual(self.run_source(source), ["managed text"])
            self.assertEqual(target.read_text(encoding="utf-8"), "managed text")

    def test_crypto_module_vectors_and_os_randomness(self) -> None:
        source = """\
import "stdlib/crypto.rpr" as crypto
emit crypto["sha256"]("abc")
emit crypto["hmac_sha256"]("key", "The quick brown fox jumps over the lazy dog")
emit crypto["constant_time_equal"]("same", "same")
emit size(crypto["random_hex"](16))
make chosen := crypto["random_integer"](-7, 8)
emit chosen >= -7 and chosen < 8
emit size(crypto["random_token"]()) > 10
"""
        self.assertEqual(
            self.run_source(source),
            [
                "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                "f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8",
                "true",
                "32",
                "true",
                "true",
            ],
        )

    def test_time_module_exposes_monotonic_and_wall_clock_operations(self) -> None:
        source = """\
import "stdlib/time.rpr" as timelib
make before := timelib["monotonic_timestamp_ns"]()
timelib["sleep_for_ms"](1)
make after := timelib["monotonic_timestamp_ns"]()
emit after >= before
emit timelib["unix_timestamp_ns"]() > 0
emit size(timelib["utc_now"]()) >= 20
emit result_is_err(timelib["try_parse_timestamp"]("not-a-timestamp"))
"""
        self.assertEqual(self.run_source(source), ["true", "true", "true", "true"])

    def test_path_and_io_modules_import_without_touching_the_filesystem(self) -> None:
        source = """\
import "stdlib/io.rpr" as io
import "stdlib/path.rpr" as pathlib
emit pathlib["name"]("examples/flow.rpr")
emit pathlib["suffix"]("examples/flow.rpr")
emit "io-loaded"
"""
        self.assertEqual(self.run_source(source), ["flow.rpr", ".rpr", "io-loaded"])

    def test_packaged_stdlib_namespace_cannot_be_shadowed_by_local_files(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-stdlib-shadow-") as folder:
            root = Path(folder)
            decoy = root / "stdlib" / "core.rpr"
            decoy.parent.mkdir()
            decoy.write_text('export make fake := true\n', encoding="utf-8")
            importer = root / "main.rpr"
            resolved = Interpreter().module_loader.resolve("stdlib/core.rpr", str(importer))
            packaged = Path(__file__).resolve().parents[1] / "reaper" / "stdlib" / "core.rpr"
            self.assertEqual(resolved, packaged.resolve())
            self.assertNotEqual(resolved, decoy.resolve())

    def test_standard_library_modules_pass_static_analysis(self) -> None:
        from reaper.typecheck import check_source

        stdlib_root = Path(__file__).resolve().parents[1] / "reaper" / "stdlib"
        for source_path in sorted(stdlib_root.glob("*.rpr")):
            with self.subTest(module=source_path.name):
                result = check_source(
                    source_path.read_text(encoding="utf-8"),
                    filename=str(source_path),
                )
                self.assertTrue(result.ok, result.as_dict())

    def test_manifest_matches_loaded_runtime_exports(self) -> None:
        package_root = files("reaper").joinpath("stdlib")
        manifest = json.loads(package_root.joinpath("manifest.v1.json").read_text(encoding="utf-8"))
        loader = Interpreter().module_loader
        self.assertEqual(manifest["api_version"], "1.0.0")
        for module in manifest["modules"]:
            with self.subTest(module=module["name"]):
                exports = loader.load(f"stdlib/{module['source']}", "<manifest-test>")
                missing = set(module["exports"]) - set(exports)
                self.assertEqual(missing, set(), f"manifest exports missing from module: {sorted(missing)}")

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
            "crypto.rpr",
            "time.rpr",
            "system.rpr",
            "arithmetic.rpr",
        ):
            with self.subTest(module=name):
                self.assertTrue(
                    package_root.joinpath("stdlib", name).is_file(),
                    f"packaged standard-library module is missing: {name}",
                )

    def test_manifest_file_is_packaged(self) -> None:
        self.assertTrue(
            files("reaper").joinpath("stdlib", "manifest.v1.json").is_file(),
            "packaged standard-library manifest is missing",
        )

if __name__ == "__main__":
    unittest.main()
