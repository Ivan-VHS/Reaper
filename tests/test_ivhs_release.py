from __future__ import annotations

import contextlib
import io
import json
import os
import tempfile
import unittest
import zipfile
from argparse import Namespace
from datetime import datetime, timezone
from pathlib import Path
from unittest.mock import patch

from scripts import ivhs_release


class ReproducibleReleaseManifestTests(unittest.TestCase):
    def _make_package(self, directory: Path) -> Path:
        archive = directory / "ivhs-reaper-studio-windows-x64.zip"
        manifest = {
            "schema": "ivhs.application-release",
            "schema_version": 1,
            "publisher": "Ivan-VHS",
            "product_id": "reaper-studio",
            "product_name": "Reaper Studio",
            "version": "1.0.0",
            "repository": "Ivan-VHS/Reaper",
            "source": {
                "ref": "refs/tags/v1.0.0",
                "commit": "abcdef0123456789",
            },
            "platform": {
                "os": "windows",
                "architecture": "x86_64",
                "id": "windows-x64",
            },
            "entrypoints": {"windows": "Reaper-Studio.exe"},
        }
        with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as bundle:
            bundle.writestr("ivhs-app.json", json.dumps(manifest))
            bundle.writestr("Reaper-Studio.exe", b"test binary fixture")
        return archive

    def test_finalize_is_deterministic_for_same_inputs(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            self._make_package(directory)
            args = Namespace(
                asset_dir=str(directory),
                repository="Ivan-VHS/Reaper",
                version="1.0.0",
                commit="abcdef0123456789",
            )
            with patch.dict(os.environ, {"SOURCE_DATE_EPOCH": "1760000000"}):
                with contextlib.redirect_stdout(io.StringIO()):
                    ivhs_release.finalize(args)
                    first_manifest = (directory / "IVHS-RELEASE-MANIFEST.json").read_bytes()
                    first_sums = (directory / "SHA256SUMS.txt").read_bytes()
                    ivhs_release.finalize(args)
                    second_manifest = (directory / "IVHS-RELEASE-MANIFEST.json").read_bytes()
                    second_sums = (directory / "SHA256SUMS.txt").read_bytes()

            self.assertEqual(first_manifest, second_manifest)
            self.assertEqual(first_sums, second_sums)
            manifest = json.loads(first_manifest)
            expected = datetime.fromtimestamp(1760000000, timezone.utc).replace(
                microsecond=0
            ).isoformat()
            self.assertEqual(manifest["created_at_utc"], expected)
            self.assertEqual(
                [item["name"] for item in manifest["artifacts"]],
                ["ivhs-reaper-studio-windows-x64.zip"],
            )

    def test_invalid_source_date_epoch_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            self._make_package(directory)
            args = Namespace(
                asset_dir=str(directory),
                repository="Ivan-VHS/Reaper",
                version="1.0.0",
                commit="abcdef0123456789",
            )
            with patch.dict(os.environ, {"SOURCE_DATE_EPOCH": "not-an-integer"}):
                with contextlib.redirect_stderr(io.StringIO()):
                    with self.assertRaises(SystemExit):
                        ivhs_release.finalize(args)


if __name__ == "__main__":
    unittest.main()
