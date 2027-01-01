from __future__ import annotations

import hashlib
import json
import stat
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

from reaper import ivhs_installer as installer


class CatalogAndHostTests(unittest.TestCase):
    def setUp(self) -> None:
        self.catalog = installer.load_catalog()

    def test_first_party_catalog_is_valid_and_unique(self) -> None:
        installer.validate_catalog(self.catalog)
        projects = self.catalog["projects"]
        self.assertGreaterEqual(len(projects), 7)
        self.assertEqual(len({item["id"] for item in projects}), len(projects))
        self.assertTrue(all(item["release_api"].startswith("https://api.github.com/repos/Ivan-VHS/") for item in projects))

    def test_host_profile_is_well_formed(self) -> None:
        host = installer.detect_host(use_native_probe=False)
        self.assertEqual(host.schema, "ivhs.host.v1")
        self.assertEqual(host.target, f"{host.os}-{host.arch}")
        self.assertGreater(host.pointer_bits, 0)
        self.assertIn(host.endianness, {"little", "big"})

    def test_architecture_aliases_are_normalised(self) -> None:
        self.assertEqual(installer._normalise_arch("AMD64"), "x86_64")
        self.assertEqual(installer._normalise_arch("arm64"), "aarch64")
        self.assertEqual(installer._normalise_arch("i686"), "x86")
        self.assertEqual(installer._normalise_arch("not-a-cpu"), "unknown")

    def test_dependency_closure_is_dependency_first(self) -> None:
        graph = {"app": ["runtime"], "runtime": ["base"], "base": []}
        self.assertEqual(installer._dependency_order(graph, ["app"]), ["base", "runtime", "app"])

    def test_dependency_cycle_and_unknown_are_rejected(self) -> None:
        with self.assertRaises(installer.InstallerError):
            installer._dependency_order({"a": ["b"], "b": ["a"]}, ["a"])
        with self.assertRaises(installer.InstallerError):
            installer._dependency_order({"a": ["missing"]}, ["a"])

    def test_catalog_rejects_duplicate_ids(self) -> None:
        broken = json.loads(json.dumps(self.catalog))
        broken["projects"].append(json.loads(json.dumps(broken["projects"][0])))
        with self.assertRaises(installer.InstallerError):
            installer.validate_catalog(broken)

    def test_standalone_zipapp_runs_catalog_cli(self) -> None:
        repository_root = Path(__file__).resolve().parents[1]
        builder = repository_root / "tools" / "build_ivhs_installer_zipapp.py"
        with tempfile.TemporaryDirectory() as temporary:
            bundle = Path(temporary) / "ivhs-installer.pyz"
            build = subprocess.run(
                [sys.executable, str(builder), "--output", str(bundle)],
                cwd=repository_root,
                check=False,
                capture_output=True,
                text=True,
                timeout=30,
            )
            self.assertEqual(build.returncode, 0, build.stderr)
            self.assertTrue(bundle.is_file())
            executed = subprocess.run(
                [sys.executable, str(bundle), "catalog", "--json"],
                cwd=repository_root,
                check=False,
                capture_output=True,
                text=True,
                timeout=30,
            )
            self.assertEqual(executed.returncode, 0, executed.stderr)
            standalone_catalog = json.loads(executed.stdout)
            self.assertEqual(len(standalone_catalog["projects"]), 7)


class ReleaseSelectionTests(unittest.TestCase):
    def setUp(self) -> None:
        catalog = installer.load_catalog()
        self.project = next(item for item in catalog["projects"] if item["id"] == "reaper-studio")
        self.asset_url = (
            "https://github.com/Ivan-VHS/Reaper/releases/download/v1.0.0/"
            "Reaper-Studio-windows-x64.zip"
        )
        self.releases = [
            {
                "id": 12001,
                "tag_name": "v1.0.0",
                "draft": False,
                "prerelease": False,
                "assets": [{
                    "name": "Reaper-Studio-windows-x64.zip",
                    "browser_download_url": self.asset_url,
                    "digest": "sha256:" + "a" * 64,
                    "size": 1234,
                }],
            },
            {
                "tag_name": "preview-1",
                "draft": False,
                "prerelease": True,
                "assets": [],
            },
        ]

    def test_stable_release_asset_is_selected(self) -> None:
        plan = installer.resolve_release(self.project, "windows-x86_64", releases=self.releases)
        self.assertTrue(plan.available)
        self.assertEqual(plan.version, "v1.0.0")
        self.assertEqual(plan.sha256, "a" * 64)
        self.assertEqual(plan.archive_format, "zip")
        self.assertEqual(plan.release_sequence, 12001)
        self.assertEqual(plan.entrypoint, "Reaper-Studio.exe")
        request = installer.build_dak_install_request(self.project, plan)
        self.assertEqual(request["schema"], "dak.ivhs.app-install-request.v1")
        self.assertEqual(request["target"], "windows-x86_64")
        self.assertEqual(request["release_sequence"], 12001)

    def test_prereleases_are_excluded_by_default(self) -> None:
        preview_only = [{
            "id": 12002,
            "tag_name": "preview-1",
            "draft": False,
            "prerelease": True,
            "assets": self.releases[0]["assets"],
        }]
        plan = installer.resolve_release(self.project, "windows-x86_64", releases=preview_only)
        self.assertFalse(plan.available)
        self.assertEqual(plan.reason, "no-stable-release")

    def test_preview_can_be_selected_explicitly(self) -> None:
        preview_only = [{
            "id": 12003,
            "tag_name": "preview-1",
            "draft": False,
            "prerelease": True,
            "assets": self.releases[0]["assets"],
        }]
        plan = installer.resolve_release(
            self.project,
            "windows-x86_64",
            include_prerelease=True,
            releases=preview_only,
        )
        self.assertTrue(plan.available)
        self.assertEqual(plan.version, "preview-1")

    def test_digest_is_mandatory(self) -> None:
        bad = json.loads(json.dumps(self.releases))
        del bad[0]["assets"][0]["digest"]
        plan = installer.resolve_release(self.project, "windows-x86_64", releases=bad)
        self.assertFalse(plan.available)
        self.assertEqual(plan.reason, "sha256-digest-unavailable")

    def test_untrusted_download_host_is_rejected(self) -> None:
        bad = json.loads(json.dumps(self.releases))
        bad[0]["assets"][0]["browser_download_url"] = "https://evil.example/package.zip"
        plan = installer.resolve_release(self.project, "windows-x86_64", releases=bad)
        self.assertFalse(plan.available)
        self.assertEqual(plan.reason, "asset-url-outside-trusted-release")

    def test_release_without_monotonic_id_is_unavailable(self) -> None:
        release = json.loads(json.dumps(self.releases[0]))
        del release["id"]
        plan = installer.resolve_release(self.project, "windows-x86_64", releases=[release])
        self.assertFalse(plan.available)
        self.assertEqual(plan.reason, "release-sequence-unavailable")

    def test_unpublished_target_is_unavailable(self) -> None:
        plan = installer.resolve_release(self.project, "freebsd-x86_64", releases=self.releases)
        self.assertFalse(plan.available)
        self.assertEqual(plan.reason, "target-not-packaged")


class ArchiveAndTransactionTests(unittest.TestCase):
    def _make_zip(self, path: Path, *, payload: bytes = b"hello", name: str = "bin/app.txt") -> None:
        with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr(name, payload)

    def test_extracts_regular_zip_entries(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            archive_path = root / "package.zip"
            destination = root / "unpacked"
            self._make_zip(archive_path)
            count = installer.extract_archive(archive_path, destination, "zip")
            self.assertEqual(count, 1)
            self.assertEqual((destination / "bin" / "app.txt").read_bytes(), b"hello")

    def test_rejects_zip_path_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            archive_path = root / "unsafe.zip"
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr("../outside.txt", b"no")
            with self.assertRaises(installer.InstallerError):
                installer.extract_archive(archive_path, root / "unpacked", "zip")
            self.assertFalse((root / "outside.txt").exists())

    def test_rejects_zip_symlink(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            archive_path = root / "link.zip"
            info = zipfile.ZipInfo("bin/link")
            info.create_system = 3
            info.external_attr = (stat.S_IFLNK | 0o777) << 16
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr(info, "target")
            with self.assertRaises(installer.InstallerError):
                installer.extract_archive(archive_path, root / "unpacked", "zip")

    def test_rejects_invalid_digest_before_writing_install(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            archive_path = root / "package.zip"
            self._make_zip(archive_path)
            project = {"id": "sample-app", "name": "Sample App"}
            with self.assertRaises(installer.InstallerError):
                installer.install_verified_archive(
                    project,
                    archive_path,
                    root=root / "install",
                    target="linux-x86_64",
                    version="1.0.0",
                    expected_sha256="0" * 64,
                    archive_format="zip",
                )
            self.assertFalse((root / "install" / "apps").exists())

    def test_install_upgrade_list_and_rollback(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "install"
            project = {"id": "sample-app", "name": "Sample App"}
            for version, payload in (("1.0.0", b"first"), ("2.0.0", b"second")):
                archive_path = Path(temporary) / f"{version}.zip"
                self._make_zip(archive_path, payload=payload)
                digest = hashlib.sha256(archive_path.read_bytes()).hexdigest()
                result = installer.install_verified_archive(
                    project,
                    archive_path,
                    root=root,
                    target="linux-x86_64",
                    version=version,
                    expected_sha256=digest,
                    archive_format="zip",
                )
                self.assertEqual(result["status"], "installed")

            listing = installer.list_installed(root)
            self.assertEqual(listing[0]["current"], "2.0.0")
            rolled_back = installer.rollback_package("sample-app", root)
            self.assertEqual(rolled_back["current"], "1.0.0")
            self.assertEqual(installer.list_installed(root)[0]["current"], "1.0.0")
            marker = Path(rolled_back["install_path"]) / ".ivhs-package.json"
            self.assertTrue(marker.is_file())


if __name__ == "__main__":
    unittest.main()
