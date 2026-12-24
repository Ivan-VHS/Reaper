from __future__ import annotations

import importlib.util
import tempfile
import unittest

from reaper.rvoid.tokenizer import ByteBPETokenizer


class ByteBPETokenizerTests(unittest.TestCase):
    def test_bpe_round_trip_is_lossless_for_utf8(self) -> None:
        corpus = [
            "def hello_world(value):\n    return value + 1\n",
            "def hello_world(value):\n    return value + 2\n",
            "Привіт, Reaper! 世界\n",
        ]
        tokenizer = ByteBPETokenizer.train(corpus, vocab_size=400, min_pair_frequency=2)
        for sample in corpus:
            ids = tokenizer.encode(sample)
            self.assertEqual(tokenizer.decode(ids), sample)
        self.assertEqual(tokenizer.vocab_size, tokenizer.eos_id + 1)

    def test_tokenizer_schema_round_trip(self) -> None:
        tokenizer = ByteBPETokenizer.train(["abcabc", "abcabd"], vocab_size=300)
        restored = ByteBPETokenizer.from_dict(tokenizer.to_dict())
        self.assertEqual(restored.encode("abcabc"), tokenizer.encode("abcabc"))
        self.assertEqual(restored.decode(restored.encode("abcabc")), "abcabc")

    def test_malformed_merge_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            ByteBPETokenizer(((256, 1),))


@unittest.skipUnless(
    importlib.util.find_spec("torch") is not None and importlib.util.find_spec("numpy") is not None,
    "RVoid optional local runtime dependencies are not installed",
)
class TransformerRuntimeTests(unittest.TestCase):
    def setUp(self) -> None:
        import torch
        from reaper.rvoid.model import TransformerConfig, TransformerLM

        torch.manual_seed(17)
        torch.set_num_threads(1)
        self.torch = torch
        self.tokenizer = ByteBPETokenizer.train(["abcabc", "abcdabc"], vocab_size=300)
        self.config = TransformerConfig(
            vocab_size=self.tokenizer.vocab_size,
            context_tokens=32,
            hidden_size=32,
            layer_count=2,
            query_heads=4,
            kv_heads=2,
            ffn_width=64,
        )
        self.model = TransformerLM(self.config).eval()

    def test_kv_cache_matches_full_prefix_attention(self) -> None:
        tokens = self.torch.tensor([[1, 2, 3, 4]], dtype=self.torch.long)
        next_token = self.torch.tensor([[5]], dtype=self.torch.long)
        prefix_logits, cache = self.model(tokens, use_cache=True)
        cached_logits, _ = self.model(next_token, past_key_values=cache, use_cache=True)
        full_logits, _ = self.model(self.torch.cat((tokens, next_token), dim=1))
        self.torch.testing.assert_close(cached_logits[:, -1], full_logits[:, -1], rtol=1e-5, atol=1e-5)
        self.assertEqual(len(cache), self.config.layer_count)
        self.assertEqual(prefix_logits.shape[-1], self.config.vocab_size)

    def test_checkpoint_round_trip_and_hash_validation(self) -> None:
        from reaper.rvoid.checkpoint import load_checkpoint, save_checkpoint

        with tempfile.TemporaryDirectory() as directory:
            save_checkpoint(directory, self.model, self.tokenizer, {"status": "test-only"})
            restored, tokenizer, metadata = load_checkpoint(directory)
            self.assertEqual(tokenizer.to_dict(), self.tokenizer.to_dict())
            self.assertEqual(metadata["training"]["status"], "test-only")
            for name, value in self.model.state_dict().items():
                self.torch.testing.assert_close(value, restored.state_dict()[name])
            from pathlib import Path
            (Path(directory) / "weights.npz").write_bytes(b"modified")
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                load_checkpoint(directory)

    def test_greedy_generation_returns_valid_text(self) -> None:
        from reaper.rvoid.generation import generate

        result = generate(
            self.model, self.tokenizer, "def add(a, b):",
            max_new_tokens=8, temperature=0.0,
        )
        self.assertIsInstance(result, str)


if __name__ == "__main__":
    unittest.main()
