from __future__ import annotations

import json
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class ProjectTreeSymbolContractTests(unittest.TestCase):
    def test_schema_separates_nodes_symbols_and_references(self) -> None:
        schema = json.loads((ROOT / "schemas" / "project-tree-symbol-map.v1.schema.json").read_text(encoding="utf-8"))
        self.assertEqual(schema["properties"]["schema"]["const"], "vhs.project-tree-symbol-map.v1")
        required = set(schema["required"])
        self.assertTrue({"nodes", "symbols", "references"} <= required)
        self.assertEqual(schema["properties"]["pointer_policy"]["const"],
                         "logical references only; raw memory and device addresses are forbidden")

    def test_node_and_reference_types_are_versioned(self) -> None:
        schema = json.loads((ROOT / "schemas" / "project-tree-symbol-map.v1.schema.json").read_text(encoding="utf-8"))
        node_kinds = schema["properties"]["nodes"]["items"]["properties"]["kind"]["enum"]
        reference_kinds = schema["properties"]["references"]["items"]["properties"]["kind"]["enum"]
        self.assertIn("directory", node_kinds)
        self.assertIn("source_file", node_kinds)
        self.assertIn("uses_abi", reference_kinds)
        self.assertIn("consumes_schema", reference_kinds)
        path_pattern = re.compile(
            schema["properties"]["nodes"]["items"]["properties"]["path"]["pattern"]
        )
        self.assertIsNotNone(path_pattern.fullmatch("src/compiler.rpr"))
        for invalid in ("/absolute/file", "src//file", "src/", "src/../file", "src/./file"):
            with self.subTest(path=invalid):
                self.assertIsNone(path_pattern.fullmatch(invalid))


if __name__ == "__main__":
    unittest.main()
