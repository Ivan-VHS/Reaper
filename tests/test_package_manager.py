from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
import zipfile
from pathlib import Path

from reaper.package_manager import (
    LOCK_NAME,
    MANIFEST_NAME,
    PackageError,
    inspect_project,
    install_archive,
    lock_project,
    main,
    pack_project,
    verify_archive,
    verify_project,
    _tree_digest,
)


def write_package(
    root: Path,
    name: str,
    version: str,
    *,
    dependencies: dict[str, str] | None = None,
    source: str = "emit 42\n",
) -> Path:
    (root / "src").mkdir(parents=True, exist_ok=True)
    (root / "src" / "main.rpr").write_text(source, encoding="utf-8")
    (root / "README.md").write_text(f"{name}\n", encoding="utf-8")
    manifest = {
        "schema": "reaper.package.v1",
        "name": name,
        "version": version,
        "edition": "1.0",
        "entry": "src/main.rpr",
        "files": ["README.md", "src/main.rpr"],
        "dependencies": {
            dep_name: {"path": relative}
            for dep_name, relative in sorted((dependencies or {}).items())
        },
    }
    (root / MANIFEST_NAME).write_text(
        json.dumps(manifest, ensure_ascii=False, sort_keys=True, separators=(",", ":")),
        encoding="utf-8",
    )
    return root


class ReaperPackageManagerTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory(prefix="reaper-package-test-")
        self.workspace = Path(self.temporary.name)
        self.root = write_package(
            self.workspace / "app", "demo-app", "1.0.0",
            dependencies={"math-kit": "../math-kit"},
        )
        self.math = write_package(
            self.workspace / "math-kit", "math-kit", "2.1.0",
            dependencies={"text-kit": "../text-kit"},
            source="emit 6 * 7\n",
        )
        self.text = write_package(
            self.workspace / "text-kit", "text-kit", "3.0.0",
            source='emit "ready"\n',
        )

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_lock_resolves_transitive_local_dependencies_deterministically(self) -> None:
        first = lock_project(self.root)
        stored = (self.root / LOCK_NAME).read_bytes()
        second = lock_project(self.root)
        self.assertEqual(first, second)
        self.assertEqual(stored, (self.root / LOCK_NAME).read_bytes())
        self.assertEqual([item["name"] for item in first["packages"]], ["math-kit", "text-kit"])
        self.assertEqual(
            [(edge["from"], edge["to"]) for edge in first["edges"]],
            [("demo-app", "math-kit"), ("math-kit", "text-kit")],
        )
        project, lock, packages = verify_project(self.root)
        self.assertEqual(project.manifest["name"], "demo-app")
        self.assertEqual(lock, first)
        self.assertEqual(set(packages), {"math-kit", "text-kit"})

    def test_reproducible_bundle_contains_pinned_transitive_sources(self) -> None:
        lock_project(self.root)
        first = self.workspace / "first.rpk"
        second = self.workspace / "second.rpk"
        result_a = pack_project(self.root, first)
        result_b = pack_project(self.root, second)
        self.assertEqual(first.read_bytes(), second.read_bytes())
        self.assertEqual(result_a["archive_sha256"], result_b["archive_sha256"])
        verified = verify_archive(first)
        self.assertEqual(verified["manifest"]["name"], "demo-app")
        self.assertIn(".reaper/packages/math-kit/2.1.0/src/main.rpr", verified["payload"])
        self.assertIn(".reaper/packages/text-kit/3.0.0/src/main.rpr", verified["payload"])

    def test_install_is_atomic_content_addressed_and_idempotent(self) -> None:
        lock_project(self.root)
        archive = self.workspace / "demo.rpk"
        pack_project(self.root, archive)
        cache = self.workspace / "cache"
        first = install_archive(archive, cache)
        second = install_archive(archive, cache)
        self.assertTrue(first["installed"])
        self.assertFalse(first["reused"])
        self.assertFalse(second["installed"])
        self.assertTrue(second["reused"])
        destination = Path(first["path"])
        self.assertTrue((destination / "src" / "main.rpr").is_file())
        self.assertTrue((destination / ".reaper/packages/math-kit/2.1.0/src/main.rpr").is_file())
        self.assertTrue((destination / ".reaper/packages/text-kit/3.0.0/src/main.rpr").is_file())
        self.assertEqual(inspect_project(destination).tree_sha256, first["tree_sha256"])

    def test_package_tree_hash_matches_the_c17_golden_vector(self) -> None:
        self.assertEqual(
            _tree_digest([
                ("README.md", "a74cd37a09f1e5448ff36545b6456326d30677a982dec9ee346eda3e4bcd82c1"),
                ("src/main.rpr", "1e8234df7fabdf9c2655443d415f5ee5378774d42c253ecabd901142d581d256"),
            ]),
            "9ddb1c663588a6b2962a4ca3632d2ca139365662d674e293329f89c3a291845c",
        )

    def test_source_change_invalidates_existing_lock(self) -> None:
        lock_project(self.root)
        (self.root / "README.md").write_text("changed\n", encoding="utf-8")
        with self.assertRaisesRegex(PackageError, "lockfile is stale"):
            verify_project(self.root)

    def test_dependency_cycle_is_rejected(self) -> None:
        write_package(
            self.workspace / "text-kit", "text-kit", "3.0.0",
            dependencies={"demo-app": "../app"},
        )
        with self.assertRaisesRegex(PackageError, "dependency cycle"):
            lock_project(self.root)

    def test_missing_dependency_and_name_mismatch_are_rejected(self) -> None:
        write_package(self.root, "demo-app", "1.0.0", dependencies={"missing": "../missing"})
        with self.assertRaisesRegex(PackageError, "cannot be resolved"):
            lock_project(self.root)
        write_package(self.root, "demo-app", "1.0.0", dependencies={"wrong-name": "../math-kit"})
        with self.assertRaisesRegex(PackageError, "name mismatch"):
            lock_project(self.root)

    def test_manifest_rejects_traversal_and_noncanonical_semver(self) -> None:
        raw = json.loads((self.root / MANIFEST_NAME).read_text(encoding="utf-8"))
        raw["files"][0] = "../outside.txt"
        (self.root / MANIFEST_NAME).write_text(json.dumps(raw), encoding="utf-8")
        with self.assertRaisesRegex(PackageError, "unsafe segment"):
            inspect_project(self.root)
        raw["files"] = ["README.md", "src/main.rpr"]
        raw["version"] = "01.0.0"
        (self.root / MANIFEST_NAME).write_text(json.dumps(raw), encoding="utf-8")
        with self.assertRaisesRegex(PackageError, "strict numeric SemVer"):
            inspect_project(self.root)

    def test_duplicate_manifest_keys_are_rejected(self) -> None:
        (self.root / MANIFEST_NAME).write_text(
            '{"schema":"reaper.package.v1","schema":"reaper.package.v1"}',
            encoding="utf-8",
        )
        with self.assertRaisesRegex(PackageError, "duplicate JSON"):
            inspect_project(self.root)

    def test_archive_rejects_zip_slip_and_content_tampering(self) -> None:
        lock_project(self.root)
        archive_path = self.workspace / "good.rpk"
        pack_project(self.root, archive_path)
        malicious = self.workspace / "malicious.rpk"
        with zipfile.ZipFile(archive_path, "r") as original, zipfile.ZipFile(malicious, "w") as changed:
            for item in original.infolist():
                changed.writestr(item, original.read(item))
            changed.writestr("../outside.txt", b"not allowed")
        with self.assertRaises(PackageError):
            verify_archive(malicious)

        tampered = self.workspace / "tampered.rpk"
        with zipfile.ZipFile(archive_path, "r") as original, zipfile.ZipFile(tampered, "w") as changed:
            for item in original.infolist():
                body = original.read(item)
                if item.filename == "src/main.rpr":
                    body = b"emit 999\n"
                changed.writestr(item, body)
        with self.assertRaisesRegex(PackageError, "content hash mismatch"):
            verify_archive(tampered)

    def test_cli_lock_and_verify_emit_machine_readable_reports(self) -> None:
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(main(["lock", str(self.root)]), 0)
            self.assertEqual(main(["verify", str(self.root)]), 0)
        reports = output.getvalue().strip().split("\n}\n")
        self.assertIn('"locked": true', reports[0])
        self.assertIn('"verified": true', output.getvalue())


if __name__ == "__main__":
    unittest.main()
