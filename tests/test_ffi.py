from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.ffi import CAbiLibrary, FfiError


class FakeFunction:
    def __init__(self, callback):
        self.callback = callback
        self.argtypes = None
        self.restype = None

    def __call__(self, *arguments):
        return self.callback(*arguments)


class FakeLibrary:
    def __init__(self):
        self.take_i8 = FakeFunction(lambda value: value)
        self.take_bool = FakeFunction(lambda value: int(value))
        self.take_float = FakeFunction(lambda value: value)
        self.take_text = FakeFunction(lambda value: value)
        self.return_text = FakeFunction(lambda: "Ivan-VHS".encode("utf-8"))
        self.return_invalid_text = FakeFunction(lambda: b"\xff")


class CAbiMarshallingTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.path = Path(self.directory.name) / "libfixture.so"
        self.path.touch()
        self.fake = FakeLibrary()
        self.loader = patch("reaper.ffi.ctypes.CDLL", return_value=self.fake)
        self.loader.start()
        self.addCleanup(self.loader.stop)
        self.addCleanup(self.directory.cleanup)
        self.library = CAbiLibrary(str(self.path))
        self.addCleanup(self.library.close)

    def test_integer_arguments_are_width_checked(self):
        function = self.library.bind("take_i8", "i32", "i8")
        self.assertEqual(function(-128), -128)
        self.assertEqual(function(127), 127)
        with self.assertRaisesRegex(FfiError, "outside"):
            function(128)
        with self.assertRaisesRegex(FfiError, "outside"):
            function(-129)
        with self.assertRaisesRegex(FfiError, "not bool"):
            function(True)

    def test_boolean_arguments_require_actual_booleans(self):
        function = self.library.bind("take_bool", "i32", "bool")
        self.assertEqual(function(True), 1)
        self.assertEqual(function(False), 0)
        with self.assertRaisesRegex(FfiError, "must be bool"):
            function(1)

    def test_floating_arguments_must_be_finite_and_representable(self):
        function = self.library.bind("take_float", "f64", "f32")
        self.assertAlmostEqual(function(1.25), 1.25)
        for value in (float("nan"), float("inf"), float("-inf")):
            with self.subTest(value=value):
                with self.assertRaisesRegex(FfiError, "finite"):
                    function(value)
        with self.assertRaisesRegex(FfiError, "finite range"):
            function(1e100)

    def test_c_strings_are_utf8_and_cannot_contain_nul(self):
        function = self.library.bind("take_text", "cstr", "cstr")
        self.assertEqual(function("Привіт"), "Привіт".encode("utf-8"))
        self.assertEqual(function(b"plain"), b"plain")
        with self.assertRaisesRegex(FfiError, "NUL"):
            function("before\0after")
        with self.assertRaisesRegex(FfiError, "NUL"):
            function(b"before\0after")

    def test_c_string_results_are_decoded_strictly(self):
        self.assertEqual(self.library.bind("return_text", "cstr")(), "Ivan-VHS")
        with self.assertRaisesRegex(FfiError, "invalid UTF-8"):
            self.library.bind("return_invalid_text", "cstr")()

    def test_symbol_and_signature_syntax_is_strict(self):
        for symbol in ("bad-name", "name with spaces", "имя", "9starts_with_digit"):
            with self.subTest(symbol=symbol):
                with self.assertRaisesRegex(FfiError, "ASCII C identifier"):
                    self.library.bind(symbol, "i32")
        with self.assertRaisesRegex(FfiError, "empty entry"):
            self.library.bind("take_i8", "i32", "i8,,u8")
        with self.assertRaisesRegex(FfiError, "unsupported C ABI argument"):
            self.library.bind("take_i8", "i32", "void")
        with self.assertRaisesRegex(FfiError, "unsupported C ABI return"):
            self.library.bind("take_i8", "unknown")

    def test_logical_close_invalidates_existing_bindings(self):
        function = self.library.bind("take_i8", "i32", "i8")
        self.library.close()
        with self.assertRaisesRegex(FfiError, "closed"):
            function(1)


if __name__ == "__main__":
    unittest.main()
