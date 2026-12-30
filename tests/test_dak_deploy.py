from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from reaper.dak_deploy import (
    DeployError,
    _validate_download_url,
    download_artifact,
    load_targets,
    resolve_target,
)


def _release(
    artifact_name: str,
    payload: bytes = b"release-payload",
    *,
    tag: str = "dak-v1-preview",
    release_id: int = 100,
    published_at: str = "2026-12-23T10:00:00Z",
    prerelease: bool = True,
    digest: str | None = None,
) -> dict:
    digest = digest or hashlib.sha256(payload).hexdigest()
    return {
        "id": release_id,
        "tag_name": tag,
        "draft": False,
        "prerelease": prerelease,
        "published_at": published_at,
        "assets": [{
            "name": artifact_name,
            "size": len(payload),
            "digest": "sha256:" + digest,
            "browser_download_url": (
                "https://github.com/Ivan-VHS/DAK/releases/download/"
                + tag + "/" + artifact_name
            ),
        }],
    }


class CatalogTests(unittest.TestCase):
    def test_catalog_has_explicit_pc_pwa_and_android_targets(self):
        targets = load_targets()
        self.assertEqual(
            {row["id"] for row in targets},
            {"dak-stage1-iso", "dak-anthem-pwa", "dak-anthem-android"},
        )
        android = next(row for row in targets if row["id"] == "dak-anthem-android")
        self.assertEqual(android["platforms"], ["android-arm64-v8a", "android-x86_64"])
        self.assertEqual(android["maturity"], "debug-preview")

    def test_catalog_rejects_repository_or_endpoint_drift(self):
        targets = load_targets()
        targets[0]["repository"] = "other/DAK"
        with self.assertRaises(DeployError):
            resolve_target("dak-stage1-iso", targets=targets, releases=[])

    def test_download_url_must_be_https_and_from_exact_repository(self):
        with self.assertRaises(DeployError):
            _validate_download_url("http://github.com/Ivan-VHS/DAK/releases/download/v1/a.iso", "Ivan-VHS/DAK")
        with self.assertRaises(DeployError):
            _validate_download_url("https://github.com/someone/DAK/releases/download/v1/a.iso", "Ivan-VHS/DAK")


class ReleaseSelectionTests(unittest.TestCase):
    def test_latest_matching_prerelease_is_selected_only_when_requested(self):
        payload = b"iso-bytes"
        release = _release("DAK-Stage1-x86_64.iso", payload)
        stable = _release(
            "DAK-Stage1-x86_64.iso",
            payload,
            tag="dak-v0.9",
            release_id=99,
            published_at="2026-12-20T10:00:00Z",
            prerelease=False,
        )
        no_preview = resolve_target("dak-stage1-iso", releases=[release])
        self.assertEqual(no_preview.status, "unavailable")
        preview = resolve_target("dak-stage1-iso", releases=[release], include_prerelease=True)
        self.assertTrue(preview.available)
        self.assertEqual(preview.version, "dak-v1-preview")
        self.assertTrue(preview.prerelease)
        selected_stable = resolve_target("dak-stage1-iso", releases=[release, stable])
        self.assertTrue(selected_stable.available)
        self.assertEqual(selected_stable.version, "dak-v0.9")

    def test_newer_release_without_target_asset_falls_back_to_older_matching_release(self):
        old = _release(
            "DAK-Stage1-x86_64.iso",
            tag="dak-v0.9",
            release_id=90,
            published_at="2026-12-10T00:00:00Z",
            prerelease=False,
        )
        newer_without_asset = {
            "id": 100,
            "tag_name": "dak-v1",
            "draft": False,
            "prerelease": False,
            "published_at": "2026-12-23T00:00:00Z",
            "assets": [],
        }
        plan = resolve_target("dak-stage1-iso", releases=[old, newer_without_asset])
        self.assertTrue(plan.available)
        self.assertEqual(plan.version, "dak-v0.9")
        self.assertTrue(plan.used_older_release)

    def test_missing_publisher_digest_fails_closed(self):
        release = _release("DAK-Stage1-x86_64.iso")
        release["assets"][0]["digest"] = None
        plan = resolve_target("dak-stage1-iso", releases=[release], include_prerelease=True)
        self.assertEqual(plan.status, "unavailable")
        self.assertEqual(plan.reason, "publisher-sha256-unavailable")


class DownloadTests(unittest.TestCase):
    class FakeResponse:
        def __init__(self, payload: bytes):
            self.payload = payload
            self.offset = 0

        def __enter__(self):
            return self

        def __exit__(self, *_args):
            return False

        def geturl(self):
            return "https://release-assets.githubusercontent.com/asset"

        def read(self, size: int = -1):
            if self.offset >= len(self.payload):
                return b""
            count = len(self.payload) - self.offset if size < 0 else size
            block = self.payload[self.offset:self.offset + count]
            self.offset += len(block)
            return block

    def test_download_verifies_hash_and_writes_metadata_sidecar(self):
        payload = b"verified-iso-bytes"
        plan = resolve_target(
            "dak-stage1-iso",
            releases=[_release("DAK-Stage1-x86_64.iso", payload)],
            include_prerelease=True,
        )
        with tempfile.TemporaryDirectory() as tmp:
            with patch("reaper.dak_deploy.urllib.request.urlopen", return_value=self.FakeResponse(payload)):
                result = download_artifact(plan, tmp)
            path = Path(result["path"])
            self.assertEqual(path.read_bytes(), payload)
            self.assertEqual(result["sha256"], hashlib.sha256(payload).hexdigest())
            self.assertTrue(result["publisher_digest_verified"])
            sidecar = json.loads(Path(result["metadata_path"]).read_text(encoding="utf-8"))
            self.assertEqual(sidecar["target_id"], "dak-stage1-iso")

    def test_download_refuses_existing_file(self):
        payload = b"verified"
        plan = resolve_target(
            "dak-stage1-iso",
            releases=[_release("DAK-Stage1-x86_64.iso", payload)],
            include_prerelease=True,
        )
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "DAK-Stage1-x86_64.iso").write_bytes(b"keep")
            with self.assertRaises(DeployError):
                download_artifact(plan, tmp)
            self.assertEqual((Path(tmp) / "DAK-Stage1-x86_64.iso").read_bytes(), b"keep")

    def test_download_deletes_partial_file_on_digest_mismatch(self):
        payload = b"bad-payload"
        plan = resolve_target(
            "dak-stage1-iso",
            releases=[_release("DAK-Stage1-x86_64.iso", payload, digest="0" * 64)],
            include_prerelease=True,
        )
        with tempfile.TemporaryDirectory() as tmp:
            with patch("reaper.dak_deploy.urllib.request.urlopen", return_value=self.FakeResponse(payload)):
                with self.assertRaises(DeployError):
                    download_artifact(plan, tmp)
            self.assertFalse((Path(tmp) / "DAK-Stage1-x86_64.iso.part").exists())
            self.assertFalse((Path(tmp) / "DAK-Stage1-x86_64.iso").exists())


if __name__ == "__main__":
    unittest.main()
