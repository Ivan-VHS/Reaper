from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from reaper.studio_backend import (
    DOCUMENT_SCHEMA,
    PROJECT_MANIFEST,
    StudioBackend,
    StudioBackendError,
)


class StudioBackendProjectTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.workspace = Path(self.temporary.name) / "workspace"
        self.backend = StudioBackend(self.workspace)

    def create_project(self):
        return self.backend.create_project("demo", "Studio Demo")

    def test_create_open_list_and_read_starter_project(self) -> None:
        created = self.create_project()
        self.assertEqual(created.project_id, "demo")
        self.assertEqual(created.name, "Studio Demo")
        self.assertEqual(created.revision, 1)
        self.assertEqual(created.entrypoint, "src/main.rpr")
        self.assertEqual(self.backend.open_project("demo"), created)
        self.assertEqual(self.backend.list_projects(), (created,))

        document = self.backend.read_document("demo", created.entrypoint)
        self.assertIn("make answer := 42", document.text)
        self.assertEqual(len(document.sha256), 64)
        self.assertEqual(document.as_contract()["schema"], DOCUMENT_SCHEMA)
        self.assertEqual(document.revision, 1)

    def test_project_identifier_and_name_are_validated(self) -> None:
        with self.assertRaises(StudioBackendError) as invalid_id:
            self.backend.create_project("../escape", "Bad Project")
        self.assertEqual(invalid_id.exception.code, "invalid_project_id")

        with self.assertRaises(StudioBackendError) as invalid_name:
            self.backend.create_project("bad-name", "  ")
        self.assertEqual(invalid_name.exception.code, "invalid_project_name")

    def test_duplicate_project_creation_is_rejected_without_overwrite(self) -> None:
        self.create_project()
        with self.assertRaises(StudioBackendError) as conflict:
            self.backend.create_project("demo", "Different Name")
        self.assertEqual(conflict.exception.code, "project_exists")
        self.assertEqual(self.backend.open_project("demo").name, "Studio Demo")

    def test_project_manifest_rejects_duplicate_keys_and_unknown_shape(self) -> None:
        project = self.create_project()
        manifest_path = project.root / PROJECT_MANIFEST
        manifest_path.write_text(
            '{"schema":"reaper.studio-project.v1","schema":"other",'
            '"project_id":"demo","name":"Studio Demo","revision":1,'
            '"entrypoint":"src/main.rpr"}',
            encoding="utf-8",
        )
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.open_project("demo")
        self.assertEqual(invalid.exception.code, "invalid_project")

    def test_project_manifest_rejects_mismatched_identity(self) -> None:
        project = self.create_project()
        manifest = project.as_manifest()
        manifest["project_id"] = "other"
        (project.root / PROJECT_MANIFEST).write_text(
            json.dumps(manifest), encoding="utf-8"
        )
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.open_project("demo")
        self.assertEqual(invalid.exception.code, "invalid_project")

    def test_project_manifest_rejects_unknown_schema(self) -> None:
        project = self.create_project()
        manifest = project.as_manifest()
        manifest["schema"] = "reaper.studio-project.v99"
        (project.root / PROJECT_MANIFEST).write_text(
            json.dumps(manifest), encoding="utf-8"
        )
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.open_project("demo")
        self.assertEqual(invalid.exception.code, "unsupported_project_schema")

    def test_project_manifest_rejects_missing_entrypoint(self) -> None:
        project = self.create_project()
        (project.root / "src" / "main.rpr").unlink()
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.open_project("demo")
        self.assertEqual(invalid.exception.code, "invalid_project")

    def test_workspace_listing_skips_unrelated_files_and_symlinks(self) -> None:
        project = self.create_project()
        (self.workspace / "notes.txt").write_text("not a project", encoding="utf-8")
        outside = Path(self.temporary.name) / "outside"
        outside.mkdir()
        link = self.workspace / "linked-project"
        try:
            link.symlink_to(outside, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")
        self.assertEqual([item.project_id for item in self.backend.list_projects()], [project.project_id])

    def test_parent_traversal_and_absolute_paths_are_rejected(self) -> None:
        self.create_project()
        for bad_path in ("../outside.rpr", "src/../main.rpr", "/tmp/evil.rpr", "C:/evil.rpr", "src\\evil.rpr"):
            with self.subTest(path=bad_path):
                with self.assertRaises(StudioBackendError) as invalid:
                    self.backend.read_document("demo", bad_path)
                self.assertEqual(invalid.exception.code, "invalid_path")

    def test_symlink_document_and_symlink_parent_are_rejected(self) -> None:
        project = self.create_project()
        outside = Path(self.temporary.name) / "outside"
        outside.mkdir()
        secret = outside / "secret.rpr"
        secret.write_text("say(\"outside\")\n", encoding="utf-8")
        try:
            (project.root / "src" / "linked.rpr").symlink_to(secret)
            (project.root / "linked-dir").symlink_to(outside, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")

        for relative_path in ("src/linked.rpr", "linked-dir/secret.rpr"):
            with self.subTest(path=relative_path):
                with self.assertRaises(StudioBackendError) as invalid:
                    self.backend.read_document("demo", relative_path)
                self.assertEqual(invalid.exception.code, "unsafe_document_path")

    def test_non_regular_document_is_rejected(self) -> None:
        project = self.create_project()
        directory = project.root / "src" / "nested.rpr"
        directory.mkdir()
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.read_document("demo", "src/nested.rpr")
        self.assertEqual(invalid.exception.code, "unsafe_document_path")


class StudioBackendDocumentTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.backend = StudioBackend(Path(self.temporary.name) / "workspace")
        self.project = self.backend.create_project("demo", "Studio Demo")

    def test_save_uses_sha256_optimistic_concurrency_and_increments_session_revision(self) -> None:
        first = self.backend.read_document("demo", "src/main.rpr")
        saved = self.backend.save_document(
            "demo",
            "src/main.rpr",
            'make answer := 84\nsay(answer)\n',
            expected_sha256=first.sha256,
            revision=first.revision,
        )
        self.assertEqual(saved.revision, first.revision + 1)
        self.assertNotEqual(saved.sha256, first.sha256)
        self.assertEqual(self.backend.read_document("demo", "src/main.rpr").text, saved.text)

        with self.assertRaises(StudioBackendError) as conflict:
            self.backend.save_document(
                "demo",
                "src/main.rpr",
                "make answer := 21\n",
                expected_sha256=first.sha256,
                revision=first.revision,
            )
        self.assertEqual(conflict.exception.code, "write_conflict")

    def test_existing_document_requires_expected_hash(self) -> None:
        with self.assertRaises(StudioBackendError) as conflict:
            self.backend.save_document(
                "demo",
                "src/main.rpr",
                "make answer := 21\n",
                expected_sha256=None,
                revision=1,
            )
        self.assertEqual(conflict.exception.code, "write_conflict")

    def test_new_document_is_created_with_safe_parent_directories(self) -> None:
        saved = self.backend.save_document(
            "demo",
            "src/modules/example.rpr",
            "make value := 7\n",
            expected_sha256=None,
            revision=1,
        )
        self.assertEqual(saved.revision, 2)
        self.assertTrue((self.project.root / "src/modules/example.rpr").is_file())

    def test_missing_document_cannot_be_resurrected_with_old_hash(self) -> None:
        path = self.project.root / "src" / "main.rpr"
        digest = self.backend.read_document("demo", "src/main.rpr").sha256
        path.unlink()
        with self.assertRaises(StudioBackendError) as conflict:
            self.backend.save_document(
                "demo",
                "src/main.rpr",
                "make answer := 21\n",
                expected_sha256=digest,
                revision=1,
            )
        self.assertEqual(conflict.exception.code, "write_conflict")


    def test_document_revision_cannot_overflow(self) -> None:
        snapshot = self.backend.read_document("demo", "src/main.rpr")
        with self.assertRaises(StudioBackendError) as exhausted:
            self.backend.save_document(
                "demo",
                "src/main.rpr",
                snapshot.text,
                expected_sha256=snapshot.sha256,
                revision=2_147_483_647,
            )
        self.assertEqual(exhausted.exception.code, "revision_exhausted")

    def test_read_only_document_cannot_be_saved(self) -> None:
        snapshot = self.backend.read_document("demo", "src/main.rpr", read_only=True)
        with self.assertRaises(StudioBackendError) as denied:
            self.backend.save_document(
                "demo",
                snapshot.relative_path,
                "make answer := 21\n",
                expected_sha256=snapshot.sha256,
                revision=snapshot.revision,
                read_only=True,
            )
        self.assertEqual(denied.exception.code, "read_only_document")

    def test_document_size_limit_is_enforced_before_write(self) -> None:
        first = self.backend.save_document(
            "demo",
            "src/tiny.rpr",
            "x\\n",
            expected_sha256=None,
            revision=1,
        )
        self.backend.max_document_bytes = 12
        with self.assertRaises(StudioBackendError) as limit:
            self.backend.save_document(
                "demo",
                "src/tiny.rpr",
                "x" * 13,
                expected_sha256=first.sha256,
                revision=first.revision,
            )
        self.assertEqual(limit.exception.code, "size_limit")
        self.assertEqual(self.backend.read_document("demo", "src/tiny.rpr").sha256, first.sha256)

    def test_invalid_utf8_is_rejected(self) -> None:
        path = self.project.root / "src" / "main.rpr"
        path.write_bytes(b"\xff\xfe")
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.read_document("demo", "src/main.rpr")
        self.assertEqual(invalid.exception.code, "invalid_encoding")

    def test_language_check_delegates_to_existing_reaper_service(self) -> None:
        status, result = self.backend.check_document("demo", "src/main.rpr")
        self.assertEqual(status, 200)
        self.assertTrue(result["ok"])
        self.assertEqual(result["operation"], "language.check")
        self.assertEqual(result["project_id"], "demo")

    def test_language_service_rejects_non_reaper_sources(self) -> None:
        self.backend.save_document(
            "demo",
            "src/app.js",
            "console.log('not Reaper source')\n",
            expected_sha256=None,
            revision=1,
        )
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.check_document("demo", "src/app.js")
        self.assertEqual(invalid.exception.code, "unsupported_source_type")


    def test_check_source_text_uses_unsaved_editor_buffer(self) -> None:
        original = self.backend.read_document("demo", "src/main.rpr")
        source = 'make answer := 84\nsay(answer)\n'
        status, result = self.backend.check_source_text(
            "demo",
            "src/main.rpr",
            source,
            revision=original.revision + 1,
        )
        self.assertEqual(status, 200)
        self.assertTrue(result["ok"])
        self.assertEqual(result["document_revision"], original.revision + 1)
        self.assertNotEqual(result["document_sha256"], original.sha256)
        self.assertEqual(self.backend.read_document("demo", "src/main.rpr").sha256, original.sha256)

    def test_check_source_text_enforces_source_limit_and_type(self) -> None:
        self.backend.max_document_bytes = 16
        with self.assertRaises(StudioBackendError) as limit:
            self.backend.check_source_text("demo", "src/main.rpr", "x" * 17)
        self.assertEqual(limit.exception.code, "size_limit")
        with self.assertRaises(StudioBackendError) as invalid:
            self.backend.check_source_text("demo", "src/main.rpr", "x\x00")
        self.assertEqual(invalid.exception.code, "invalid_document")


    def test_reaper_policy_rejects_unsafe_operation_paths(self) -> None:
        with self.assertRaises(StudioBackendError) as denied:
            self.backend.authorize_operation(
                "editor",
                "save",
                "studio.source.edit",
                expected_revision=1,
                relative_path="src/../outside.rpr",
            )
        self.assertEqual(denied.exception.code, "invalid_path")

    def test_reaper_policy_denies_missing_capability(self) -> None:
        with self.assertRaises(StudioBackendError) as denied:
            self.backend.authorize_operation(
                "editor",
                "save",
                "studio.project.read",
                expected_revision=1,
            )
        self.assertEqual(denied.exception.code, "capability_denied")

    def test_reaper_policy_requires_confirmation_for_compiler_operations(self) -> None:
        with self.assertRaises(StudioBackendError) as denied:
            self.backend.authorize_operation(
                "compiler",
                "compile",
                "reaper.compiler.inspect",
                confirmed=False,
                expected_revision=1,
            )
        self.assertEqual(denied.exception.code, "confirmation_required")

    def test_reaper_policy_rejects_unknown_actions(self) -> None:
        with self.assertRaises(StudioBackendError) as denied:
            self.backend.authorize_operation(
                "editor",
                "delete-project-root",
                "studio.source.edit",
                expected_revision=1,
            )
        self.assertEqual(denied.exception.code, "operation_denied")


class StudioBackendExecutionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.workspace = Path(self.temporary.name) / "workspace"

    def test_execution_is_disabled_by_default(self) -> None:
        backend = StudioBackend(self.workspace)
        backend.create_project("demo", "Studio Demo")
        with self.assertRaises(StudioBackendError) as denied:
            backend.run_document("demo", "src/main.rpr", confirmed=True)
        self.assertEqual(denied.exception.code, "execution_disabled")

    def test_execution_requires_per_operation_confirmation(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        with self.assertRaises(StudioBackendError) as denied:
            backend.run_document("demo", "src/main.rpr", confirmed=False)
        self.assertEqual(denied.exception.code, "confirmation_required")

    def test_explicitly_enabled_restricted_execution_works(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        status, result = backend.run_document("demo", "src/main.rpr", confirmed=True)
        self.assertEqual(status, 200)
        self.assertEqual(result["operation"], "language.run")
        self.assertIn("result", result)

    def test_execution_engine_is_validated(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        with self.assertRaises(StudioBackendError) as invalid:
            backend.run_document("demo", "src/main.rpr", engine="shell", confirmed=True)
        self.assertEqual(invalid.exception.code, "invalid_engine")

    def test_restricted_execution_rejects_maza_links(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        source = 'maza "src/library.rpr" as library\nsay("blocked")\n'
        original = backend.read_document("demo", "src/main.rpr")
        backend.save_document(
            "demo",
            "src/main.rpr",
            source,
            expected_sha256=original.sha256,
            revision=original.revision,
        )
        status, response = backend.run_document("demo", "src/main.rpr", confirmed=True)
        self.assertEqual(status, 422)
        self.assertEqual(response["result"]["error"]["code"], "restricted_effect")

    def test_restricted_execution_uses_reaper_pure_builtin_allowlist(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        allowlist = backend._studio_runtime_builtin_allowlist
        self.assertIsNotNone(allowlist)
        self.assertIn("say", allowlist)
        self.assertIn("map", allowlist)
        for forbidden in ("file_open", "app_run", "ffi_open", "maza_refresh", "consent_revoke"):
            with self.subTest(builtin=forbidden):
                self.assertNotIn(forbidden, allowlist)

    def test_restricted_execution_cannot_call_filesystem_builtins(self) -> None:
        backend = StudioBackend(self.workspace, allow_execution=True)
        backend.create_project("demo", "Studio Demo")
        source = 'say(file_open("src/private.txt"))\n'
        original = backend.read_document("demo", "src/main.rpr")
        backend.save_document(
            "demo",
            "src/main.rpr",
            source,
            expected_sha256=original.sha256,
            revision=original.revision,
        )
        status, response = backend.run_document("demo", "src/main.rpr", confirmed=True)
        self.assertEqual(status, 422)
        self.assertEqual(response["result"]["error"]["code"], "runtime_error")
        self.assertIn("file_open", response["result"]["error"]["message"])

    def test_capability_report_does_not_claim_missing_native_services(self) -> None:
        backend = StudioBackend(self.workspace)
        report = {item["id"]: item["status"] for item in backend.capability_report()}
        self.assertEqual(report["projects.create"], "implemented")
        self.assertEqual(report["documents.save"], "implemented")
        self.assertEqual(report["language.check"], "implemented")
        self.assertEqual(report["language.run"], "opt_in")
        self.assertEqual(report["compiler.build"], "not_bound")
        self.assertEqual(report["debug.session"], "not_bound")
        self.assertEqual(report["desktop.windowing"], "not_bound")


if __name__ == "__main__":
    unittest.main()
