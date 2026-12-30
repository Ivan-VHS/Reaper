from __future__ import annotations

from pathlib import Path
import tempfile
import unittest

from reaper.rvoid_transformer import (
    RVoidByteTokenizer,
    RVoidTransformer,
    RVoidTransformerError,
    TransformerConfig,
    train_transformer_project,
)


class RVoidByteTokenizerTests(unittest.TestCase):
    def test_round_trip_preserves_unicode_and_source_bytes(self):
        source = 'craft привет(name) {\n    yield name ++ "світ"\n}\n'
        self.assertEqual(RVoidByteTokenizer.decode(RVoidByteTokenizer.encode(source)), source)


class RVoidTransformerArchitectureTests(unittest.TestCase):
    def test_model_is_a_real_decoder_only_transformer(self):
        model = RVoidTransformer()
        info = model.info()
        self.assertEqual(info["architecture"], "decoder_only_transformer")
        self.assertEqual(info["attention"], "causal_grouped_query_attention")
        self.assertEqual(info["position_encoding"], "rope")
        self.assertEqual(info["normalization"], "rmsnorm")
        self.assertEqual(info["feed_forward"], "swiglu")
        self.assertEqual(info["optimizer"], "adamw")
        self.assertFalse(info["pretrained_weights"])
        self.assertFalse(info["network"])
        self.assertFalse(info["trained"])

    def test_training_updates_weights_and_reduces_next_byte_loss(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=64,
        )
        model = RVoidTransformer(config, seed=3)
        before = model.parameters["token_embedding"][:]
        corpus = [
            ("alpha.rpr", "craft alpha(value) {\n    yield value + 1\n}\n" * 2),
            ("beta.rpr", "craft beta(value) {\n    yield value + 2\n}\n" * 2),
        ]
        report = model.train(corpus, steps=18, learning_rate=0.002, seed=4)
        self.assertEqual(report.documents, 2)
        self.assertEqual(report.steps, 18)
        self.assertLess(report.final_loss, report.initial_loss)
        self.assertNotEqual(before, model.parameters["token_embedding"])
        self.assertTrue(model.trained)
        self.assertGreater(report.training_tokens, 0)

    def test_standard_library_training_fallback_is_executable(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=24,
        )
        model = RVoidTransformer(config, seed=9)
        model._np = None
        model._np_parameters = None
        report = model.train([("tiny.rpr", "craft one() {\n yield 1\n}\n")], steps=3)
        self.assertGreater(report.steps, 0)
        self.assertTrue(model.trained)

    def test_program_generation_is_bounded_and_model_driven(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=64,
        )
        model = RVoidTransformer(config, seed=11)
        model.train([("main.rpr", "craft main() {\n    emit 1\n}\n" * 3)], steps=8)
        result = model.generate_program("Создай программу с точкой входа main", max_new_tokens=80, seed=2)
        self.assertIsInstance(result.text, str)
        self.assertLessEqual(result.generated_tokens, 80)
        self.assertEqual(result.model_id, "rvoid.reaper.decoder.v1")
        with self.assertRaises(RVoidTransformerError):
            model.generate_program("x", max_new_tokens=0)


class RVoidTransformerCheckpointTests(unittest.TestCase):
    def test_checkpoint_round_trip_preserves_weights_and_generation(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=32,
        )
        model = RVoidTransformer(config, seed=17)
        model.train([("unit.rpr", "craft unit() {\n yield 7\n}\n")], steps=5)
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "model.rvwt"
            model.save(target)
            loaded = RVoidTransformer.load(target)
            self.assertEqual(model.digest(), loaded.digest())
            self.assertEqual(
                model.generate("craft ", max_new_tokens=16, seed=1).text,
                loaded.generate("craft ", max_new_tokens=16, seed=1).text,
            )

    def test_checkpoint_tampering_is_rejected(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=32,
        )
        model = RVoidTransformer(config)
        model.train([("unit.rpr", "emit 1\n")], steps=2)
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "model.rvwt"
            model.save(target)
            raw = bytearray(target.read_bytes())
            raw[20] ^= 0x01
            target.write_bytes(raw)
            with self.assertRaisesRegex(RVoidTransformerError, "SHA-256"):
                RVoidTransformer.load(target)

    def test_project_training_skips_secret_files_and_saves_only_local_checkpoint(self):
        config = TransformerConfig(
            d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
            d_ff=32, max_seq_len=32,
        )
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder) / "project"
            root.mkdir()
            (root / "main.rpr").write_text("craft main() {\n emit 1\n}\n", encoding="utf-8")
            (root / "secrets.py").write_text('api_key = "very-secret-value-123456"\n', encoding="utf-8")
            (root / "ignored.bin").write_bytes(b"not source")
            target = Path(folder) / "weights" / "rvoid.rvwt"
            model, report, saved = train_transformer_project(
                root, output_path=target, steps=4, config=config,
            )
            self.assertTrue(saved.is_file())
            self.assertEqual(saved, target)
            self.assertEqual(report.documents, 1)
            self.assertTrue(RVoidTransformer.load(saved).trained)
            self.assertNotIn("very-secret-value-123456", str(model.parameters))

    def test_untrained_model_cannot_generate_or_save(self):
        model = RVoidTransformer()
        with self.assertRaises(RVoidTransformerError):
            model.generate("craft ")
        with self.assertRaises(RVoidTransformerError):
            model.save(Path(tempfile.gettempdir()) / "untrained.rvwt")


if __name__ == "__main__":
    unittest.main()
