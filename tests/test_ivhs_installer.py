from __future__ import annotations

import io
import json
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path

from ivhs_installer.core import (
    HostPlatform,
    InstallerError,
    Product,
    _read_optional_app_manifest,
    _read_release_checksum,
    _validate_github_download_url,
    asset_matches_platform,
    choose_compatible_asset,
    detect_host,
    extract_archive,
    load_catalog,
    select_release,
)

PRODUCT = Product("demo-app", "Demo App", "Ivan-VHS/Demo", "Test application")


class PlatformTests(unittest.TestCase):
    def test_windows_x64_aliases(self):
        self.assertEqual(detect_host("Windows", "AMD64"), HostPlatform("windows", "x86_64"))

    def test_macos_arm64_aliases(self):
        self.assertEqual(detect_host("Darwin", "aarch64"), HostPlatform("macos", "arm64"))

    def test_other_python_supported_hosts_keep_their_native_identity(self):
        self.assertEqual(detect_host("FreeBSD", "riscv64"), HostPlatform("freebsd", "riscv64"))


class CatalogAndReleaseTests(unittest.TestCase):
    def test_catalog_contains_only_ivan_vhs_repositories(self):
        products = load_catalog()
        self.assertGreaterEqual(len(products), 8)
        self.assertTrue(all(item.repository.startswith("Ivan-VHS/") for item in products))

    def test_asset_requires_platform_and_architecture_markers(self):
        host = HostPlatform("windows", "x86_64")
        self.assertTrue(asset_matches_platform({
            "name": "ivhs-reaper-studio-windows-x64.zip",
            "size": 1024,
            "browser_download_url": "https://github.com/Ivan-VHS/Reaper/releases/download/v1/file.zip",
        }, host))
        self.assertFalse(asset_matches_platform({
            "name": "Reaper-Studio.zip",
            "size": 1024,
            "browser_download_url": "https://github.com/Ivan-VHS/Reaper/releases/download/v1/file.zip",
        }, host))

    def test_generic_python_host_requires_its_exact_platform_marker(self):
        host = HostPlatform("freebsd", "riscv64")
        self.assertTrue(asset_matches_platform({
            "name": "Demo-freebsd-riscv64.tar.gz",
            "size": 1024,
            "browser_download_url": "https://github.com/Ivan-VHS/Demo/releases/download/v1/demo.tar.gz",
        }, host))
        self.assertFalse(asset_matches_platform({
            "name": "Demo-linux-riscv64.tar.gz",
            "size": 1024,
            "browser_download_url": "https://github.com/Ivan-VHS/Demo/releases/download/v1/demo.tar.gz",
        }, host))

    def test_choose_exact_architecture_asset(self):
        host = HostPlatform("macos", "arm64")
        assets = [
            {"name": "App-macos-universal.zip", "size": 1024, "browser_download_url": "https://github.com/a"},
            {"name": "App-macos-arm64.zip", "size": 2048, "browser_download_url": "https://github.com/b", "digest": "sha256:" + "a" * 64},
        ]
        chosen = choose_compatible_asset(assets, host)
        self.assertIsNotNone(chosen)
        self.assertEqual(chosen.name, "App-macos-arm64.zip")

    def test_select_release_skips_draft_and_prerelease_by_default(self):
        host = HostPlatform("windows", "x86_64")
        asset = {"name": "App-windows-x64.zip", "size": 100, "browser_download_url": "https://github.com/a"}
        checksum = {"name": "SHA256SUMS.txt", "size": 80, "browser_download_url": "https://github.com/a/SHA256SUMS.txt"}
        releases = [
            {"tag_name": "v3", "draft": True, "prerelease": False, "published_at": "2026-12-03", "assets": [asset, checksum]},
            {"tag_name": "v2-preview", "draft": False, "prerelease": True, "published_at": "2026-12-02", "assets": [asset, checksum]},
            {"tag_name": "v1", "draft": False, "prerelease": False, "published_at": "2026-12-01", "assets": [asset, checksum]},
        ]
        selected = select_release(PRODUCT, releases, host)
        self.assertEqual(selected.tag, "v1")
        self.assertEqual(selected.checksum_asset.name, "SHA256SUMS.txt")
        preview = select_release(PRODUCT, releases, host, include_prereleases=True)
        self.assertEqual(preview.tag, "v2-preview")


class ArchiveSafetyTests(unittest.TestCase):
    def test_extract_zip_and_preserve_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "app.zip"
            with zipfile.ZipFile(archive, "w") as zf:
                zf.writestr("Demo/App.txt", "hello")
            destination = root / "out"
            extracted = extract_archive(archive, destination)
            self.assertEqual(extracted, 5)
            self.assertEqual((destination / "Demo" / "App.txt").read_text(), "hello")

    def test_reject_zip_path_traversal(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "bad.zip"
            with zipfile.ZipFile(archive, "w") as zf:
                zf.writestr("../escape.txt", "no")
            with self.assertRaises(InstallerError):
                extract_archive(archive, root / "out")
            self.assertFalse((root / "escape.txt").exists())

    def test_reject_zip_symlink(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "link.zip"
            info = zipfile.ZipInfo("link")
            info.create_system = 3
            info.external_attr = (0o120777 << 16)
            with zipfile.ZipFile(archive, "w") as zf:
                zf.writestr(info, "../outside")
            with self.assertRaises(InstallerError):
                extract_archive(archive, root / "out")

    def test_reject_tar_path_traversal(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "bad.tar"
            data = b"blocked"
            info = tarfile.TarInfo("../../escape.txt")
            info.size = len(data)
            with tarfile.open(archive, "w") as tf:
                tf.addfile(info, io.BytesIO(data))
            with self.assertRaises(InstallerError):
                extract_archive(archive, root / "out")

    def test_optional_manifest_requires_matching_product_and_existing_entrypoint(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "app.exe").write_bytes(b"binary")
            manifest = {
                "schema": "ivhs.application-release",
                "schema_version": 1,
                "publisher": "Ivan-VHS",
                "product_id": "demo-app",
                "repository": "Ivan-VHS/Demo",
                "version": "v1",
                "platform": {"os": "windows", "architecture": "x86_64", "id": "windows-x64"},
                "entrypoints": {"windows": "app.exe"},
            }
            (root / "ivhs-app.json").write_text(json.dumps(manifest), encoding="utf-8")
            self.assertEqual(
                _read_optional_app_manifest(root, PRODUCT, HostPlatform("windows", "x86_64"), "v1", True),
                "app.exe",
            )

    def test_standard_manifest_rejects_wrong_host_architecture(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "app.exe").write_bytes(b"binary")
            manifest = {
                "schema": "ivhs.application-release",
                "schema_version": 1,
                "publisher": "Ivan-VHS",
                "product_id": "demo-app",
                "repository": "Ivan-VHS/Demo",
                "version": "v1",
                "platform": {"os": "windows", "architecture": "arm64", "id": "windows-arm64"},
                "entrypoints": {"windows": "app.exe"},
            }
            (root / "ivhs-app.json").write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaises(InstallerError):
                _read_optional_app_manifest(root, PRODUCT, HostPlatform("windows", "x86_64"), "v1", True)

    def test_standard_package_requires_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(InstallerError):
                _read_optional_app_manifest(Path(tmp), PRODUCT, HostPlatform("windows", "x86_64"), "v1", True)

    def test_release_checksum_sidecar_matches_exact_asset_name(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "SHA256SUMS.txt"
            digest = "a" * 64
            path.write_text(f"{digest}  ivhs-demo-windows-x64.zip\\n", encoding="ascii")
            self.assertEqual(_read_release_checksum(path, "ivhs-demo-windows-x64.zip"), digest)

    def test_release_checksum_sidecar_rejects_missing_or_duplicate_entries(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "SHA256SUMS.txt"
            path.write_text(("a" * 64) + "  app.zip\\n", encoding="ascii")
            with self.assertRaises(InstallerError):
                _read_release_checksum(path, "missing.zip")
            path.write_text(("a" * 64) + "  app.zip\\n" + ("b" * 64) + "  app.zip\\n", encoding="ascii")
            with self.assertRaises(InstallerError):
                _read_release_checksum(path, "app.zip")

    def test_reject_untrusted_download_urls(self):
        with self.assertRaises(InstallerError):
            _validate_github_download_url("https://example.com/payload.zip")
        with self.assertRaises(InstallerError):
            _validate_github_download_url("http://github.com/payload.zip")


if __name__ == "__main__":
    unittest.main()
