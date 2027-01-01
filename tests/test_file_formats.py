from __future__ import annotations

import unittest

from reaper import Interpreter
from reaper.typecheck import check_source
from reaper.file_formats import (
    classify_file,
    file_backend,
    file_format,
    file_format_registry,
    file_is_artifact,
    file_is_generated,
    file_is_secret,
    file_is_test,
    file_is_text,
    file_kind,
)


class FileFormatRegistryTests(unittest.TestCase):
    def test_compound_suffixes_take_precedence(self) -> None:
        self.assertEqual(classify_file("types.d.ts").format_id, "typescript.declaration")
        self.assertEqual(classify_file("api.openapi.yaml").format_id, "openapi.yaml")
        self.assertEqual(classify_file("schema.sjd.json").format_id, "reaper.sjd-json")

    def test_case_sensitive_preprocessed_assembly_is_distinct(self) -> None:
        self.assertEqual(classify_file("kernel.S").backend, "assembler-cpp")
        self.assertEqual(classify_file("kernel.s").backend, "assembler")

    def test_special_build_and_environment_names(self) -> None:
        self.assertEqual(file_backend("Dockerfile"), "docker")
        self.assertEqual(file_backend("Taskfile.yml"), "task")
        self.assertEqual(file_kind(".env.production"), "configuration")
        self.assertEqual(file_kind("service.custom.Dockerfile"), "build")

    def test_unknown_suffix_is_explicit_not_guessed(self) -> None:
        unknown = file_format("payload.unknown")
        self.assertFalse(unknown["known"])
        self.assertEqual(unknown["kind"], "unknown")
        self.assertEqual(file_backend("payload.unknown"), "none")

    def test_sensitive_and_generated_artifacts_are_classified(self) -> None:
        self.assertTrue(file_is_secret("cert/private.key"))
        self.assertTrue(file_is_secret("bundle.p12"))
        self.assertTrue(file_is_generated("generated/client.pb.go"))
        self.assertTrue(file_is_generated("module.lock"))
        self.assertTrue(file_is_artifact("build/obj/main.o"))
        self.assertTrue(file_is_test("tests/test_file_formats.py"))
        self.assertTrue(file_is_test("src/runtime.spec.ts"))
        self.assertTrue(file_is_text("src/main.rpr"))
        self.assertFalse(file_is_text("build/main.exe"))

    def test_registry_is_stable_and_has_unique_format_ids(self) -> None:
        registry = file_format_registry()
        extensions = [item["extension"] for item in registry]
        self.assertEqual(len(extensions), len(set(extensions)))
        self.assertGreaterEqual(len(registry), 100)

    def test_typechecker_accepts_file_metadata_builtins(self) -> None:
        source = (
            'emit file_kind("src/main.py")\n'
            'emit file_backend("src/kernel.c")\n'
            'emit file_is_secret("keys/signing.pem")\n'
            'emit file_is_test("tests/test_runtime.py")\n'
        )
        result = check_source(source, "file-formats.rpr")
        self.assertTrue(result.ok, [item.as_dict() for item in result.diagnostics])

    def test_reference_runtime_exposes_file_metadata_builtins(self) -> None:
        output: list[str] = []
        source = (
            'make source := file_format("src/kernel.c")\n'
            'emit source["backend"]\n'
            'emit file_kind("project.json")\n'
            'emit file_is_generated("generated/client.pb.go")\n'
            'emit file_is_secret("release/signing.pem")\n'
            'emit file_is_test("tests/test_runtime.py")\n'
            'emit file_format_registry() :: len()\n'
        )
        Interpreter(output=output.append).run(source)
        self.assertEqual(
            output,
            ["native-c17", "data", "True", "True", "True", str(len(file_format_registry()))],
        )


if __name__ == "__main__":
    unittest.main()
