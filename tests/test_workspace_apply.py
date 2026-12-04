from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from reaper.apps.common import ApplicationInputError
from reaper.apps.application_forge import run as forge
from reaper.apps.workspace_apply import run as apply_scaffold


def request():
    return {
        "task": "scaffold",
        "project": {
            "id": "visual-workbench",
            "name": "Visual Workbench",
            "domain": "visual",
            "version": "0.1.0",
            "targets": ["linux-x86_64"],
        },
        "requirements": [{
            "id": "svg-export",
            "title": "Export safe SVG assets",
            "description": "Create deterministic escaped SVG output.",
            "capability_id": "visual.svg-primitives",
            "acceptance": ["Produces valid SVG", "Escapes untrusted text"],
        }],
        "inventory": {},
    }


class WorkspaceApplyTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.scaffold = forge(request())
        self.approval = {
            "approved": True,
            "plan_id": self.scaffold["plan"]["plan_id"],
            "approved_by": "local-operator",
            "approved_at_utc": "2026-12-05T12:00:00Z",
            "scope": "create-only",
            "acknowledged_risks": True,
        }

    def tearDown(self):
        self.temp.cleanup()

    def invoke(self, *, scaffold=None, approval=None, root=None):
        return apply_scaffold({
            "workspace_root": str(root or self.root),
            "scaffold": scaffold or self.scaffold,
            "approval": approval or self.approval,
        })

    def test_materializes_verified_scaffold_files_after_explicit_approval(self):
        result = self.invoke()
        self.assertEqual(result["schema"], "reaper.application-forge.workspace-application.v1")
        self.assertGreater(result["created_file_count"], 0)
        self.assertTrue(result["execution_policy"]["files_written"])
        self.assertFalse(result["execution_policy"]["processes_started"])
        for row in result["files"]:
            path = self.root / row["path"]
            self.assertTrue(path.is_file())
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), row["sha256"])

    def test_create_only_never_overwrites_existing_files(self):
        first = self.invoke()
        existing = self.root / first["files"][0]["path"]
        before = existing.read_bytes()
        with self.assertRaisesRegex(ApplicationInputError, "refuses existing path"):
            self.invoke()
        self.assertEqual(existing.read_bytes(), before)

    def test_rejects_unapproved_or_plan_mismatched_writes(self):
        bad = dict(self.approval, approved=False)
        with self.assertRaisesRegex(ApplicationInputError, "explicit approval"):
            self.invoke(approval=bad)
        bad = dict(self.approval, plan_id="0" * 24)
        with self.assertRaisesRegex(ApplicationInputError, "does not match"):
            self.invoke(approval=bad)

    def test_rejects_hash_tampering_path_traversal_and_reserved_metadata(self):
        bad_scaffold = dict(self.scaffold)
        bad_scaffold["files"] = [dict(self.scaffold["files"][0], content="tampered")]
        with self.assertRaisesRegex(ApplicationInputError, "hash mismatch"):
            self.invoke(scaffold=bad_scaffold)
        bad_scaffold = dict(self.scaffold)
        bad_scaffold["files"] = [{
            "path": "../outside.txt", "content": "bad",
            "sha256": hashlib.sha256(b"bad").hexdigest(),
        }]
        with self.assertRaisesRegex(ApplicationInputError, "unsafe"):
            self.invoke(scaffold=bad_scaffold)
        bad_scaffold["files"] = [{
            "path": ".git/config", "content": "bad",
            "sha256": hashlib.sha256(b"bad").hexdigest(),
        }]
        with self.assertRaisesRegex(ApplicationInputError, "metadata"):
            self.invoke(scaffold=bad_scaffold)

    def test_rejects_symlinked_parent_and_non_directory_root(self):
        outside = self.root / "outside"
        outside.mkdir()
        link = self.root / "linked"
        try:
            link.symlink_to(outside, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("symlink creation is unavailable")
        bad_scaffold = dict(self.scaffold)
        original = self.scaffold["files"][0]
        bad_scaffold["files"] = [dict(original, path="linked/escaped.txt")]
        with self.assertRaisesRegex(ApplicationInputError, "symbolic link"):
            self.invoke(scaffold=bad_scaffold)
        with self.assertRaises(ApplicationInputError):
            self.invoke(root=outside / "missing")

    def test_approval_is_explicitly_unverified_and_does_not_execute_code(self):
        result = self.invoke()
        self.assertFalse(result["approval"]["cryptographic_identity_verified"])
        self.assertFalse(result["execution_policy"]["tests_executed"])
        self.assertFalse(result["execution_policy"]["network_accessed"])
        self.assertFalse(result["execution_policy"]["arbitrary_commands_executed"])


if __name__ == "__main__":
    unittest.main()
