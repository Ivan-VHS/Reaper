import subprocess
import tempfile
import unittest
from pathlib import Path

from tools.ivhs_sovereign import (
    SovereignError,
    create_bundle,
    load_manifest,
    remote_parts,
    require_mirror_confirmation,
    validate_mirror_target,
)


class RemoteIdentityTests(unittest.TestCase):
    def test_https_remote(self):
        self.assertEqual(
            remote_parts("https://github.com/Ivan-VHS/Reaper.git"),
            ("github.com", "Ivan-VHS/Reaper", "https"),
        )

    def test_ssh_scp_remote(self):
        self.assertEqual(
            remote_parts("git@git.internal.example:Ivan-VHS/Reaper.git"),
            ("git.internal.example", "Ivan-VHS/Reaper", "scp"),
        )

    def test_ssh_url_remote(self):
        self.assertEqual(
            remote_parts("ssh://git@git.internal.example:2222/Ivan-VHS/Reaper.git"),
            ("git.internal.example", "Ivan-VHS/Reaper", "ssh"),
        )

    def test_http_credentials_are_rejected(self):
        with self.assertRaises(SovereignError):
            remote_parts("https://user:secret@git.internal.example/Ivan-VHS/Reaper.git")

    def test_mirror_must_match_internal_host_and_repository(self):
        self.assertEqual(
            validate_mirror_target(
                "https://github.com/Ivan-VHS/Reaper.git",
                "ssh://git@git.internal.example/Ivan-VHS/Reaper.git",
                "Ivan-VHS/Reaper",
                "git.internal.example",
            ),
            "git.internal.example",
        )

    def test_mirror_host_must_match_manifest(self):
        with self.assertRaisesRegex(SovereignError, "IVHS_MIRROR_HOST"):
            validate_mirror_target(
                "https://github.com/Ivan-VHS/Reaper.git",
                "ssh://git@git.external.example/Ivan-VHS/Reaper.git",
                "Ivan-VHS/Reaper",
                "git.internal.example",
            )

    def test_public_github_is_not_a_mirror_target(self):
        with self.assertRaises(SovereignError):
            validate_mirror_target(
                "https://github.com/Ivan-VHS/Reaper.git",
                "https://github.com/Ivan-VHS/Reaper.git",
                "Ivan-VHS/Reaper",
                "git.internal.example",
            )

    def test_plaintext_and_local_mirror_transports_are_rejected(self):
        for target in (
            "http://git.internal.example/Ivan-VHS/Reaper.git",
            "git://git.internal.example/Ivan-VHS/Reaper.git",
            "file:///srv/git/Ivan-VHS/Reaper.git",
        ):
            with self.subTest(target=target):
                with self.assertRaises(SovereignError):
                    validate_mirror_target(
                        "https://github.com/Ivan-VHS/Reaper.git",
                        target,
                        "Ivan-VHS/Reaper",
                        "git.internal.example",
                    )

    def test_owner_repository_mismatch_is_rejected(self):
        with self.assertRaises(SovereignError):
            validate_mirror_target(
                "https://github.com/Ivan-VHS/Reaper.git",
                "ssh://git@git.internal.example/other/Reaper.git",
                "Ivan-VHS/Reaper",
                "git.internal.example",
            )

    def test_mirror_write_requires_two_explicit_guards(self):
        with self.assertRaises(SovereignError):
            require_mirror_confirmation(True, None, True, "Ivan-VHS/Reaper")
        with self.assertRaises(SovereignError):
            require_mirror_confirmation(True, "Ivan-VHS/Reaper", False, "Ivan-VHS/Reaper")
        require_mirror_confirmation(True, "Ivan-VHS/Reaper", True, "Ivan-VHS/Reaper")
        require_mirror_confirmation(False, None, False, "Ivan-VHS/Reaper")


class BundleTests(unittest.TestCase):
    def test_bundle_is_verified_and_checksummed_without_overwrite(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "repo"
            root.mkdir()
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            subprocess.run(["git", "-C", str(root), "config", "user.name", "IVHS Test"], check=True)
            subprocess.run(["git", "-C", str(root), "config", "user.email", "test@example.invalid"], check=True)
            (root / "README.md").write_text("offline snapshot test\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
            subprocess.run(["git", "-C", str(root), "commit", "-qm", "test snapshot"], check=True)

            output = Path(directory) / "snapshot.bundle"
            result_path, digest = create_bundle(root, output)
            self.assertEqual(result_path, output)
            self.assertEqual(len(digest), 64)
            self.assertTrue(output.is_file())
            self.assertIn(digest, output.with_name("snapshot.bundle.sha256").read_text(encoding="ascii"))
            with self.assertRaises(SovereignError):
                create_bundle(root, output)

            (root / "uncommitted.txt").write_text("not committed\\n", encoding="utf-8")
            with self.assertRaisesRegex(SovereignError, "dirty working tree"):
                create_bundle(root, Path(directory) / "dirty.bundle")


class ManifestTests(unittest.TestCase):
    def test_local_manifest_matches_local_repository(self):
        root = Path(__file__).resolve().parents[1]
        manifest = load_manifest(root)
        self.assertEqual(manifest["repository"], f"Ivan-VHS/{root.name}")
        self.assertEqual(manifest["mirror_host_env"], "IVHS_MIRROR_HOST")


if __name__ == "__main__":
    unittest.main()
