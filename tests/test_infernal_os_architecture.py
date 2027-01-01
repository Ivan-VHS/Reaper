import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONTRACT_PATH = ROOT / ".architecture" / "infernal-os-domain.v1.json"
SCHEMA_PATH = ROOT / ".architecture" / "infernal-os-domain.v1.schema.json"


class InfernalOsArchitectureContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.contract = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))

    def test_contract_and_schema_identity(self):
        self.assertEqual(self.contract["schema"], "ivan-vhs.infernal-os-domain.v1")
        self.assertEqual(self.contract["version"], 1)
        self.assertEqual(self.schema["$schema"], "https://json-schema.org/draft/2020-12/schema")
        self.assertEqual(self.schema["properties"]["schema"]["const"], self.contract["schema"])

    def test_module_dependencies_reference_existing_modules(self):
        modules = self.contract["module_layout"]
        ids = [module["id"] for module in modules]
        self.assertEqual(len(ids), len(set(ids)))
        known = set(ids)
        for module in modules:
            self.assertNotIn(module["id"], module["depends_on"])
            self.assertTrue(set(module["depends_on"]).issubset(known))
            self.assertTrue(module["path"].startswith(("domains/infernal_os/", "applications/infernal-console/")))

    def test_module_dependency_graph_is_acyclic(self):
        modules = {module["id"]: module["depends_on"] for module in self.contract["module_layout"]}
        visiting = set()
        visited = set()

        def visit(node):
            if node in visiting:
                self.fail(f"dependency cycle includes {node}")
            if node in visited:
                return
            visiting.add(node)
            for dependency in modules[node]:
                visit(dependency)
            visiting.remove(node)
            visited.add(node)

        for module_id in modules:
            visit(module_id)

    def test_lifecycle_transitions_are_well_formed_and_terminal_states_are_closed(self):
        lifecycle = self.contract["lifecycle"]
        states = set(lifecycle["states"])
        terminal = set(lifecycle["terminal_states"])
        self.assertIn(lifecycle["initial_state"], states)
        self.assertTrue(terminal.issubset(states))
        seen = set()
        for transition in lifecycle["transitions"]:
            self.assertIn(transition["from"], states)
            self.assertIn(transition["to"], states)
            self.assertNotIn(transition["from"], terminal)
            key = (transition["from"], transition["event"])
            self.assertNotIn(key, seen)
            seen.add(key)
        self.assertIn("sealed", terminal)

    def test_privileged_ownership_and_abi_boundaries_are_explicit(self):
        ownership = self.contract["ownership"]
        boundary = self.contract["runtime_boundary"]
        self.assertEqual(ownership["language_and_domain_policy"], "Reaper")
        self.assertEqual(ownership["privileged_system_services"], "DuckOS")
        self.assertEqual(boundary["freestanding_duckos_kernel"], "unsupported")
        self.assertFalse(boundary["dabi64_is_syscall_dispatcher"])
        self.assertFalse(boundary["executable_system_service_handlers_registered"])
        self.assertEqual(boundary["system_service_abi"], "ivan-vhs.duckos-system-services.v1")

    def test_uploaded_rust_like_sample_is_not_advertised_as_reaper_source(self):
        source = self.contract["source_compatibility"]
        self.assertEqual(source["source_language"], "Reaper")
        self.assertEqual(source["uploaded_sample_status"], "non_conforming_proposal")
        self.assertFalse(source["checked_in_as_runnable_example"])
        self.assertTrue(source["fail_closed_on_unsupported_features"])

    def test_untrusted_flags_cannot_become_capabilities(self):
        forbidden = set(self.contract["forbidden_authority_patterns"])
        self.assertIn("caller_controlled_root_access", forbidden)
        self.assertIn("skip_verify", forbidden)
        self.assertNotIn("root_access", self.contract["capabilities"])
        self.assertNotIn("skip_verify", self.contract["capabilities"])

    def test_algorithm_cardinality_and_calibration_are_explicit_gates(self):
        analysis = self.contract["algorithm_contracts"]["water_analysis"]
        self.assertEqual(analysis["submitted_algorithm"], "sum-v1")
        self.assertIn("sample_cardinality", analysis["required_before_execution"])
        self.assertIn("threshold_calibration_source", analysis["required_before_execution"])


if __name__ == "__main__":
    unittest.main()
