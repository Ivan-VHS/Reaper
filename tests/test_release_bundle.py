from __future__ import annotations
import json
import tempfile
import unittest
from pathlib import Path
from tools.release_bundle import BundleError, create_bundle, verify_bundle

COMMIT = "a" * 40

class ReleaseBundleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "app").mkdir()
        (self.root / "app" / "tool.exe").write_bytes(b"portable executable payload")
        (self.root / "README.txt").write_text("Install instructions\n", encoding="utf-8")

    def tearDown(self):
        self.temp.cleanup()

    def create(self):
        return create_bundle(self.root, repository="Ivan-VHS/Reaper", version="v1.2.3",
            source_ref="refs/tags/v1.2.3", source_commit=COMMIT, platform="windows-x64")

    def test_creates_manifest_and_complete_checksums(self):
        manifest = self.create()
        self.assertEqual(manifest["schema"], "ivhs.release-bundle.v1")
        self.assertEqual(len(manifest["artifacts"]), 2)
        verified = verify_bundle(self.root)
        self.assertEqual(verified["source_commit"], COMMIT)
        checksums = (self.root / "SHA256SUMS.txt").read_text()
        self.assertIn("RELEASE-MANIFEST.json", checksums)
        self.assertIn("app/tool.exe", checksums)

    def test_detects_tampered_binary(self):
        self.create()
        (self.root / "app" / "tool.exe").write_bytes(b"tampered")
        with self.assertRaisesRegex(BundleError, "size mismatch|SHA-256 mismatch"):
            verify_bundle(self.root)

    def test_detects_unlisted_file(self):
        self.create()
        (self.root / "extra.dll").write_bytes(b"unlisted")
        with self.assertRaisesRegex(BundleError, "inventory mismatch"):
            verify_bundle(self.root)

    def test_rejects_empty_package(self):
        empty = self.root / "empty"
        empty.mkdir()
        with self.assertRaisesRegex(BundleError, "no non-empty payload"):
            create_bundle(empty, repository="Ivan-VHS/Reaper", version="v1.2.3",
                source_ref="refs/heads/main", source_commit=COMMIT, platform="linux-x86_64")

    def test_rejects_bad_version(self):
        with self.assertRaisesRegex(BundleError, "semantic version"):
            create_bundle(self.root, repository="Ivan-VHS/Reaper", version="latest",
                source_ref="refs/heads/main", source_commit=COMMIT, platform="windows-x64")

    def test_rejects_symlinks(self):
        link = self.root / "escape"
        try:
            link.symlink_to(self.root / "README.txt")
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are unavailable on this runner")
        with self.assertRaisesRegex(BundleError, "symbolic links"):
            self.create()

    def test_rejects_manifest_payload_drift(self):
        self.create()
        data = json.loads((self.root / "RELEASE-MANIFEST.json").read_text())
        data["artifacts"][0]["path"] = "../outside.exe"
        (self.root / "RELEASE-MANIFEST.json").write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaises(BundleError):
            verify_bundle(self.root)

if __name__ == "__main__":
    unittest.main()
