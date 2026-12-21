import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts" / "ecosystem"))
from validate_manifest import validate_manifest


RUNTIME_SHA = "078861783000f4c5cf943b208faf6ad43679e757"
CHILD_SHA = "23cad0463a3c4c4d7d97dacf911fb64e88f3d629"


def valid_manifest():
    return {
        "schema_version": "ivan-vhs.ecosystem-manifest.v1",
        "ecosystem_id": "ivan-vhs.product-ecosystem",
        "ecosystem_version": "1.0.0",
        "release_train": "saas-backend-v1",
        "runtime_contract": "rforge.saas-control-plane.v1",
        "design_system": {
            "name": "MORA", "version": 3,
            "manifest": "Future Dirty Swag & Uptown Bounce 2026"
        },
        "iconography": {"name": "MORA", "version": 1, "sprite": "assets/identity/mora-icons.svg"},
        "runtime": {"repository": "Ivan-VHS/Reaper", "ref": RUNTIME_SHA},
        "release_policy": {
            "channel": "preview",
            "require_all_components": True,
            "allow_mutable_refs": False,
            "auto_publish": False,
            "required_gates": ["manifest-validation", "component-policy-tests"]
        },
        "components": [
            {
                "id": "reaper.control-plane", "repository": "Ivan-VHS/Reaper", "ref": "self",
                "component_version": "1.0.0", "compatibility_profile": "rforge.saas-control-plane.v1",
                "descriptor": ".ecosystem/component.json", "contract_file": "contract.rpr",
                "test_file": "contract_tests.rpr", "workflow_file": ".github/workflows/reaper.yml",
                "theme_file": "mora/theme.json", "design_system_version": 3,
                "icon_sprite": "assets/identity/mora-icons.svg", "iconography_version": 1,
                "requires": [], "release_channel": "preview", "pass_marker": "REAPER:PASS", "engine": "default"
            },
            {
                "id": "pytyliki.compute-policy", "repository": "Ivan-VHS/Pytyliki", "ref": CHILD_SHA,
                "component_version": "1.0.0", "compatibility_profile": "rforge.saas-control-plane.v1",
                "descriptor": ".ecosystem/component.json", "contract_file": "compute.rpr",
                "test_file": "compute_tests.rpr", "workflow_file": ".github/workflows/compute.yml",
                "theme_file": "mora/theme.json", "design_system_version": 3,
                "icon_sprite": "assets/identity/mora-icons.svg", "iconography_version": 1,
                "requires": ["reaper.control-plane"], "release_channel": "preview",
                "pass_marker": "PYTYLIKI:PASS", "engine": "vm"
            }
        ]
    }


class ManifestValidationTests(unittest.TestCase):
    def test_valid_manifest_is_accepted(self):
        self.assertEqual(validate_manifest(valid_manifest()), [])

    def test_mutable_branch_ref_is_rejected(self):
        manifest = valid_manifest()
        manifest["components"][1]["ref"] = "main"
        self.assertTrue(any("immutable commit SHA" in error for error in validate_manifest(manifest)))

    def test_mora_design_system_version_is_mandatory(self):
        manifest = valid_manifest()
        manifest["components"][1]["design_system_version"] = 2
        self.assertTrue(any("MORA v3" in error for error in validate_manifest(manifest)))

    def test_iconography_version_is_mandatory(self):
        manifest = valid_manifest()
        manifest["components"][1]["iconography_version"] = 0
        self.assertTrue(any("iconography v1" in error for error in validate_manifest(manifest)))

    def test_duplicate_component_id_is_rejected(self):
        manifest = valid_manifest()
        manifest["components"][1]["id"] = manifest["components"][0]["id"]
        self.assertTrue(any("duplicate component id" in error for error in validate_manifest(manifest)))

    def test_unknown_dependency_is_rejected(self):
        manifest = valid_manifest()
        manifest["components"][1]["requires"] = ["not-a-component"]
        self.assertTrue(any("unknown component" in error for error in validate_manifest(manifest)))

    def test_dependency_cycle_is_rejected(self):
        manifest = valid_manifest()
        manifest["components"][0]["requires"] = ["pytyliki.compute-policy"]
        self.assertTrue(any("dependency cycle" in error for error in validate_manifest(manifest)))


if __name__ == "__main__":
    unittest.main()
