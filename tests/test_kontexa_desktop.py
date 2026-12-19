"""Native Kontexa desktop contracts and worker integration tests."""
from __future__ import annotations

import time
import unittest

from kontexa.desktop_contract import (
    build_translation_request,
    document_character_count,
    validate_document_for_translation,
)
from kontexa.server import JobManager


class _UnusedCache:
    def get(self, _key: str):
        return None

    def set(self, _key: str, _value: str) -> None:
        raise AssertionError("The missing-model test must not touch the translation cache.")


class NativeDesktopContractTests(unittest.TestCase):
    def test_unicode_character_count_matches_engine_contract(self) -> None:
        self.assertEqual(document_character_count("A😀Ж"), 3)

    def test_document_boundary_accepts_60000_and_rejects_overflow(self) -> None:
        validate_document_for_translation("x" * 60_000)
        with self.assertRaises(ValueError):
            validate_document_for_translation("x" * 60_001)

    def test_document_rejects_nul(self) -> None:
        with self.assertRaisesRegex(ValueError, "NUL"):
            validate_document_for_translation("safe\x00unsafe")

    def test_request_normalizes_glossary_and_preserves_options(self) -> None:
        request = build_translation_request(
            "# Document\nText",
            source_lang="Auto-detect",
            target_lang="Ukrainian",
            style="Strict technical",
            domain="Software engineering",
            glossary=[
                {"source": "Reaper", "target": "Reaper", "mode": "do_not_translate"},
            ],
            chunk_chars=4_200,
            semantic_audit=True,
            editorial_decisions=[{
                "scope": "voice",
                "source_anchor": "concise wording",
                "target_anchor": "Ukrainian register",
                "rule": "Keep a concise technical register.",
                "approved": True,
            }],
        )
        self.assertEqual(request["target_lang"], "Ukrainian")
        self.assertEqual(request["glossary"][0]["mode"], "do_not_translate")
        self.assertTrue(request["semantic_audit"])
        self.assertTrue(request["editorial_decisions"][0]["approved"])

    def test_request_rejects_same_languages_and_invalid_segment_size(self) -> None:
        arguments = dict(
            source="text",
            source_lang="English",
            target_lang="English",
            style="Faithful",
            domain="General",
            glossary=[],
            chunk_chars=4_200,
            semantic_audit=False,
        )
        with self.assertRaisesRegex(ValueError, "различаться"):
            build_translation_request(**arguments)
        arguments["target_lang"] = "Ukrainian"
        arguments["chunk_chars"] = 799
        with self.assertRaisesRegex(ValueError, "800"):
            build_translation_request(**arguments)

    def test_request_rejects_unapproved_editorial_decisions(self) -> None:
        with self.assertRaisesRegex(ValueError, "explicitly approved"):
            build_translation_request(
                "text",
                source_lang="Auto-detect",
                target_lang="Ukrainian",
                style="Faithful",
                domain="General",
                glossary=[],
                chunk_chars=4_200,
                semantic_audit=False,
                editorial_decisions=[{"scope": "voice", "rule": "Keep the voice."}],
            )

    def test_request_rejects_invalid_hard_lock(self) -> None:
        with self.assertRaises(ValueError):
            build_translation_request(
                "text",
                source_lang="Auto-detect",
                target_lang="Ukrainian",
                style="Faithful",
                domain="General",
                glossary=[{"source": "important", "target": "", "mode": "hard_lock"}],
                chunk_chars=4_200,
                semantic_audit=False,
            )

    def test_job_manager_uses_injected_runtime_configuration(self) -> None:
        manager = JobManager(_UnusedCache(), config_loader=lambda: {"model": ""})
        job_id = manager.create({})
        deadline = time.monotonic() + 2.0
        job = manager.get(job_id)
        while time.monotonic() < deadline and job and job["status"] not in {"failed", "complete"}:
            time.sleep(0.01)
            job = manager.get(job_id)
        self.assertIsNotNone(job)
        self.assertEqual(job["status"], "failed")
        self.assertIn("Configure a provider model", job["error"])


if __name__ == "__main__":
    unittest.main()
