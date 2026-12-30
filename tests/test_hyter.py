from __future__ import annotations

import json
import shutil
import tempfile
import unittest
from pathlib import Path

from reaper.hyter import (
    HyterError,
    _decode_plan,
    _normalize_manifest,
    _render_lock,
    _build_plan,
    promote_project,
    rollback_project,
    solve_project,
    verify_project,
)

ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = ROOT / "examples" / "hyter" / "hyter.json"


class HyterManifestTests(unittest.TestCase):
    def test_manifest_normalization_is_order_independent(self) -> None:
        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory() as directory:
            first = Path(directory) / "first.json"
            second = Path(directory) / "second.json"
            first.write_text(json.dumps(source), encoding="utf-8")
            source["frameworks"].reverse()
            source["bridges"].reverse()
            second.write_text(json.dumps(source), encoding="utf-8")
            _normalized_first, digest_first = _normalize_manifest(first)
            _normalized_second, digest_second = _normalize_manifest(second)
        self.assertEqual(digest_first, digest_second)

    def test_unknown_bridge_and_cycle_fail_before_planning(self) -> None:
        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        source["bridges"].append({
            "from": "io::flush", "to": "rt::dispatch", "kind": "dependency"
        })
        with tempfile.TemporaryDirectory() as directory:
            manifest = Path(directory) / "hyter.json"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "cycle"):
                _normalize_manifest(manifest)

    def test_unknown_manifest_fields_and_duplicate_effects_are_rejected(self) -> None:
        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        source["unexpected"] = "ignored input must never affect the build"
        with tempfile.TemporaryDirectory() as directory:
            manifest = Path(directory) / "hyter.json"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "unsupported field"):
                _normalize_manifest(manifest)

        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        source["frameworks"][0]["nodes"][0]["domains"] = ["RT", "RT"]
        with tempfile.TemporaryDirectory() as directory:
            manifest = Path(directory) / "hyter.json"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "duplicate"):
                _normalize_manifest(manifest)

    def test_unreachable_mandatory_node_fails_closed(self) -> None:
        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        source["frameworks"][0]["nodes"].append({
            "id": "commit_orphan", "phase": "FLUSH", "mandatory": True
        })
        with tempfile.TemporaryDirectory() as directory:
            manifest = Path(directory) / "hyter.json"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "HYTER-E0013"):
                normalized, fingerprint = _normalize_manifest(manifest)
                _build_plan(normalized, fingerprint)

    def test_path_traversal_in_framework_manifest_is_rejected(self) -> None:
        source = json.loads(EXAMPLE.read_text(encoding="utf-8"))
        source["frameworks"][0]["manifest_path"] = "../outside.json"
        with tempfile.TemporaryDirectory() as directory:
            manifest = Path(directory) / "hyter.json"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "unsafe"):
                _normalize_manifest(manifest)

    def test_plan_binary_contains_a_verified_digest(self) -> None:
        normalized, fingerprint = _normalize_manifest(EXAMPLE)
        plan, binary, digest = _build_plan(normalized, fingerprint)
        decoded, decoded_digest = _decode_plan(binary)
        self.assertEqual(decoded_digest, digest)
        self.assertEqual(decoded, plan)
        corrupted = bytearray(binary)
        corrupted[-1] ^= 1
        with self.assertRaisesRegex(HyterError, "digest"):
            _decode_plan(bytes(corrupted))

    def test_lock_is_canonical_and_contains_all_pruning_reasons(self) -> None:
        normalized, fingerprint = _normalize_manifest(EXAMPLE)
        plan, _binary, digest = _build_plan(normalized, fingerprint)
        lock = _render_lock(plan, digest, epoch=3, last_known_good_plan=digest)
        self.assertIn('policy = "ccp_l0_l4_v1"', lock)
        self.assertIn('reason = "domain_capability"', lock)
        self.assertIn('reason = "idempotent_read_only_hook"', lock)
        self.assertIn("[[linear_leaves]]", lock)
        self.assertIn("epoch = 3", lock)
        self.assertEqual(lock, _render_lock(plan, digest, epoch=3, last_known_good_plan=digest))


class HyterPublicationTests(unittest.TestCase):
    def make_project(self, directory: str) -> Path:
        source = Path(directory) / "hyter.json"
        shutil.copyfile(EXAMPLE, source)
        return source

    def test_snapshot_lock_tampering_is_detected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self.make_project(directory)
            solve_project(manifest)
            promoted = promote_project(manifest, reason="integrity-test")
            snapshot_lock = Path(promoted["snapshot"]) / "workframe.lock"
            snapshot_lock.write_text(
                snapshot_lock.read_text(encoding="utf-8") + "# altered\\n",
                encoding="utf-8",
            )
            with self.assertRaisesRegex(HyterError, "lock integrity"):
                rollback_project(manifest, to_epoch=1, verify_digest=True)

    def test_solve_verify_promote_and_deterministic_rollback(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self.make_project(directory)
            built = solve_project(manifest)
            verified = verify_project(manifest)
            self.assertEqual(built["tensor_digest"], verified["tensor_digest"])
            promoted = promote_project(manifest, reason="hyter-smoke-canary")
            self.assertEqual(promoted["epoch"], 1)
            restored = rollback_project(manifest, to_epoch=1, verify_digest=True)
            self.assertEqual(restored["restored_epoch"], 1)
            self.assertEqual(restored["current_epoch"], 2)
            self.assertEqual(verify_project(manifest)["epoch"], 2)

    def test_changed_inputs_require_explicit_update(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self.make_project(directory)
            solve_project(manifest)
            source = json.loads(manifest.read_text(encoding="utf-8"))
            source["frameworks"][0]["version"] = "3.0.0"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            with self.assertRaisesRegex(HyterError, "--update"):
                solve_project(manifest)
            solve_project(manifest, update=True)
            self.assertTrue(verify_project(manifest)["ok"])

    def test_major_rollback_requires_explicit_operator_confirmation(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            manifest = self.make_project(directory)
            solve_project(manifest)
            promote_project(manifest, reason="v1-known-good")
            source = json.loads(manifest.read_text(encoding="utf-8"))
            source["frameworks"][0]["version"] = "2.0.0"
            manifest.write_text(json.dumps(source), encoding="utf-8")
            solve_project(manifest, update=True)
            promote_project(manifest, reason="v2-canary")
            # Restore the exact v1 descriptor first; rollback must never pair an
            # old plan with a different current manifest.
            shutil.copyfile(EXAMPLE, manifest)
            with self.assertRaisesRegex(HyterError, "major versions"):
                rollback_project(manifest, to_epoch=1, verify_digest=True)
            restored = rollback_project(
                manifest, to_epoch=1, verify_digest=True,
                confirm_major_downgrade=True,
            )
            self.assertTrue(restored["major_downgrade_confirmed"])
            self.assertEqual(restored["current_epoch"], 3)
            self.assertTrue(verify_project(manifest)["ok"])


if __name__ == "__main__":
    unittest.main()
