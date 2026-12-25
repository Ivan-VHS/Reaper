from __future__ import annotations

import json
import math
import random
import tempfile
import unittest
from pathlib import Path

from reaper.neural import Tensor, load_checkpoint, save_checkpoint
from reaper.vision import (
    Conv2d,
    CaptionTokenizer,
    DiffusionScheduler,
    DiffusionTrainer,
    FeatureMap,
    FeatureShape,
    ImageShape,
    MultiHeadAttention,
    ReaperConvVAE,
    ReaperDiffusionUNet,
    VAETrainer,
    add_channel_condition,
    avg_pool2d,
    encode_dataset_latents,
    nearest_upsample2d,
    sample_ddpm,
    vae_loss,
)


def assert_finite_matrix(test: unittest.TestCase, values):
    test.assertTrue(all(math.isfinite(value) for row in values for value in row))


class VisionConvolutionTests(unittest.TestCase):
    def test_conv2d_forward_shape_and_gradients(self):
        source = Tensor([[float(index) / 16.0 for index in range(16)]], requires_grad=True)
        feature = FeatureMap(source, 1, 4, 4)
        layer = Conv2d(1, 2, kernel_size=3, padding=1, seed=5)
        result = layer(feature)
        self.assertEqual((result.channels, result.height, result.width), (2, 4, 4))
        self.assertEqual(result.tensor.shape, (1, 32))
        result.tensor.mean().backward()
        self.assertIsNotNone(source.grad)
        self.assertIsNotNone(layer.weight.grad)
        self.assertIsNotNone(layer.bias.grad)
        assert_finite_matrix(self, source.grad)
        assert_finite_matrix(self, layer.weight.grad)

    def test_pool_and_nearest_upsample_gradients(self):
        source = Tensor([[float(index) for index in range(64)]], requires_grad=True)
        pooled = avg_pool2d(FeatureMap(source, 1, 8, 8))
        self.assertEqual((pooled.height, pooled.width), (4, 4))
        enlarged = nearest_upsample2d(pooled)
        self.assertEqual((enlarged.height, enlarged.width), (8, 8))
        enlarged.tensor.mean().backward()
        self.assertIsNotNone(source.grad)
        assert_finite_matrix(self, source.grad)

    def test_condition_embedding_accumulates_spatial_gradient(self):
        source = Tensor([[0.0] * 16], requires_grad=True)
        condition = Tensor([[1.0, 2.0]], requires_grad=True)
        feature = FeatureMap(source, 2, 2, 4)
        result = add_channel_condition(feature, condition)
        result.tensor.sum().backward()
        self.assertEqual(condition.grad, [[8.0, 8.0]])
        self.assertEqual(source.grad, [[1.0] * 16])

    def test_conv_rejects_wrong_channels_and_empty_geometry(self):
        layer = Conv2d(3, 4, kernel_size=3, padding=1)
        with self.assertRaisesRegex(ValueError, "channel"):
            layer(FeatureMap(Tensor([[0.0] * 16]), 1, 4, 4))
        with self.assertRaisesRegex(ValueError, "empty"):
            Conv2d(1, 1, kernel_size=9, padding=0)(FeatureMap(Tensor([[0.0] * 16]), 1, 4, 4))


class VisionAttentionTests(unittest.TestCase):
    def test_self_attention_forward_and_parameter_gradients(self):
        source = Tensor([[float((row + col) % 7) / 7 for col in range(16)] for row in range(2)], True)
        feature = FeatureMap(source, 4, 2, 2)
        attention = MultiHeadAttention(4, 2, random.Random(3))
        result = attention(feature)
        self.assertEqual(result.tensor.shape, source.shape)
        result.tensor.mean().backward()
        self.assertIsNotNone(source.grad)
        parameters = attention.named_parameters("attention")
        self.assertTrue(any(parameter.grad is not None for parameter in parameters.values()))
        for parameter in parameters.values():
            if parameter.grad is not None:
                assert_finite_matrix(self, parameter.grad)

    def test_cross_attention_accepts_separate_context_tokens(self):
        source = Tensor([[0.1 * index for index in range(16)]], True)
        context = Tensor([
            [0.1 * (index + row_index * 5 + 1) for index in range(5)]
            for row_index in range(3)
        ], True)
        query = FeatureMap(source, 4, 2, 2)
        attention = MultiHeadAttention(4, 2, random.Random(9), context_width=5)
        result = attention(query, context=context, context_length=3)
        self.assertEqual(result.tensor.shape, source.shape)
        result.tensor.sum().backward()
        self.assertIsNotNone(context.grad)
        self.assertIsNotNone(source.grad)
        assert_finite_matrix(self, context.grad)

    def test_attention_token_budget_is_enforced(self):
        source = Tensor([[0.0] * (4 * 18 * 18)])
        feature = FeatureMap(source, 4, 18, 18)
        attention = MultiHeadAttention(4, 2, random.Random(1), max_tokens=128)
        with self.assertRaisesRegex(ValueError, "token"):
            attention(feature)


class VisionVaeTests(unittest.TestCase):
    def setUp(self):
        self.shape = ImageShape(1, 8, 8)
        self.images = Tensor([
            [((index + offset) % 17) / 8.0 - 1.0 for index in range(64)]
            for offset in range(3)
        ])

    def test_vae_reconstruction_latent_and_gradients(self):
        model = ReaperConvVAE(self.shape, latent_channels=2, base_channels=4, seed=7)
        output = model.forward(self.images, seed=11)
        self.assertEqual(output.reconstruction.shape, self.images.shape)
        self.assertEqual(output.mean.shape, (3, 8))
        self.assertEqual(output.log_variance.shape, (3, 8))
        self.assertEqual(output.latent.shape, (3, 8))
        total, reconstruction, kl = vae_loss(output, self.images, beta=0.001)
        self.assertTrue(math.isfinite(total.data[0][0]))
        self.assertTrue(math.isfinite(reconstruction.data[0][0]))
        self.assertTrue(math.isfinite(kl.data[0][0]))
        model.zero_grad()
        total.backward()
        gradients = [value.grad for value in model.parameters() if value.grad is not None]
        self.assertTrue(gradients)
        for gradient in gradients:
            assert_finite_matrix(self, gradient)

    def test_vae_trainer_runs_real_optimizer_steps(self):
        model = ReaperConvVAE(self.shape, latent_channels=2, base_channels=4, seed=13)
        history = VAETrainer(seed=13).fit(
            model, self.images, epochs=2, batch_size=2, learning_rate=0.0005, beta=0.001
        )
        self.assertEqual(len(history.records), 2)
        self.assertTrue(all(math.isfinite(item["loss"]) for item in history.records))
        self.assertTrue(all(math.isfinite(item["reconstruction"]) for item in history.records))

    def test_vae_checkpoint_round_trip(self):
        model = ReaperConvVAE(self.shape, latent_channels=2, base_channels=4, seed=17)
        expected = model.decode(model.encode_mean(self.images)).to_list()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "vae.json"
            save_checkpoint(model, path, {"kind": "conv_vae", "config": {"height": 8, "width": 8}})
            restored = ReaperConvVAE(self.shape, latent_channels=2, base_channels=4, seed=17)
            metadata = load_checkpoint(restored, path)
            self.assertEqual(metadata["kind"], "conv_vae")
            self.assertEqual(restored.decode(restored.encode_mean(self.images)).to_list(), expected)

    def test_image_shape_requires_u_net_compatible_dimensions(self):
        with self.assertRaisesRegex(ValueError, "divisible by eight"):
            ImageShape(3, 12, 16)


class LatentDiffusionTests(unittest.TestCase):
    def setUp(self):
        self.shape = FeatureShape(2, 4, 4)
        self.latents = Tensor([
            [math.sin((row + col) / 5.0) for col in range(32)]
            for row in range(4)
        ])

    def test_forward_diffusion_and_scheduler_bounds(self):
        scheduler = DiffusionScheduler(timesteps=6)
        noise = Tensor([[0.25] * 32, [-0.5] * 32])
        clean = self.latents.rows([0, 1])
        first = scheduler.add_noise(clean, noise, [0, 5])
        self.assertEqual(first.shape, clean.shape)
        self.assertNotEqual(first.data[0], first.data[1])
        with self.assertRaisesRegex(ValueError, "outside"):
            scheduler.add_noise(clean, noise, [0, 6])

    def test_unet_self_attention_noise_prediction_and_gradients(self):
        model = ReaperDiffusionUNet(
            self.shape, base_channels=4, time_width=16, heads=2, seed=19
        )
        prediction = model(self.latents.rows([0, 1]), [1, 3])
        self.assertEqual(prediction.shape, (2, 32))
        loss = ((prediction - self.latents.rows([0, 1])) ** 2).mean()
        model.zero_grad()
        loss.backward()
        self.assertTrue(any(parameter.grad is not None for parameter in model.parameters()))
        for parameter in model.parameters():
            if parameter.grad is not None:
                assert_finite_matrix(self, parameter.grad)

    def test_ddpm_training_and_sampling(self):
        model = ReaperDiffusionUNet(
            self.shape, base_channels=4, time_width=16, heads=2, seed=23
        )
        scheduler = DiffusionScheduler(timesteps=6)
        history = DiffusionTrainer(seed=23).fit(
            model, self.latents, scheduler, epochs=2, batch_size=2, learning_rate=0.0005
        )
        self.assertEqual(len(history.records), 2)
        self.assertTrue(all(math.isfinite(item["loss"]) for item in history.records))
        samples = sample_ddpm(model, scheduler, count=2, seed=29)
        self.assertEqual(samples.shape, (2, 32))
        assert_finite_matrix(self, samples.data)

    def test_caption_tokenizer_and_padding_mask(self):
        tokenizer = CaptionTokenizer.fit(
            ["red fox in snow", "blue bird in snow"],
            max_vocab=32,
            max_tokens=6,
        )
        token_ids, masks = tokenizer.encode_batch(["red fox in snow", "unknown creature"])
        self.assertEqual(len(token_ids), 2)
        self.assertEqual(len(token_ids[0]), 6)
        self.assertEqual(len(masks[0]), 6)
        self.assertTrue(all(masks[0]))
        self.assertLess(sum(masks[1]), 6)
        self.assertIn(1, token_ids[1], "unknown words must map to the UNK token")

    def test_caption_conditioned_unet_trains_cross_attention_and_embeddings(self):
        tokenizer = CaptionTokenizer.fit(
            ["red fox in snow", "blue bird in sky", "red bird", "blue fox"],
            max_vocab=32,
            max_tokens=6,
        )
        captions, masks = tokenizer.encode_batch(
            ["red fox in snow", "blue bird in sky", "red bird", "blue fox"]
        )
        model = ReaperDiffusionUNet(
            self.shape,
            base_channels=4,
            time_width=16,
            heads=2,
            seed=37,
            vocabulary_size=len(tokenizer.vocabulary),
            max_text_tokens=6,
        )
        history = DiffusionTrainer(seed=37).fit(
            model,
            self.latents,
            DiffusionScheduler(timesteps=6),
            epochs=1,
            batch_size=2,
            learning_rate=0.0005,
            token_ids=captions,
            token_masks=masks,
        )
        self.assertEqual(len(history.records), 1)
        text_grads = model.text_conditioner.embedding.grad
        self.assertIsNotNone(text_grads)
        self.assertTrue(any(abs(value) > 0 for row in text_grads for value in row))
        samples = sample_ddpm(
            model,
            DiffusionScheduler(timesteps=4),
            count=2,
            seed=41,
            token_ids=captions[:2],
            token_masks=masks[:2],
        )
        self.assertEqual(samples.shape, (2, 32))
        with self.assertRaisesRegex(ValueError, "requires caption token ids"):
            model(self.latents.rows([0]), [1])

    def test_text_conditioner_checkpoint_round_trip(self):
        tokenizer = CaptionTokenizer.fit(["quiet city", "blue water"], max_vocab=16, max_tokens=4)
        model = ReaperDiffusionUNet(
            self.shape, base_channels=4, time_width=16, heads=2,
            vocabulary_size=len(tokenizer.vocabulary), max_text_tokens=4, seed=43,
        )
        ids, masks = tokenizer.encode_batch(["quiet city"])
        expected = model(self.latents.rows([0]), [2], ids, masks).to_list()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "caption-ddpm.json"
            save_checkpoint(model, path, {
                "kind": "latent_ddpm",
                "config": {
                    "channels": 2, "height": 4, "width": 4,
                    "base_channels": 4, "time_width": 16, "heads": 2,
                    "timesteps": 4, "beta_start": 0.0001, "beta_end": 0.02,
                    "seed": 43, "vocabulary": list(tokenizer.vocabulary),
                    "max_text_tokens": 4,
                },
            })
            restored = ReaperDiffusionUNet(
                self.shape, base_channels=4, time_width=16, heads=2,
                vocabulary_size=len(tokenizer.vocabulary), max_text_tokens=4, seed=43,
            )
            load_checkpoint(restored, path)
            self.assertEqual(restored(self.latents.rows([0]), [2], ids, masks).to_list(), expected)

    def test_diffusion_checkpoint_round_trip(self):
        model = ReaperDiffusionUNet(
            self.shape, base_channels=4, time_width=16, heads=2, seed=31
        )
        expected = model(self.latents.rows([0]), [2]).to_list()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "ddpm.json"
            save_checkpoint(model, path, {"kind": "latent_ddpm"})
            restored = ReaperDiffusionUNet(
                self.shape, base_channels=4, time_width=16, heads=2, seed=31
            )
            metadata = load_checkpoint(restored, path)
            self.assertEqual(metadata["kind"], "latent_ddpm")
            self.assertEqual(restored(self.latents.rows([0]), [2]).to_list(), expected)


if __name__ == "__main__":
    unittest.main()
