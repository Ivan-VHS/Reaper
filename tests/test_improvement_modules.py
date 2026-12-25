from __future__ import annotations
import json
from pathlib import Path
import unittest
from reaper.backend_conformance import check_backend_compatibility, extract_required_features, validate_registry
from reaper.diagnostic_contract import DiagnosticContractError, audit_registered_diagnostics, validate_catalogue, validate_diagnostic
from reaper.pipeline_trace import PipelineTraceBuffer, PipelineTraceError

ROOT = Path(__file__).resolve().parents[1]

class FakeNode:
    def __init__(self, kind, value=None, children=None):
        self.kind, self.value, self.children = kind, value, children or []

class BackendConformanceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.registry = validate_registry(json.loads((ROOT / "reaper/backend_capabilities.v1.json").read_text(encoding="utf-8")))
    def test_python_reference_has_evidence(self):
        report = check_backend_compatibility(["frontend.lexer-parser"], "python-reference", self.registry)
        self.assertTrue(report.ok)
    def test_native_partial_is_blocked_in_strict_mode(self):
        strict = check_backend_compatibility(["compiler.native-c17-limited"], "native-c17", self.registry)
        relaxed = check_backend_compatibility(["compiler.native-c17-limited"], "native-c17", self.registry, strict=False)
        self.assertFalse(strict.ok)
        self.assertTrue(relaxed.ok)
    def test_unknown_feature_fails_closed(self):
        report = check_backend_compatibility(["not.registered"], "native-c17", self.registry)
        self.assertFalse(report.ok)
        self.assertEqual(report.decisions[0].status, "unknown")
    def test_ast_extraction_matches_feature_matrix(self):
        tree = FakeNode("program", children=[FakeNode("binary", "::", [FakeNode("name", "items"), FakeNode("call", children=[FakeNode("name", "sum")])])])
        features = extract_required_features(tree)
        report = check_backend_compatibility(features, "python-reference", self.registry)
        self.assertTrue(report.ok, report.as_dict())

class DiagnosticContractTests(unittest.TestCase):
    def test_existing_namespaced_families_are_valid(self):
        for code in ("RPR-E0001","RPR-EFF0001","RPR-O0001","RPR-V2-0010","RPR-IMP-0001","RPR-FWK-010-F01"):
            validate_diagnostic({"code":code,"severity":"error","message":"bad input","stage":"compiler"})
    def test_invalid_code_and_span_are_rejected(self):
        with self.assertRaises(DiagnosticContractError):
            validate_diagnostic({"code":"RPR-EFF","severity":"error","message":"x","stage":"parser"})
        with self.assertRaises(DiagnosticContractError):
            validate_diagnostic({"code":"RPR-E0001","severity":"error","message":"x","stage":"parser","span":{"start":9,"end":2}})
    def test_catalogue_rejects_duplicate_code(self):
        item = {"code":"RPR-E0001","severity":"error","message":"bad input","stage":"lexer"}
        with self.assertRaises(DiagnosticContractError):
            validate_catalogue([item,item])
    def test_repository_catalogue_is_family_compatible(self):
        self.assertTrue(audit_registered_diagnostics("en"))

class PipelineTraceTests(unittest.TestCase):
    def test_bounded_ring_redacts_secrets_before_storage(self):
        trace = PipelineTraceBuffer(max_events=2)
        trace.observe("main:1:1:map","map",{"api_token":"secret-value","items":[1,2]},[2,4])
        trace.observe("main:2:1:sum","sum",[2,4],6)
        trace.observe("main:3:1:text","text",6,"done")
        snapshot = trace.snapshot()
        self.assertEqual(len(snapshot["events"]),2)
        self.assertTrue(snapshot["truncated"])
        self.assertNotIn("secret-value",json.dumps(snapshot))
        self.assertEqual(snapshot["events"][0]["stage_name"],"sum")
    def test_snapshot_limits_are_checked(self):
        trace = PipelineTraceBuffer()
        with self.assertRaises(PipelineTraceError):
            trace.snapshot(after_sequence=-1)
        with self.assertRaises(PipelineTraceError):
            trace.snapshot(limit=201)

if __name__ == "__main__":
    unittest.main()
