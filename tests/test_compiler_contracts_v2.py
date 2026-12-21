from __future__ import annotations

import unittest
from pathlib import Path

from reaper.runtime import Interpreter

ROOT = Path(__file__).resolve().parents[1]
CONTRACT_SOURCE = (ROOT / "selfhost" / "compiler_contracts_v2.rpr").read_text(encoding="utf-8")


class CompilerContractsV2Tests(unittest.TestCase):
    def run_contracts(self, source: str) -> list[str]:
        output: list[str] = []
        Interpreter(output=output.append).run(CONTRACT_SOURCE + "\n" + source)
        return output

    def test_type_model_accepts_nested_option_result_and_rejects_bad_array(self) -> None:
        output = self.run_contracts("""
make i64 := {kind: "primitive", name: "i64"}
make text := {kind: "primitive", name: "text"}
make option := {kind: "option", item: i64}
make result := {kind: "result", ok: option, error: text}
make good_array := {kind: "array", element: result, length: 8}
make bad_array := {kind: "array", element: result, length: -1}
emit contract_type_valid(good_array, 0)
emit contract_type_valid(bad_array, 0)
""")
        self.assertEqual(output, ["true", "false"])

    def test_source_map_and_diagnostic_envelope(self) -> None:
        output = self.run_contracts("""
make source := {
    source_id: "module.rpr",
    encoding: "utf-8",
    byte_length: 8,
    sha256: "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
}
make source_map := {schema: "reaper.source-map.v1", coordinate_unit: "utf8-byte", sources: [source]}
make diagnostic := {
    code: "RPR-E0001",
    stage: "lexer",
    severity: "error",
    message: "invalid token",
    source_id: "module.rpr",
    primary_span: {start_byte: 1, end_byte: 2}
}
make envelope := {schema: "reaper.diagnostic.v2", diagnostics: [diagnostic]}
emit contract_source_map_valid(source_map)
emit contract_diagnostic_valid(envelope)
""")
        self.assertEqual(output, ["true", "true"])

    def test_typed_ast_checks_recursive_nodes_and_byte_spans(self) -> None:
        output = self.run_contracts("""
make unit := {kind: "primitive", name: "unit"}
make child := {
    node_id: "node.literal.1",
    kind: "literal",
    span: {start_byte: 0, end_byte: 1},
    inferred_type: unit,
    binding_id: nothing,
    effects: [],
    value: 1,
    children: []
}
make root := {
    node_id: "node.module.1",
    kind: "module",
    span: {start_byte: 0, end_byte: 3},
    inferred_type: unit,
    binding_id: nothing,
    effects: [],
    children: [child]
}
make typed_ast := {
    schema: "reaper.typed-ast.v2",
    source_id: "module.rpr",
    source_map_schema: "reaper.source-map.v1",
    source_length_bytes: 3,
    root: root
}
emit contract_typed_ast_valid(typed_ast)
""")
        self.assertEqual(output, ["true"])

    def test_canonical_ir_checks_function_entry_and_terminators(self) -> None:
        output = self.run_contracts("""
make unit := {kind: "primitive", name: "unit"}
make source := {
    source_id: "module.rpr",
    sha256: "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    byte_length: 3
}
make terminator := {
    kind: "return",
    operands: [],
    successors: [],
    span: {source_id: "module.rpr", start_byte: 2, end_byte: 3}
}
make block := {block_id: "entry", parameters: [], instructions: [], terminator: terminator}
make function := {
    function_id: "fn.main",
    name: "main",
    parameters: [],
    returns: unit,
    effects: [],
    entry_block: "entry",
    blocks: [block]
}
make module := {
    schema: "reaper.canonical-ir.v2",
    module_id: "sample",
    source_manifest: [source],
    functions: [function]
}
emit contract_canonical_ir_valid(module)
""")
        self.assertEqual(output, ["true"])

    def test_bad_diagnostic_code_and_missing_entry_block_are_rejected(self) -> None:
        output = self.run_contracts("""
make diagnostic := {
    code: "E_BAD",
    stage: "parser",
    severity: "error",
    message: "bad",
    source_id: "module.rpr",
    primary_span: {start_byte: 0, end_byte: 0}
}
make envelope := {schema: "reaper.diagnostic.v2", diagnostics: [diagnostic]}
make unit := {kind: "primitive", name: "unit"}
make terminator := {
    kind: "return",
    operands: [],
    successors: [],
    span: {source_id: "module.rpr", start_byte: 0, end_byte: 0}
}
make block := {block_id: "entry", parameters: [], instructions: [], terminator: terminator}
make function := {
    function_id: "fn.main",
    name: "main",
    parameters: [],
    returns: unit,
    effects: [],
    entry_block: "missing",
    blocks: [block]
}
make source := {
    source_id: "module.rpr",
    sha256: "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc",
    byte_length: 0
}
make module := {schema: "reaper.canonical-ir.v2", module_id: "bad", source_manifest: [source], functions: [function]}
emit contract_diagnostic_valid(envelope)
emit contract_canonical_ir_valid(module)
""")
        self.assertEqual(output, ["false", "false"])


if __name__ == "__main__":
    unittest.main()
