from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from reaper.rvoid_runtime import (
    MAX_GENERATED_TOKENS,
    MODEL_SCHEMA,
    RVoidCodeRuntime,
    RVoidError,
    RVoidTokenizer,
    RVoidIntentClassifier,
    default_model_path,
    train_project,
)


class RVoidIntentTests(unittest.TestCase):
    def test_intent_classifier_routes_natural_language_locally(self):
        classifier = RVoidIntentClassifier()
        self.assertEqual(classifier.predict("Продолжи код после этой функции")[0], "continue")
        self.assertEqual(classifier.predict("Проверь ошибки и диагностику")[0], "diagnose")
        self.assertEqual(classifier.predict("Объясни структуру исходника")[0], "explain")
        self.assertEqual(classifier.predict("Отформатируй код")[0], "format")
        self.assertEqual(classifier.predict("Покажи список функций")[0], "symbols")

    def test_intent_classifier_can_learn_an_additional_local_example(self):
        classifier = RVoidIntentClassifier()
        classifier.train([("сверь документацию и исходники", "audit")])
        self.assertEqual(classifier.predict("сверь документацию с исходниками")[0], "audit")


class RVoidTokenizerTests(unittest.TestCase):
    def test_lexical_tokenizer_is_lossless_for_unicode_and_source(self):
        source = "craft привіт(name) {\n    yield name ++ \"світ\"\n}\n"
        tokens = RVoidTokenizer.encode(source)
        self.assertEqual(RVoidTokenizer.decode(tokens), source)
        self.assertIn("привіт", tokens)
        self.assertIn("\n", tokens)


class RVoidTrainingAndInferenceTests(unittest.TestCase):
    def test_seed_model_trains_and_generates_a_known_continuation(self):
        model = RVoidCodeRuntime.bootstrap()
        result = model.complete("craft greet(name) {\n", max_tokens=16)
        self.assertIn("yield name", result.text)
        self.assertIn("}", result.text)
        self.assertTrue(result.context_found)
        self.assertEqual(result.model_id, "rvoid.code.small.v1")
        self.assertTrue(model.trained)

    def test_training_is_local_bounded_and_deterministic(self):
        corpus = [
            "craft one(value) {\n    yield value + 1\n}\n",
            "craft two(value) {\n    yield value + 2\n}\n",
        ]
        first = RVoidCodeRuntime()
        second = RVoidCodeRuntime()
        report_a = first.train(corpus, source_label="fixture")
        report_b = second.train(corpus, source_label="fixture")
        self.assertEqual(report_a.tokens, report_b.tokens)
        self.assertEqual(report_a.vocabulary, report_b.vocabulary)
        self.assertEqual(report_a.model_sha256, report_b.model_sha256)
        self.assertEqual(
            first.complete("craft one(value) {\n", max_tokens=12).text,
            second.complete("craft one(value) {\n", max_tokens=12).text,
        )

    def test_save_and_load_preserve_inference_and_verify_digest(self):
        model = RVoidCodeRuntime.bootstrap()
        with tempfile.TemporaryDirectory() as folder:
            artifact = Path(folder) / "rvoid-code.json"
            model.save(artifact)
            loaded = RVoidCodeRuntime.load(artifact)
            self.assertEqual(loaded.info()["schema"], MODEL_SCHEMA)
            self.assertEqual(loaded.digest(), model.digest())
            self.assertEqual(
                loaded.complete("craft double(value) {\n", max_tokens=12).text,
                model.complete("craft double(value) {\n", max_tokens=12).text,
            )
            self.assertEqual(
                loaded.classify_intent("Продолжи код после функции"),
                model.classify_intent("Продолжи код после функции"),
            )

    def test_tampered_artifact_is_rejected(self):
        model = RVoidCodeRuntime.bootstrap()
        with tempfile.TemporaryDirectory() as folder:
            artifact = Path(folder) / "rvoid-code.json"
            payload = model.to_payload()
            payload["model_id"] = "tampered.model"
            artifact.write_text(json.dumps(payload), encoding="utf-8")
            with self.assertRaisesRegex(RVoidError, "SHA-256"):
                RVoidCodeRuntime.load(artifact)

    def test_symlink_artifact_is_rejected(self):
        if not hasattr(Path, "symlink_to"):
            self.skipTest("symlinks are not available")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            target = root / "target.json"
            target.write_text("{}", encoding="utf-8")
            link = root / "link.json"
            try:
                link.symlink_to(target)
            except OSError:
                self.skipTest("symlink creation is not permitted")
            with self.assertRaises(RVoidError):
                RVoidCodeRuntime.load(link)

    def test_retraining_same_project_does_not_double_count_same_files(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "main.rpr").write_text("craft echo(value) {\n    yield value\n}\n", encoding="utf-8")
            model = RVoidCodeRuntime.bootstrap()
            first = model.train_directory(root)
            digest = model.digest()
            second = model.train_directory(root)
            self.assertEqual(first.documents, 1)
            self.assertEqual(second.documents, 0)
            self.assertEqual(model.digest(), digest)

    def test_directory_training_skips_secret_material_and_non_source_files(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "main.rpr").write_text("craft greet(name) {\n    yield name\n}\n", encoding="utf-8")
            (root / "notes.bin").write_bytes(b"ignore")
            (root / "credentials.py").write_text(
                'make api_key := "super-secret-value-123456"\n',
                encoding="utf-8",
            )
            (root / ".git").mkdir()
            (root / ".git" / "history.rpr").write_text("emit 1\n", encoding="utf-8")
            model = RVoidCodeRuntime.bootstrap()
            report = model.train_directory(root)
            self.assertGreaterEqual(report.documents, 1)
            self.assertGreaterEqual(report.skipped_files, 1)
            self.assertNotIn("super-secret-value-123456", str(model.to_payload()))

    def test_generation_bounds_are_enforced(self):
        model = RVoidCodeRuntime.bootstrap()
        with self.assertRaises(RVoidError):
            model.generate("craft x() {", max_tokens=MAX_GENERATED_TOKENS + 1)
        with self.assertRaises(RVoidError):
            model.generate("craft x() {", temperature=9)
        with self.assertRaises(RVoidError):
            model.generate("x", top_k=0)

    def test_prompt_token_budget_is_enforced(self):
        model = RVoidCodeRuntime.bootstrap()
        oversized = "identifier " * 9000
        with self.assertRaises(RVoidError):
            model.generate(oversized, max_tokens=1)

    def test_untrained_model_cannot_generate_or_save(self):
        model = RVoidCodeRuntime()
        with self.assertRaises(RVoidError):
            model.generate("craft test() {")
        with self.assertRaises(RVoidError):
            model.to_payload()

    def test_train_project_persists_only_to_explicit_local_artifact(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder) / "project"
            root.mkdir()
            (root / "main.rpr").write_text("craft echo(value) {\n    yield value\n}\n", encoding="utf-8")
            target = Path(folder) / "models" / "rvoid.json"
            model, report, saved = train_project(root, output_path=target)
            self.assertEqual(saved, target)
            self.assertTrue(target.is_file())
            self.assertGreater(report.tokens, 0)
            self.assertEqual(RVoidCodeRuntime.load(target).digest(), model.digest())

    def test_default_path_is_user_local_not_repository_or_remote(self):
        path = default_model_path()
        self.assertIn("RVoid", str(path))
        self.assertTrue(path.is_absolute())


if __name__ == "__main__":
    unittest.main()
