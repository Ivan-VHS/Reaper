from __future__ import annotations

import re
import unittest
from pathlib import Path

from reaper.parser import parse
from reaper.selfhost_compiler import _COMPILER_MODULES

ROOT = Path(__file__).resolve().parents[1]
CORE_MODULES = (
    "compiler.rpr",
    "lexer_core.rpr",
    "program_parser_core.rpr",
    "typed_ast_core.rpr",
    "ir_core.rpr",
    "optimizer_core.rpr",
)
EXPECTED_IMPORTS = {
    "compiler.rpr": (
        "lexer_core.rpr",
        "program_parser_core.rpr",
        "typed_ast_core.rpr",
        "ir_core.rpr",
        "optimizer_core.rpr",
    ),
    "lexer_core.rpr": (),
    "program_parser_core.rpr": (),
    "typed_ast_core.rpr": (),
    "ir_core.rpr": (),
    "optimizer_core.rpr": (),
}
IMPORT_LINE = re.compile(r'^\s*import\s+"([^"]+)"\s+as\s+[A-Za-z_]\w*\s*$', re.MULTILINE)


class BootstrapSubsetContractTests(unittest.TestCase):
    def test_python_host_module_list_matches_reaper_inventory(self) -> None:
        self.assertEqual(tuple(_COMPILER_MODULES), CORE_MODULES)

    def test_bootstrap_import_graph_is_closed_and_acyclic(self) -> None:
        graph: dict[str, tuple[str, ...]] = {}
        for module in CORE_MODULES:
            path = ROOT / "selfhost" / module
            self.assertTrue(path.is_file(), f"missing bootstrap module: {module}")
            source = path.read_text(encoding="utf-8")
            dependencies = tuple(IMPORT_LINE.findall(source))
            self.assertEqual(dependencies, EXPECTED_IMPORTS[module], module)
            self.assertTrue(
                all(dependency in CORE_MODULES for dependency in dependencies),
                f"non-core dependency found in {module}",
            )
            graph[module] = dependencies

        visiting: set[str] = set()
        visited: set[str] = set()

        def visit(module: str) -> None:
            self.assertNotIn(module, visiting, f"bootstrap import cycle through {module}")
            if module in visited:
                return
            visiting.add(module)
            for dependency in graph[module]:
                visit(dependency)
            visiting.remove(module)
            visited.add(module)

        for module in CORE_MODULES:
            visit(module)
        self.assertEqual(visited, set(CORE_MODULES))

    def test_every_canonical_bootstrap_module_parses(self) -> None:
        for module in CORE_MODULES:
            source = (ROOT / "selfhost" / module).read_text(encoding="utf-8")
            with self.subTest(module=module):
                parse(source, f"selfhost/{module}")

    def test_bootstrap_builtin_inventory_matches_the_reference_runtime(self) -> None:
        runtime = (ROOT / "reaper" / "runtime.py").read_text(encoding="utf-8")
        source = "\n".join(
            (ROOT / "selfhost" / module).read_text(encoding="utf-8")
            for module in CORE_MODULES
        )
        for builtin in ("size", "push", "token_is_reserved"):
            with self.subTest(builtin=builtin):
                self.assertRegex(runtime, rf'register\("{builtin}",')
                self.assertRegex(source, rf"\b{builtin}\s*\(")
        self.assertRegex(runtime, r'register\("assert",')


if __name__ == "__main__":
    unittest.main()
