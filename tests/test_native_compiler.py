from __future__ import annotations

import os
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

import reaper.native_compiler as native_compiler

from reaper.runtime import Interpreter

from reaper.native_compiler import (
    NativeCompileError,
    NativeToolchainError,
    build_executable,
    compile_source,
    find_c_compiler,
)


PROGRAM = '''\
make seed := 5
vary total := 0
craft add(a, b) {
    yield a + b
}
change total := add(seed, 7)
when total > 10 {
    emit total
} otherwise {
    emit 0
}
loop while total > 10 {
    change total := total - 1
}
emit total
emit "native ✓"
'''


class NativeCompilerTests(unittest.TestCase):
    def test_zdmo_numeric_operators_compile_and_execute_as_c17(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        source = "emit 24 +- 24\nemit 17 -- 5\n"
        with tempfile.TemporaryDirectory(prefix="reaper-zdmo-native-") as folder:
            executable = build_executable(
                source,
                Path(folder) / ("zdmo.exe" if os.name == "nt" else "zdmo"),
                filename="zdmo.rpr",
                compiler=compiler,
            )
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, check=False
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "0\n7\n")

    def test_emits_deterministic_c17(self) -> None:
        first = compile_source(PROGRAM, "native.rpr")
        second = compile_source(PROGRAM, "native.rpr")
        self.assertEqual(first, second)
        self.assertIn("#include <inttypes.h>", first)
        self.assertIn("static inline int64_t rpr_fn_0", first)
        self.assertIn("rpr_add(", first)
        self.assertIn("rpr_tick()", first)

    def test_compiles_and_runs_native_executable(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-test-") as folder:
            executable = build_executable(PROGRAM, Path(folder) / ("sample.exe" if os.name == "nt" else "sample"), filename="native.rpr", compiler=compiler)
            result = subprocess.run([str(executable)], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "12\n10\nnative ✓\n")

    def test_verified_native_build_cache_reuses_identical_artifacts(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-cache-") as folder:
            root = Path(folder)
            cache = root / "cache"
            first = build_executable(
                PROGRAM, root / ("first.exe" if os.name == "nt" else "first"),
                filename="cached.rpr", compiler=compiler, cache_dir=cache,
            )
            entries = [path for path in cache.iterdir() if path.is_dir()]
            self.assertEqual(len(entries), 1)
            second = root / ("second.exe" if os.name == "nt" else "second")
            with patch("reaper.native_compiler.subprocess.run", side_effect=AssertionError("cache miss")) as run:
                build_executable(
                    PROGRAM, second, filename="cached.rpr",
                    compiler=compiler, cache_dir=cache,
                )
                run.assert_not_called()
            self.assertEqual(first.read_bytes(), second.read_bytes())

    def test_corrupt_native_cache_entry_is_rebuilt(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-cache-corrupt-") as folder:
            root = Path(folder)
            cache = root / "cache"
            output = root / ("program.exe" if os.name == "nt" else "program")
            build_executable(
                PROGRAM, output, filename="cached.rpr",
                compiler=compiler, cache_dir=cache,
            )
            entries = [path for path in cache.iterdir() if path.is_dir()]
            self.assertEqual(len(entries), 1)
            cached_name = "program.exe" if os.name == "nt" else "program"
            (entries[0] / cached_name).write_bytes(b"corrupt cache payload")

            with patch("reaper.native_compiler.subprocess.run", wraps=native_compiler.subprocess.run) as run:
                build_executable(
                    PROGRAM, output, filename="cached.rpr",
                    compiler=compiler, cache_dir=cache,
                )
                self.assertEqual(run.call_count, 1)
            result = subprocess.run([str(output)], capture_output=True, text=True, check=False)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, "12\n10\nnative ✓\n")

    def test_native_link_flags_are_ordered_and_skip_unfingerprinted_cache(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-link-") as folder:
            root = Path(folder)
            output = root / ("program.exe" if os.name == "nt" else "program")
            cache = root / "cache"
            observed: list[str] = []

            def fake_compiler(command, **_kwargs):
                observed.extend(command)
                executable = Path(command[command.index("-o") + 1])
                executable.write_bytes(b"test executable")
                return subprocess.CompletedProcess(command, 0, "", "")

            with patch("reaper.native_compiler.find_c_compiler", return_value="fakecc"), \
                 patch("reaper.native_compiler.shutil.which", return_value=str(root / "fakecc")), \
                 patch("reaper.native_compiler.subprocess.run", side_effect=fake_compiler):
                build_executable(
                    "emit 1\n", output, filename="linked.rpr",
                    include_dirs=(root,), library_dirs=(root,),
                    link_libraries=("sqlite3",), cache_dir=cache,
                )

            self.assertIn("-fstack-protector-strong", observed)
            self.assertIn(f"-I{root.resolve()}", observed)
            self.assertIn(f"-L{root.resolve()}", observed)
            self.assertIn("-lsqlite3", observed)
            c_source = next(item for item in observed if item.endswith(".c"))
            self.assertLess(observed.index(c_source), observed.index("-lsqlite3"))
            self.assertFalse(cache.exists())

    def test_native_link_library_names_reject_compiler_flags(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-link-invalid-") as folder:
            output = Path(folder) / "program"
            with self.assertRaisesRegex(ValueError, "invalid link library name"):
                build_executable("emit 1\n", output, link_libraries=("-Wl,--as-needed",))

    def test_rejects_unknown_names_and_immutable_assignment(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "unknown name 'missing'"):
            compile_source("emit missing\n", "bad-name.rpr")
        with self.assertRaisesRegex(NativeCompileError, "cannot be changed"):
            compile_source("make fixed := 1\nchange fixed := 2\n", "immutable.rpr")

    def test_requires_a_value_return_on_every_function_path(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "yield on every control-flow path"):
            compile_source("craft unfinished() { make value := 1\n}\n", "missing-return.rpr")
        with self.assertRaisesRegex(NativeCompileError, "must yield an integer"):
            compile_source("craft flag() { yield true\n}\n", "boolean-return.rpr")

    def test_rejects_effects_inside_native_functions(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "cannot emit output"):
            compile_source("craft noisy() { emit 1\n yield 0\n}\n", "effect.rpr")
        with self.assertRaisesRegex(NativeCompileError, "cannot mutate global bindings"):
            compile_source("vary count := 0\ncraft change_count() { change count := 1\n yield count\n}\n", "global-write.rpr")

    def test_native_negation_of_int64_min_fails_through_shared_runtime(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")

        source = "make minimum := -9223372036854775808\nemit -minimum\n"
        with tempfile.TemporaryDirectory(prefix="reaper-native-negate-min-") as folder:
            executable = build_executable(
                source,
                Path(folder) / ("negate.exe" if os.name == "nt" else "negate"),
                filename="negate-min.rpr",
                compiler=compiler,
            )
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, check=False
            )

        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(result.stdout, "")
        self.assertIn("signed integer overflow in negation", result.stderr)

    def test_native_text_formats_i64_and_preserves_existing_text(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        source = """\
craft square(value) {
    yield value * value
}
make answer := square(9)
make rendered := text(answer)
emit "square(9) = " ++ rendered
emit text(-42)
emit text(true)
emit text("already text")
"""
        with tempfile.TemporaryDirectory(prefix="reaper-native-text-") as folder:
            executable = build_executable(
                source,
                Path(folder) / ("text.exe" if os.name == "nt" else "text"),
                filename="native-text.rpr",
                compiler=compiler,
            )
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, check=False
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(
            result.stdout,
            "square(9) = 81\n-42\ntrue\nalready text\n",
        )

    def test_native_utf8_string_search_matches_reference_semantics(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        source = """\
emit contains("ёжик", "ёж")
emit contains("ёжик", "кот")
emit starts_with("Київський Reaper", "Київ")
emit starts_with("Київ", "")
emit ends_with("source.rpr", ".rpr")
emit ends_with("Reaper", "")
emit ends_with("Reaper", "reap")
"""
        with tempfile.TemporaryDirectory(prefix="reaper-native-utf8-search-") as folder:
            executable = build_executable(
                source,
                Path(folder) / ("search.exe" if os.name == "nt" else "search"),
                filename="utf8-search.rpr",
                compiler=compiler,
            )
            result = subprocess.run(
                [str(executable)], capture_output=True, text=True, check=False
            )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(
            result.stdout,
            "true\nfalse\ntrue\ntrue\ntrue\ntrue\nfalse\n",
        )

    def test_native_string_search_rejects_non_text_membership(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "accepts text and text"):
            compile_source('emit contains([1, 2], 1)', "native-list-contains.rpr")

    def _run_native_source(self, source: str, filename: str) -> subprocess.CompletedProcess[str]:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-short-circuit-") as folder:
            executable = Path(folder) / ("program.exe" if os.name == "nt" else "program")
            build_executable(source, executable, filename=filename, compiler=compiler)
            return subprocess.run([str(executable)], capture_output=True, text=True, check=False)

    def test_operand_valued_short_circuit_preserves_values_and_laziness(self) -> None:
        source = """\
emit 0 or 5
emit 1 and 7
emit false and (1 // 0 == 0)
emit 0 and 99
vary left := 0
vary one := 1
emit 0 or one
emit left or 9
emit one and 8
"""
        result = self._run_native_source(source, "short-circuit.rpr")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "5\n7\nfalse\n0\n1\n9\n8\n")
        self.assertEqual(result.stderr, "")

    def test_short_circuit_loop_condition_is_recomputed_each_iteration(self) -> None:
        source = """\
vary index := 0
loop while index < 3 and (10 // (3 - index) > 0) {
    change index := index + 1
}
emit index
"""
        result = self._run_native_source(source, "short-circuit-loop.rpr")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "3\n")
        self.assertEqual(result.stderr, "")

    def test_native_aot_matches_treewalk_and_vm_semantics(self) -> None:
        source = """\
vary index := 0
loop while index < 8 {
    change index := index + 3
}
craft square(value) {
    yield value * value
}
emit index
emit -7 // 3
emit -7 % 3
emit false and (1 // 0 == 0)
emit 0 or 5
emit square(index)
"""
        reference_outputs: dict[str, list[str]] = {}
        for engine in ("treewalk", "vm"):
            output: list[str] = []
            runtime = Interpreter(output=output.append)
            runtime.run(source, filename="aot-differential.rpr", engine=engine)
            reference_outputs[engine] = output

        self.assertEqual(reference_outputs["treewalk"], reference_outputs["vm"])
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")

        with tempfile.TemporaryDirectory(prefix="reaper-aot-differential-") as folder:
            executable = Path(folder) / ("program.exe" if os.name == "nt" else "program")
            build_executable(
                source,
                executable,
                filename="aot-differential.rpr",
                compiler=compiler,
                optimization="2",
            )
            native = subprocess.run(
                [str(executable)],
                cwd=folder,
                capture_output=True,
                text=True,
                check=False,
                timeout=30,
            )

        self.assertEqual(native.returncode, 0, native.stderr)
        self.assertEqual(native.stderr, "")
        self.assertEqual(native.stdout.splitlines(), reference_outputs["treewalk"])

    def test_native_short_circuit_rejects_mixed_static_operand_types(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "matching operand types"):
            compile_source("emit 0 or true\n", "short-circuit-types.rpr")

    def test_rejects_unsupported_dynamic_features_explicitly(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "decimal or nothing literals"):
            compile_source("emit 1.5\n", "decimal.rpr")

    def test_native_output_cannot_overwrite_source(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-native-path-") as folder:
            source = Path(folder) / "program.rpr"
            source.write_text(PROGRAM, encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "must not overwrite"):
                build_executable(PROGRAM, source, filename=str(source))

    def test_floor_division_and_modulo_match_language_semantics(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        source = "emit -7 // 3\nemit -7 % 3\nemit 7 // -3\nemit 7 % -3\n"
        with tempfile.TemporaryDirectory(prefix="reaper-native-division-") as folder:
            executable = build_executable(source, Path(folder) / "division", filename="division.rpr", compiler=compiler)
            result = subprocess.run([str(executable)], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "-3\n2\n-3\n-2\n")

    def test_minimum_signed_integer_literal_is_supported(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        with tempfile.TemporaryDirectory(prefix="reaper-native-min-i64-") as folder:
            executable = build_executable("emit -9223372036854775808\n", Path(folder) / "minimum", filename="minimum.rpr", compiler=compiler)
            result = subprocess.run([str(executable)], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "-9223372036854775808\n")

    def test_native_strings_arrays_maps_and_scoped_drops(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")

        source = '''\
vary values := [7, 8]
emit len(values)
emit values[1]
change values := push(values, 9)
emit values

vary stock := {"apples": 4, "pears": 2}
emit stock["pears"]
change stock := put(stock, "pears", 5)
emit has(stock, "apples")
emit len(stock)
emit stock
emit "Reaper" ++ " Native"

when true {
    make temporary := [4, 5]
    emit len(temporary)
}
'''
        with tempfile.TemporaryDirectory(prefix="reaper-native-collections-") as folder:
            executable = build_executable(
                source, Path(folder) / "collections",
                filename="collections.rpr", compiler=compiler,
            )
            result = subprocess.run([str(executable)], capture_output=True, text=True, check=False)

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), [
            "2",
            "8",
            "[7, 8, 9]",
            "2",
            "true",
            "2",
            '{"apples": 4, "pears": 5}',
            "Reaper Native",
            "2",
        ])

    def test_native_collections_reject_unsupported_element_types(self) -> None:
        with self.assertRaisesRegex(NativeCompileError, "contain i64"):
            compile_source("""emit ["text"]
""", "array-type.rpr")
        with self.assertRaisesRegex(NativeCompileError, "keys must be strings"):
            compile_source("""emit {1: 2}
""", "map-key-type.rpr")
        with self.assertRaisesRegex(NativeCompileError, "values must be integers"):
            compile_source("""emit {"name": "value"}
""", "map-value-type.rpr")

    def test_overflow_is_reported_at_runtime(self) -> None:
        try:
            compiler = find_c_compiler()
        except NativeToolchainError:
            self.skipTest("GCC-compatible C compiler is not installed")
        source = "emit 9223372036854775807 + 1\n"
        with tempfile.TemporaryDirectory(prefix="reaper-native-overflow-") as folder:
            executable = build_executable(source, Path(folder) / "overflow", filename="overflow.rpr", compiler=compiler)
            result = subprocess.run([str(executable)], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertIn("signed integer overflow", result.stderr)


    @staticmethod
    def _minimal_pe32_plus_image() -> bytes:
        image = bytearray(512)
        image[0:2] = b"MZ"
        image[0x3C:0x40] = (0x80).to_bytes(4, "little")
        image[0x80:0x84] = b"PE\0\0"
        image[0x84:0x86] = (0x8664).to_bytes(2, "little")
        image[0x86:0x88] = (1).to_bytes(2, "little")
        image[0x94:0x96] = (240).to_bytes(2, "little")
        image[0x96:0x98] = (0x0002).to_bytes(2, "little")
        image[0x98:0x9A] = b"\x0b\x02"
        return bytes(image)

    def test_windows_pe32_plus_verifier_rejects_host_executable_bytes(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-pe-reject-") as folder:
            candidate = Path(folder) / "not-windows.exe"
            candidate.write_bytes(b"\x7fELF" + bytes(256))
            with self.assertRaisesRegex(NativeToolchainError, "MZ signature"):
                native_compiler._verify_windows_pe32_plus(candidate)

    def test_windows_pe32_plus_verifier_accepts_amd64_image(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-pe-verify-") as folder:
            candidate = Path(folder) / "valid.exe"
            candidate.write_bytes(self._minimal_pe32_plus_image())
            native_compiler._verify_windows_pe32_plus(candidate)

    def test_windows_target_requires_exe_extension(self) -> None:
        with self.assertRaisesRegex(ValueError, "ending in .exe"):
            build_executable("emit 42\n", "program.bin", target="windows-x64")

    def test_windows_target_build_verifies_pe_output_and_links_statically(self) -> None:
        image = self._minimal_pe32_plus_image()

        def fake_compiler(command, **kwargs):
            Path(command[-1]).write_bytes(image)
            return subprocess.CompletedProcess(command, 0, "", "")

        with tempfile.TemporaryDirectory(prefix="reaper-windows-aot-") as folder:
            output = Path(folder) / "program.exe"
            with patch("reaper.native_compiler.find_windows_c_compiler", return_value="x86_64-w64-mingw32-gcc"), \
                 patch("reaper.native_compiler.shutil.which", return_value="/usr/bin/cc"), \
                 patch("reaper.native_compiler.subprocess.run", side_effect=fake_compiler) as run:
                result = build_executable(
                    "emit 42\n",
                    output,
                    filename="program.rpr",
                    target="windows-x64",
                )

            self.assertEqual(result, output.resolve())
            self.assertEqual(output.read_bytes(), image)
            command = run.call_args.args[0]
            self.assertIn("-static", command)
            self.assertIn("-static-libgcc", command)
            self.assertNotIn("--target=x86_64-w64-windows-gnu", command)


if __name__ == "__main__":
    unittest.main()
