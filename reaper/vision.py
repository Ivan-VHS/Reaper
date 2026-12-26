"""Reaper Vision Tensor v1: differentiable image ops, convolutional VAE and latent DDPM.

The reference implementation uses Reaper's reverse-mode Tensor engine and Python lists.
It is deliberately a bounded CPU reference backend. It is useful for small images,
operator validation and model research, not a substitute for a CUDA kernel library.
"""
from __future__ import annotations

import argparse
import json
import math
import random
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable, Sequence

from .neural import Adam, Linear, Model, Tensor, load_checkpoint, mse_loss, save_checkpoint

VISION_SCHEMA = "reaper.vision-tensor.v1"
MAX_IMAGE_EDGE = 128
MAX_IMAGE_PIXELS = MAX_IMAGE_EDGE * MAX_IMAGE_EDGE
MAX_DATASET_IMAGES = 4096
MAX_ATTENTION_TOKENS = 256


@dataclass(frozen=True)
class ImageShape:
    channels: int
    height: int
    width: int

    def __post_init__(self) -> None:
        if any(not isinstance(value, int) or isinstance(value, bool) for value in (self.channels, self.height, self.width)):
            raise ValueError("image dimensions and channels must be integers")
        if self.channels not in (1, 3):
            raise ValueError("image channels must be 1 or 3")
        if not (8 <= self.height <= MAX_IMAGE_EDGE and 8 <= self.width <= MAX_IMAGE_EDGE):
            raise ValueError(f"image edges must be in 8..{MAX_IMAGE_EDGE}")
        if self.height % 8 or self.width % 8:
            raise ValueError("image height and width must be divisible by eight for the VAE and U-Net down/up path")
        if self.height * self.width > MAX_IMAGE_PIXELS:
            raise ValueError("image exceeds the Reaper Vision reference pixel budget")

    @property
    def flattened(self) -> int:
        return self.channels * self.height * self.width

    @property
    def latent_height(self) -> int:
        return self.height // 4

    @property
    def latent_width(self) -> int:
        return self.width // 4


@dataclass(frozen=True)
class FeatureShape:
    channels: int
    height: int
    width: int

    def __post_init__(self) -> None:
        if any(not isinstance(value, int) or isinstance(value, bool) for value in (self.channels, self.height, self.width)):
            raise ValueError("feature-map dimensions must be integers")
        if self.channels < 1 or self.height < 2 or self.width < 2:
            raise ValueError("feature-map dimensions must be positive and at least 2x2")
        if self.height % 2 or self.width % 2:
            raise ValueError("diffusion feature-map dimensions must be even for the down/up path")
        if self.height * self.width > MAX_ATTENTION_TOKENS * 4:
            raise ValueError("feature map exceeds the reference image-token budget")

    @property
    def flattened(self) -> int:
        return self.channels * self.height * self.width


@dataclass(frozen=True)
class FeatureMap:
    """NCHW feature maps stored as one flattened channel-first Tensor row per sample."""

    tensor: Tensor
    channels: int
    height: int
    width: int

    def __post_init__(self) -> None:
        if self.channels < 1 or self.height < 1 or self.width < 1:
            raise ValueError("feature-map dimensions must be positive")
        if self.tensor.shape[1] != self.channels * self.height * self.width:
            raise ValueError("flattened tensor width does not match NCHW feature-map shape")

    @property
    def batch_size(self) -> int:
        return self.tensor.shape[0]


@dataclass(frozen=True)
class VAEOutput:
    reconstruction: Tensor
    mean: Tensor
    log_variance: Tensor
    latent: Tensor


@dataclass
class TrainingHistory:
    records: list[dict[str, float]]

    @property
    def final_loss(self) -> float:
        return self.records[-1]["loss"] if self.records else math.inf


def _make_op(
    data: list[list[float]],
    parents: Sequence[Tensor],
    backward,
) -> Tensor:
    out = Tensor(data, any(parent.requires_grad for parent in parents))
    out._parents = tuple(parents)
    out._backward = backward
    return out


def _ensure_grad(tensor: Tensor) -> list[list[float]]:
    if tensor.grad is None:
        tensor.zero_grad()
    assert tensor.grad is not None
    return tensor.grad


def _concat_columns(parts: Sequence[Tensor]) -> Tensor:
    if not parts:
        raise ValueError("column concatenation needs at least one tensor")
    rows = parts[0].shape[0]
    if any(part.shape[0] != rows for part in parts):
        raise ValueError("column concatenation row counts differ")
    data = [sum((part.data[row] for part in parts), []) for row in range(rows)]
    offsets: list[tuple[int, int]] = []
    cursor = 0
    for part in parts:
        offsets.append((cursor, cursor + part.shape[1]))
        cursor += part.shape[1]

    def backward() -> None:
        for part, (start, end) in zip(parts, offsets):
            if not part.requires_grad or out.grad is None:
                continue
            grad = _ensure_grad(part)
            for row in range(rows):
                for col in range(part.shape[1]):
                    grad[row][col] += out.grad[row][start + col]

    out = _make_op(data, parts, backward)
    return out


def _concat_rows(parts: Sequence[Tensor]) -> Tensor:
    if not parts:
        raise ValueError("row concatenation needs at least one tensor")
    width = parts[0].shape[1]
    if any(part.shape[1] != width for part in parts):
        raise ValueError("row concatenation column counts differ")
    data = [row[:] for part in parts for row in part.data]
    offsets: list[tuple[int, int]] = []
    cursor = 0
    for part in parts:
        offsets.append((cursor, cursor + part.shape[0]))
        cursor += part.shape[0]

    def backward() -> None:
        for part, (start, end) in zip(parts, offsets):
            if not part.requires_grad or out.grad is None:
                continue
            grad = _ensure_grad(part)
            for row in range(part.shape[0]):
                for col in range(width):
                    grad[row][col] += out.grad[start + row][col]

    out = _make_op(data, parts, backward)
    return out


def _softmax_rows(
    logits: Tensor,
    row_masks: Sequence[Sequence[bool]] | None = None,
) -> Tensor:
    if row_masks is not None:
        if len(row_masks) != logits.shape[0] or any(len(mask) != logits.shape[1] for mask in row_masks):
            raise ValueError("softmax mask must match the logits matrix")
        if any(not any(mask) for mask in row_masks):
            raise ValueError("every softmax row must retain at least one unmasked position")
    probabilities: list[list[float]] = []
    for row_index, row in enumerate(logits.data):
        mask = row_masks[row_index] if row_masks is not None else [True] * len(row)
        valid = [value for value, allowed in zip(row, mask) if allowed]
        maximum = max(valid)
        exponents = [
            math.exp(value - maximum) if allowed else 0.0
            for value, allowed in zip(row, mask)
        ]
        denominator = sum(exponents)
        if not math.isfinite(denominator) or denominator <= 0:
            raise ValueError("softmax row has a non-finite normalizer")
        probabilities.append([value / denominator for value in exponents])

    def backward() -> None:
        if not logits.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(logits)
        for row_index, row in enumerate(probabilities):
            dot = sum(out.grad[row_index][col] * row[col] for col in range(len(row)))
            for col, probability in enumerate(row):
                grad[row_index][col] += probability * (out.grad[row_index][col] - dot)

    out = _make_op(probabilities, (logits,), backward)
    return out


def _clamp(value: Tensor, minimum: float, maximum: float) -> Tensor:
    if not math.isfinite(minimum) or not math.isfinite(maximum) or minimum >= maximum:
        raise ValueError("clamp bounds must be finite and increasing")
    data = [[min(maximum, max(minimum, item)) for item in row] for row in value.data]

    def backward() -> None:
        if not value.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(value)
        for row in range(value.shape[0]):
            for col in range(value.shape[1]):
                if minimum < value.data[row][col] < maximum:
                    grad[row][col] += out.grad[row][col]

    out = _make_op(data, (value,), backward)
    return out


def _feature_add(left: FeatureMap, right: FeatureMap) -> FeatureMap:
    if (left.channels, left.height, left.width, left.batch_size) != (
        right.channels, right.height, right.width, right.batch_size
    ):
        raise ValueError("feature-map addition requires identical NCHW shapes")
    return FeatureMap(left.tensor + right.tensor, left.channels, left.height, left.width)


def add_channel_condition(feature: FeatureMap, condition: Tensor) -> FeatureMap:
    """Add one [batch, channels] embedding vector to each spatial position."""
    if condition.shape != (feature.batch_size, feature.channels):
        raise ValueError("condition must have shape [batch, feature_channels]")
    positions = feature.height * feature.width
    data: list[list[float]] = []
    for batch in range(feature.batch_size):
        row: list[float] = []
        for channel in range(feature.channels):
            bias = condition.data[batch][channel]
            start = channel * positions
            row.extend(value + bias for value in feature.tensor.data[batch][start:start + positions])
        data.append(row)

    def backward() -> None:
        if out.grad is None:
            return
        feature_grad = _ensure_grad(feature.tensor) if feature.tensor.requires_grad else None
        condition_grad = _ensure_grad(condition) if condition.requires_grad else None
        if feature_grad is None and condition_grad is None:
            return
        for batch in range(feature.batch_size):
            for channel in range(feature.channels):
                start = channel * positions
                values = out.grad[batch][start:start + positions]
                if feature_grad is not None:
                    for offset, value in enumerate(values):
                        feature_grad[batch][start + offset] += value
                if condition_grad is not None:
                    condition_grad[batch][channel] += sum(values)

    out = _make_op(data, (feature.tensor, condition), backward)
    return FeatureMap(out, feature.channels, feature.height, feature.width)


def avg_pool2d(feature: FeatureMap, kernel_size: int = 2, stride: int = 2) -> FeatureMap:
    if kernel_size < 1 or stride < 1:
        raise ValueError("pool kernel and stride must be positive")
    out_h = (feature.height - kernel_size) // stride + 1
    out_w = (feature.width - kernel_size) // stride + 1
    if out_h < 1 or out_w < 1:
        raise ValueError("pool window is larger than the feature map")
    in_h, in_w, channels = feature.height, feature.width, feature.channels
    in_plane, out_plane = in_h * in_w, out_h * out_w
    divisor = float(kernel_size * kernel_size)
    data: list[list[float]] = []
    for batch in range(feature.batch_size):
        output: list[float] = []
        source = feature.tensor.data[batch]
        for channel in range(channels):
            base = channel * in_plane
            for oy in range(out_h):
                for ox in range(out_w):
                    total = 0.0
                    for ky in range(kernel_size):
                        for kx in range(kernel_size):
                            iy, ix = oy * stride + ky, ox * stride + kx
                            total += source[base + iy * in_w + ix]
                    output.append(total / divisor)
        data.append(output)

    def backward() -> None:
        if not feature.tensor.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(feature.tensor)
        for batch in range(feature.batch_size):
            for channel in range(channels):
                in_base = channel * in_plane
                out_base = channel * out_plane
                for oy in range(out_h):
                    for ox in range(out_w):
                        value = out.grad[batch][out_base + oy * out_w + ox] / divisor
                        for ky in range(kernel_size):
                            for kx in range(kernel_size):
                                iy, ix = oy * stride + ky, ox * stride + kx
                                grad[batch][in_base + iy * in_w + ix] += value

    out = _make_op(data, (feature.tensor,), backward)
    return FeatureMap(out, channels, out_h, out_w)


def nearest_upsample2d(feature: FeatureMap, scale_factor: int = 2) -> FeatureMap:
    if scale_factor < 1 or scale_factor > 4:
        raise ValueError("nearest upsample factor must be in 1..4")
    in_h, in_w, channels = feature.height, feature.width, feature.channels
    out_h, out_w = in_h * scale_factor, in_w * scale_factor
    in_plane, out_plane = in_h * in_w, out_h * out_w
    data: list[list[float]] = []
    for batch in range(feature.batch_size):
        row: list[float] = []
        for channel in range(channels):
            base = channel * in_plane
            for oy in range(out_h):
                iy = oy // scale_factor
                for ox in range(out_w):
                    ix = ox // scale_factor
                    row.append(feature.tensor.data[batch][base + iy * in_w + ix])
        data.append(row)

    def backward() -> None:
        if not feature.tensor.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(feature.tensor)
        for batch in range(feature.batch_size):
            for channel in range(channels):
                in_base = channel * in_plane
                out_base = channel * out_plane
                for oy in range(out_h):
                    iy = oy // scale_factor
                    for ox in range(out_w):
                        ix = ox // scale_factor
                        grad[batch][in_base + iy * in_w + ix] += out.grad[batch][out_base + oy * out_w + ox]

    out = _make_op(data, (feature.tensor,), backward)
    return FeatureMap(out, channels, out_h, out_w)


def feature_map_to_tokens(feature: FeatureMap) -> Tensor:
    """Convert NCHW flattened maps into [batch * spatial, channels] tokens."""
    positions = feature.height * feature.width
    data: list[list[float]] = []
    for batch in range(feature.batch_size):
        for position in range(positions):
            data.append([
                feature.tensor.data[batch][channel * positions + position]
                for channel in range(feature.channels)
            ])

    def backward() -> None:
        if not feature.tensor.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(feature.tensor)
        for batch in range(feature.batch_size):
            for position in range(positions):
                out_row = batch * positions + position
                for channel in range(feature.channels):
                    grad[batch][channel * positions + position] += out.grad[out_row][channel]

    out = _make_op(data, (feature.tensor,), backward)
    return out


def tokens_to_feature_map(tokens: Tensor, batch_size: int, height: int, width: int) -> FeatureMap:
    positions = height * width
    if positions < 1 or batch_size < 1 or tokens.shape[0] != batch_size * positions:
        raise ValueError("token row count does not match batch and spatial dimensions")
    channels = tokens.shape[1]
    data: list[list[float]] = []
    for batch in range(batch_size):
        row = [0.0] * (channels * positions)
        for position in range(positions):
            source = tokens.data[batch * positions + position]
            for channel in range(channels):
                row[channel * positions + position] = source[channel]
        data.append(row)

    def backward() -> None:
        if not tokens.requires_grad or out.grad is None:
            return
        grad = _ensure_grad(tokens)
        for batch in range(batch_size):
            for position in range(positions):
                for channel in range(channels):
                    grad[batch * positions + position][channel] += out.grad[batch][channel * positions + position]

    out = _make_op(data, (tokens,), backward)
    return FeatureMap(out, channels, height, width)


class Conv2d:
    """Differentiable NCHW convolution implemented through im2col and Reaper matmul."""

    def __init__(
        self,
        input_channels: int,
        output_channels: int,
        kernel_size: int = 3,
        stride: int = 1,
        padding: int | None = None,
        seed: int = 7,
    ) -> None:
        if min(input_channels, output_channels, kernel_size, stride) < 1:
            raise ValueError("convolution dimensions and stride must be positive")
        self.input_channels = input_channels
        self.output_channels = output_channels
        self.kernel_size = kernel_size
        self.stride = stride
        self.padding = kernel_size // 2 if padding is None else padding
        if self.padding < 0 or self.padding > kernel_size:
            raise ValueError("convolution padding is outside supported bounds")
        rng = random.Random(seed)
        fan_in = input_channels * kernel_size * kernel_size
        scale = math.sqrt(2.0 / fan_in)
        self.weight = Tensor(
            [[rng.uniform(-scale, scale) for _ in range(output_channels)] for _ in range(fan_in)],
            True,
        )
        self.bias = Tensor([[0.0] * output_channels], True)

    def __call__(self, feature: FeatureMap) -> FeatureMap:
        if feature.channels != self.input_channels:
            raise ValueError("Conv2d input channel count mismatch")
        batch, channels, height, width = (
            feature.batch_size, feature.channels, feature.height, feature.width
        )
        kernel, stride, padding = self.kernel_size, self.stride, self.padding
        out_h = (height + 2 * padding - kernel) // stride + 1
        out_w = (width + 2 * padding - kernel) // stride + 1
        if out_h < 1 or out_w < 1:
            raise ValueError("Conv2d kernel produces an empty feature map")
        positions = out_h * out_w
        input_plane = height * width
        patch_width = channels * kernel * kernel
        patches: list[list[float]] = []
        for batch_index in range(batch):
            source = feature.tensor.data[batch_index]
            for oy in range(out_h):
                for ox in range(out_w):
                    patch: list[float] = []
                    for channel in range(channels):
                        channel_base = channel * input_plane
                        for ky in range(kernel):
                            iy = oy * stride + ky - padding
                            for kx in range(kernel):
                                ix = ox * stride + kx - padding
                                if 0 <= iy < height and 0 <= ix < width:
                                    patch.append(source[channel_base + iy * width + ix])
                                else:
                                    patch.append(0.0)
                    patches.append(patch)

        def patch_backward() -> None:
            if not feature.tensor.requires_grad or patch_tensor.grad is None:
                return
            grad = _ensure_grad(feature.tensor)
            row_index = 0
            for batch_index in range(batch):
                for oy in range(out_h):
                    for ox in range(out_w):
                        patch_grad = patch_tensor.grad[row_index]
                        cursor = 0
                        for channel in range(channels):
                            channel_base = channel * input_plane
                            for ky in range(kernel):
                                iy = oy * stride + ky - padding
                                for kx in range(kernel):
                                    ix = ox * stride + kx - padding
                                    if 0 <= iy < height and 0 <= ix < width:
                                        grad[batch_index][channel_base + iy * width + ix] += patch_grad[cursor]
                                    cursor += 1
                        row_index += 1

        patch_tensor = _make_op(patches, (feature.tensor,), patch_backward)
        convolved = patch_tensor @ self.weight + self.bias
        data: list[list[float]] = []
        for batch_index in range(batch):
            row = [0.0] * (self.output_channels * positions)
            for position in range(positions):
                source_row = convolved.data[batch_index * positions + position]
                for channel in range(self.output_channels):
                    row[channel * positions + position] = source_row[channel]
            data.append(row)

        def pack_backward() -> None:
            if not convolved.requires_grad or packed.grad is None:
                return
            grad = _ensure_grad(convolved)
            for batch_index in range(batch):
                for position in range(positions):
                    target_row = batch_index * positions + position
                    for channel in range(self.output_channels):
                        grad[target_row][channel] += packed.grad[batch_index][channel * positions + position]

        packed = _make_op(data, (convolved,), pack_backward)
        return FeatureMap(packed, self.output_channels, out_h, out_w)

    def named_parameters(self, prefix: str) -> dict[str, Tensor]:
        return {f"{prefix}.weight": self.weight, f"{prefix}.bias": self.bias}


def _feature_relu(feature: FeatureMap) -> FeatureMap:
    return FeatureMap(feature.tensor.relu(), feature.channels, feature.height, feature.width)


def _feature_sigmoid(feature: FeatureMap) -> FeatureMap:
    return FeatureMap(feature.tensor.sigmoid(), feature.channels, feature.height, feature.width)


def _feature_tanh(feature: FeatureMap) -> FeatureMap:
    return FeatureMap(feature.tensor.tanh(), feature.channels, feature.height, feature.width)


class LayerNorm:
    def __init__(self, width: int) -> None:
        if width < 1:
            raise ValueError("LayerNorm width must be positive")
        self.width = width
        self.scale = Tensor([[1.0] * width], True)
        self.bias = Tensor([[0.0] * width], True)

    def __call__(self, value: Tensor, epsilon: float = 1e-5) -> Tensor:
        if value.shape[1] != self.width:
            raise ValueError("LayerNorm input width mismatch")
        if epsilon <= 0 or not math.isfinite(epsilon):
            raise ValueError("LayerNorm epsilon must be finite and positive")
        normalized: list[list[float]] = []
        inverse_std: list[float] = []
        for row in value.data:
            mean = sum(row) / self.width
            variance = sum((item - mean) ** 2 for item in row) / self.width
            inv = 1.0 / math.sqrt(variance + epsilon)
            inverse_std.append(inv)
            normalized.append([(item - mean) * inv for item in row])
        output = [
            [normalized[r][c] * self.scale.data[0][c] + self.bias.data[0][c]
             for c in range(self.width)]
            for r in range(value.shape[0])
        ]

        def backward() -> None:
            if out.grad is None:
                return
            value_grad = _ensure_grad(value) if value.requires_grad else None
            scale_grad = _ensure_grad(self.scale) if self.scale.requires_grad else None
            bias_grad = _ensure_grad(self.bias) if self.bias.requires_grad else None
            for row_index in range(value.shape[0]):
                dy = out.grad[row_index]
                dxhat = [dy[c] * self.scale.data[0][c] for c in range(self.width)]
                if scale_grad is not None:
                    for col in range(self.width):
                        scale_grad[0][col] += dy[col] * normalized[row_index][col]
                if bias_grad is not None:
                    for col in range(self.width):
                        bias_grad[0][col] += dy[col]
                if value_grad is not None:
                    mean_dxhat = sum(dxhat) / self.width
                    mean_dxhat_xhat = sum(dxhat[c] * normalized[row_index][c] for c in range(self.width)) / self.width
                    inv = inverse_std[row_index]
                    for col in range(self.width):
                        value_grad[row_index][col] += inv * (
                            dxhat[col] - mean_dxhat - normalized[row_index][col] * mean_dxhat_xhat
                        )

        out = _make_op(output, (value, self.scale, self.bias), backward)
        return out

    def named_parameters(self, prefix: str) -> dict[str, Tensor]:
        return {f"{prefix}.scale": self.scale, f"{prefix}.bias": self.bias}


def sinusoidal_time_embedding(timesteps: Sequence[int], width: int) -> Tensor:
    if width < 2:
        raise ValueError("time embedding width must be at least two")
    half = width // 2
    rows: list[list[float]] = []
    for timestep in timesteps:
        if not isinstance(timestep, int) or timestep < 0:
            raise ValueError("timesteps must be nonnegative integers")
        row: list[float] = []
        for index in range(half):
            frequency = math.exp(-math.log(10000.0) * index / max(1, half - 1))
            angle = float(timestep) * frequency
            row.extend((math.sin(angle), math.cos(angle)))
        if width % 2:
            row.append(0.0)
        rows.append(row[:width])
    if not rows:
        raise ValueError("at least one timestep is required")
    return Tensor(rows)


class CaptionTokenizer:
    """Deterministic word-level tokenizer for locally paired image captions."""

    RESERVED = ("<pad>", "<unk>", "<bos>", "<eos>")

    def __init__(self, vocabulary: Sequence[str], max_tokens: int = 64) -> None:
        words = list(vocabulary)
        if len(words) < len(self.RESERVED) or tuple(words[:4]) != self.RESERVED:
            raise ValueError("caption vocabulary must start with PAD/UNK/BOS/EOS tokens")
        if len(set(words)) != len(words) or max_tokens < 4 or max_tokens > MAX_ATTENTION_TOKENS:
            raise ValueError("caption vocabulary or max token count is invalid")
        self.vocabulary = tuple(words)
        self.lookup = {word: index for index, word in enumerate(words)}
        self.max_tokens = max_tokens

    @staticmethod
    def tokenize(caption: str) -> list[str]:
        if not isinstance(caption, str) or len(caption) > 4096:
            raise ValueError("each caption must be text of at most 4096 characters")
        return re.findall(r"[\w']+", caption.casefold(), flags=re.UNICODE)

    @classmethod
    def fit(
        cls,
        captions: Sequence[str],
        max_vocab: int = 4096,
        max_tokens: int = 64,
    ) -> CaptionTokenizer:
        if not captions or max_vocab < len(cls.RESERVED) or max_vocab > 32768:
            raise ValueError("caption corpus or vocabulary size is outside bounds")
        frequencies: dict[str, int] = {}
        for caption in captions:
            for token in cls.tokenize(caption):
                frequencies[token] = frequencies.get(token, 0) + 1
        ordered = sorted(frequencies.items(), key=lambda item: (-item[1], item[0]))
        vocabulary = list(cls.RESERVED)
        vocabulary.extend(
            token for token, _count in ordered
            if token not in cls.RESERVED
        )
        return cls(vocabulary[:max_vocab], max_tokens)

    def encode_batch(self, captions: Sequence[str]) -> tuple[list[list[int]], list[list[bool]]]:
        if not captions:
            raise ValueError("at least one caption is required")
        token_rows: list[list[int]] = []
        masks: list[list[bool]] = []
        for caption in captions:
            words = self.tokenize(caption)
            body = [self.lookup.get(word, 1) for word in words[:self.max_tokens - 2]]
            sequence = [2] + body + [3]
            valid = len(sequence)
            sequence.extend([0] * (self.max_tokens - valid))
            token_rows.append(sequence)
            masks.append([True] * valid + [False] * (self.max_tokens - valid))
        return token_rows, masks


class TextConditioner(Model):
    """Trainable token and position embeddings for locally captioned image datasets."""

    name = "Reaper Caption Embeddings"
    model_id = "reaper-caption-embeddings-v1"

    def __init__(
        self,
        vocabulary_size: int,
        embedding_width: int,
        max_tokens: int = 64,
        seed: int = 601,
    ) -> None:
        if vocabulary_size < 4 or vocabulary_size > 32768:
            raise ValueError("caption vocabulary size must be in 4..32768")
        if embedding_width < 4 or max_tokens < 4 or max_tokens > MAX_ATTENTION_TOKENS:
            raise ValueError("caption embedding width or token budget is invalid")
        rng = random.Random(seed)
        self.vocabulary_size = vocabulary_size
        self.embedding_width = embedding_width
        self.max_tokens = max_tokens
        self.embedding = Tensor([
            [rng.uniform(-0.04, 0.04) for _ in range(embedding_width)]
            for _ in range(vocabulary_size)
        ], True)
        self.position = Tensor([
            [rng.uniform(-0.02, 0.02) for _ in range(embedding_width)]
            for _ in range(max_tokens)
        ], True)
        self.norm = LayerNorm(embedding_width)

    def __call__(self, token_ids: Sequence[Sequence[int]]) -> Tensor:
        if not token_ids:
            raise ValueError("caption token batch is empty")
        sequence_length = len(token_ids[0])
        if not 1 <= sequence_length <= self.max_tokens:
            raise ValueError("caption sequence length exceeds the model token budget")
        if any(len(row) != sequence_length for row in token_ids):
            raise ValueError("caption token rows must have equal length")
        flat_ids: list[int] = []
        position_ids: list[int] = []
        for row in token_ids:
            for position, token in enumerate(row):
                if not isinstance(token, int) or isinstance(token, bool) or not 0 <= token < self.vocabulary_size:
                    raise ValueError("caption token id is outside the learned vocabulary")
                flat_ids.append(token)
                position_ids.append(position)
        word_vectors = self.embedding.rows(flat_ids)
        position_vectors = self.position.rows(position_ids)
        return self.norm(word_vectors + position_vectors)

    def named_parameters(self) -> dict[str, Tensor]:
        return {
            "embedding": self.embedding,
            "position": self.position,
            **self.norm.named_parameters("norm"),
        }


class MultiHeadAttention:
    """Differentiable multi-head self/cross-attention over bounded image tokens."""

    def __init__(
        self,
        query_width: int,
        heads: int,
        rng: random.Random,
        context_width: int | None = None,
        max_tokens: int = MAX_ATTENTION_TOKENS,
    ) -> None:
        context_width = query_width if context_width is None else context_width
        if query_width < 1 or heads < 1 or query_width % heads:
            raise ValueError("attention width must be divisible by a positive head count")
        if context_width < 1 or max_tokens < 1:
            raise ValueError("attention context width and token budget must be positive")
        self.query_width = query_width
        self.context_width = context_width
        self.heads = heads
        self.head_width = query_width // heads
        self.max_tokens = max_tokens
        self.query = Linear(query_width, query_width, rng)
        self.key = Linear(context_width, query_width, rng)
        self.value = Linear(context_width, query_width, rng)
        self.output = Linear(query_width, query_width, rng)
        self.norm = LayerNorm(query_width)

    def __call__(
        self,
        feature: FeatureMap,
        context: Tensor | None = None,
        context_length: int | None = None,
        context_mask: Sequence[Sequence[bool]] | None = None,
    ) -> FeatureMap:
        query_length = feature.height * feature.width
        if query_length > self.max_tokens:
            raise ValueError(
                f"attention query has {query_length} tokens; limit is {self.max_tokens}"
            )
        query_tokens = feature_map_to_tokens(feature)
        if context is None:
            context_tokens = query_tokens
            context_length = query_length
        else:
            if context_length is None or context_length < 1:
                raise ValueError("cross-attention requires an explicit context_length")
            if context.shape[0] != feature.batch_size * context_length:
                raise ValueError("cross-attention context rows do not match batch * context_length")
            if context.shape[1] != self.context_width:
                raise ValueError("cross-attention context width mismatch")
            if context_length > self.max_tokens:
                raise ValueError("cross-attention context exceeds the token budget")
            if context_mask is not None:
                if len(context_mask) != feature.batch_size or any(
                    len(mask) != context_length or not any(mask) for mask in context_mask
                ):
                    raise ValueError("cross-attention mask must contain one non-empty mask per batch item")

        queries = self.query(query_tokens)
        keys = self.key(context_tokens)
        values = self.value(context_tokens)
        batch_outputs: list[Tensor] = []
        scale = 1.0 / math.sqrt(self.head_width)
        for batch_index in range(feature.batch_size):
            query_indices = list(range(batch_index * query_length, (batch_index + 1) * query_length))
            key_indices = list(range(batch_index * context_length, (batch_index + 1) * context_length))
            query_batch = queries.rows(query_indices)
            key_batch = keys.rows(key_indices)
            value_batch = values.rows(key_indices)
            head_outputs: list[Tensor] = []
            for head in range(self.heads):
                start = head * self.head_width
                end = start + self.head_width
                q = query_batch.slice_columns(start, end)
                k = key_batch.slice_columns(start, end)
                v = value_batch.slice_columns(start, end)
                scores = (q @ k.T) * scale
                row_masks = None
                if context_mask is not None:
                    row_masks = [context_mask[batch_index] for _ in range(query_length)]
                probabilities = _softmax_rows(scores, row_masks)
                head_outputs.append(probabilities @ v)
            batch_outputs.append(_concat_columns(head_outputs))
        attended = _concat_rows(batch_outputs)
        projected = self.output(attended)
        normalized = self.norm(projected + query_tokens)
        return tokens_to_feature_map(normalized, feature.batch_size, feature.height, feature.width)

    def named_parameters(self, prefix: str) -> dict[str, Tensor]:
        result: dict[str, Tensor] = {}
        result.update(self.query.named_parameters(f"{prefix}.query"))
        result.update(self.key.named_parameters(f"{prefix}.key"))
        result.update(self.value.named_parameters(f"{prefix}.value"))
        result.update(self.output.named_parameters(f"{prefix}.output"))
        result.update(self.norm.named_parameters(f"{prefix}.norm"))
        return result


class ResidualConvBlock:
    def __init__(
        self,
        input_channels: int,
        output_channels: int,
        time_width: int,
        rng: random.Random,
        seed: int,
    ) -> None:
        self.conv1 = Conv2d(input_channels, output_channels, 3, padding=1, seed=seed)
        self.conv2 = Conv2d(output_channels, output_channels, 3, padding=1, seed=seed + 1)
        self.skip = None if input_channels == output_channels else Conv2d(
            input_channels, output_channels, 1, padding=0, seed=seed + 2
        )
        self.time_projection = Linear(time_width, output_channels, rng)

    def __call__(self, feature: FeatureMap, time_embedding: Tensor) -> FeatureMap:
        hidden = _feature_relu(self.conv1(feature))
        condition = self.time_projection(time_embedding)
        hidden = _feature_relu(add_channel_condition(hidden, condition))
        hidden = self.conv2(hidden)
        residual = feature if self.skip is None else self.skip(feature)
        return _feature_relu(_feature_add(hidden, residual))

    def named_parameters(self, prefix: str) -> dict[str, Tensor]:
        result = {}
        result.update(self.conv1.named_parameters(f"{prefix}.conv1"))
        result.update(self.conv2.named_parameters(f"{prefix}.conv2"))
        result.update(self.time_projection.named_parameters(f"{prefix}.time"))
        if self.skip is not None:
            result.update(self.skip.named_parameters(f"{prefix}.skip"))
        return result


class ReaperDiffusionUNet(Model):
    """Compact residual convolutional denoiser with bottleneck self-attention."""

    name = "Reaper Diffusion U-Net"
    model_id = "reaper-latent-ddpm-v2"

    def __init__(
        self,
        image_shape: FeatureShape,
        base_channels: int = 8,
        time_width: int = 32,
        heads: int = 4,
        seed: int = 101,
        vocabulary_size: int = 0,
        max_text_tokens: int = 64,
    ) -> None:
        if base_channels < 4 or base_channels > 32 or time_width < 8:
            raise ValueError("U-Net channels/time embedding are outside the reference profile")
        if heads < 1 or (base_channels * 2) % heads:
            raise ValueError("attention head count must divide the U-Net bottleneck channels")
        if image_shape.height < 2 or image_shape.width < 2:
            raise ValueError("diffusion latent map must be at least 2x2")
        rng = random.Random(seed)
        self.image_shape = image_shape
        self.base_channels = base_channels
        self.time_width = time_width
        self.heads = heads
        if vocabulary_size < 0 or vocabulary_size > 32768:
            raise ValueError("text vocabulary size must be zero (unconditional) or in 4..32768")
        self.vocabulary_size = vocabulary_size
        self.max_text_tokens = max_text_tokens
        self.text_conditioner = (
            TextConditioner(vocabulary_size, base_channels * 2, max_text_tokens, seed + 70)
            if vocabulary_size else None
        )
        self.cross_attention = (
            MultiHeadAttention(
                base_channels * 2, heads, rng,
                context_width=base_channels * 2,
                max_tokens=MAX_ATTENTION_TOKENS,
            )
            if vocabulary_size else None
        )
        self.time1 = Linear(time_width, time_width, rng)
        self.time2 = Linear(time_width, time_width, rng)
        self.input = Conv2d(image_shape.channels, base_channels, 3, padding=1, seed=seed + 1)
        self.block1 = ResidualConvBlock(base_channels, base_channels, time_width, rng, seed + 10)
        self.down = Conv2d(base_channels, base_channels * 2, 3, stride=1, padding=1, seed=seed + 20)
        self.block2 = ResidualConvBlock(base_channels * 2, base_channels * 2, time_width, rng, seed + 30)
        self.attention = MultiHeadAttention(base_channels * 2, heads, rng)
        self.up = Conv2d(base_channels * 2, base_channels, 3, padding=1, seed=seed + 40)
        self.block3 = ResidualConvBlock(base_channels, base_channels, time_width, rng, seed + 50)
        self.output = Conv2d(base_channels, image_shape.channels, 3, padding=1, seed=seed + 60)

    def __call__(
        self,
        noisy: Tensor | Any,
        timesteps: Sequence[int],
        token_ids: Sequence[Sequence[int]] | None = None,
        token_masks: Sequence[Sequence[bool]] | None = None,
    ) -> Tensor:
        value = noisy if isinstance(noisy, Tensor) else Tensor(noisy)
        if value.shape[1] != self.image_shape.flattened:
            raise ValueError("diffusion U-Net input width does not match its latent shape")
        if len(timesteps) != value.shape[0]:
            raise ValueError("one diffusion timestep is required per image")
        time_embedding = self.time2(self.time1(
            sinusoidal_time_embedding(timesteps, self.time_width)
        ).tanh()).tanh()
        feature = FeatureMap(value, self.image_shape.channels, self.image_shape.height, self.image_shape.width)
        skip = self.block1(_feature_relu(self.input(feature)), time_embedding)
        down = avg_pool2d(skip)
        down = _feature_relu(self.down(down))
        middle = self.block2(down, time_embedding)
        middle = self.attention(middle)
        if self.text_conditioner is not None:
            if token_ids is None or self.cross_attention is None:
                raise ValueError("this DDPM checkpoint requires caption token ids")
            if len(token_ids) != value.shape[0]:
                raise ValueError("caption batch size does not match image batch")
            context = self.text_conditioner(token_ids)
            context_length = len(token_ids[0])
            middle = self.cross_attention(
                middle, context, context_length=context_length, context_mask=token_masks
            )
        elif token_ids is not None or token_masks is not None:
            raise ValueError("unconditional DDPM checkpoint does not accept caption tokens")
        upsampled = nearest_upsample2d(middle)
        upsampled = _feature_relu(self.up(upsampled))
        merged = _feature_add(upsampled, skip)
        decoded = self.block3(merged, time_embedding)
        return self.output(decoded).tensor

    def named_parameters(self) -> dict[str, Tensor]:
        result: dict[str, Tensor] = {}
        result.update(self.time1.named_parameters("time1"))
        result.update(self.time2.named_parameters("time2"))
        result.update(self.input.named_parameters("input"))
        result.update(self.block1.named_parameters("block1"))
        result.update(self.down.named_parameters("down"))
        result.update(self.block2.named_parameters("block2"))
        result.update(self.attention.named_parameters("attention"))
        if self.text_conditioner is not None and self.cross_attention is not None:
            result.update(self.text_conditioner.named_parameters("text_conditioner"))
            result.update(self.cross_attention.named_parameters("cross_attention"))
        result.update(self.up.named_parameters("up"))
        result.update(self.block3.named_parameters("block3"))
        result.update(self.output.named_parameters("output"))
        return result


class ReaperConvVAE(Model):
    """Small convolutional variational autoencoder for NCHW image tensors."""

    name = "Reaper Conv VAE"
    model_id = "reaper-conv-vae-v1"

    def __init__(
        self,
        image_shape: ImageShape,
        latent_channels: int = 4,
        base_channels: int = 8,
        seed: int = 211,
    ) -> None:
        if latent_channels < 1 or latent_channels > 16:
            raise ValueError("VAE latent_channels must be in 1..16")
        if base_channels < 4 or base_channels > 32:
            raise ValueError("VAE base_channels must be in 4..32")
        self.image_shape = image_shape
        self.latent_channels = latent_channels
        self.base_channels = base_channels
        self.latent_height = image_shape.latent_height
        self.latent_width = image_shape.latent_width
        self.latent_features = latent_channels * self.latent_height * self.latent_width
        encoded_features = base_channels * 2 * self.latent_height * self.latent_width
        rng = random.Random(seed)
        self.encoder1 = Conv2d(image_shape.channels, base_channels, 3, padding=1, seed=seed + 1)
        self.encoder2 = Conv2d(base_channels, base_channels * 2, 3, padding=1, seed=seed + 2)
        self.mean_projection = Linear(encoded_features, self.latent_features, rng)
        self.logvar_projection = Linear(encoded_features, self.latent_features, rng)
        self.decoder_projection = Linear(self.latent_features, encoded_features, rng)
        self.decoder1 = Conv2d(base_channels * 2, base_channels, 3, padding=1, seed=seed + 3)
        self.decoder2 = Conv2d(base_channels, base_channels, 3, padding=1, seed=seed + 4)
        self.decoder_out = Conv2d(base_channels, image_shape.channels, 3, padding=1, seed=seed + 5)

    def encode(self, images: Tensor | Any) -> tuple[Tensor, Tensor]:
        value = images if isinstance(images, Tensor) else Tensor(images)
        if value.shape[1] != self.image_shape.flattened:
            raise ValueError("VAE input width does not match the configured image shape")
        feature = FeatureMap(value, self.image_shape.channels, self.image_shape.height, self.image_shape.width)
        hidden = _feature_relu(self.encoder1(feature))
        hidden = avg_pool2d(hidden)
        hidden = _feature_relu(self.encoder2(hidden))
        hidden = avg_pool2d(hidden)
        return (
            self.mean_projection(hidden.tensor),
            _clamp(self.logvar_projection(hidden.tensor), -12.0, 12.0),
        )

    def decode(self, latent: Tensor | Any) -> Tensor:
        value = latent if isinstance(latent, Tensor) else Tensor(latent)
        if value.shape[1] != self.latent_features:
            raise ValueError("VAE latent width does not match the configured latent shape")
        decoded = self.decoder_projection(value)
        feature = FeatureMap(
            decoded, self.base_channels * 2, self.latent_height, self.latent_width
        )
        feature = nearest_upsample2d(feature)
        feature = _feature_relu(self.decoder1(feature))
        feature = nearest_upsample2d(feature)
        feature = _feature_relu(self.decoder2(feature))
        return _feature_tanh(self.decoder_out(feature)).tensor

    def forward(self, images: Tensor | Any, seed: int = 0) -> VAEOutput:
        value = images if isinstance(images, Tensor) else Tensor(images)
        mean, log_variance = self.encode(value)
        rng = random.Random(seed)
        epsilon = Tensor([
            [rng.gauss(0.0, 1.0) for _ in range(self.latent_features)]
            for _ in range(value.shape[0])
        ])
        latent = mean + (log_variance * 0.5).exp() * epsilon
        return VAEOutput(self.decode(latent), mean, log_variance, latent)

    def __call__(self, images: Tensor | Any) -> Tensor:
        return self.forward(images).reconstruction

    def encode_mean(self, images: Tensor | Any) -> Tensor:
        """Deterministic latent encoding used to prepare the diffusion training set."""
        mean, _ = self.encode(images)
        return Tensor(mean.to_list())

    def named_parameters(self) -> dict[str, Tensor]:
        result: dict[str, Tensor] = {}
        for name, layer in (
            ("encoder1", self.encoder1),
            ("encoder2", self.encoder2),
            ("decoder1", self.decoder1),
            ("decoder2", self.decoder2),
            ("decoder_out", self.decoder_out),
        ):
            result.update(layer.named_parameters(name))
        result.update(self.mean_projection.named_parameters("mean"))
        result.update(self.logvar_projection.named_parameters("logvar"))
        result.update(self.decoder_projection.named_parameters("decoder_projection"))
        return result


def vae_loss(output: VAEOutput, target: Tensor, beta: float = 1e-3) -> tuple[Tensor, Tensor, Tensor]:
    if beta < 0 or not math.isfinite(beta):
        raise ValueError("VAE beta must be finite and nonnegative")
    reconstruction = mse_loss(output.reconstruction, target)
    kl = -0.5 * (
        1.0 + output.log_variance - output.mean ** 2 - output.log_variance.exp()
    ).mean()
    return reconstruction + beta * kl, reconstruction, kl


class DiffusionScheduler:
    """Linear-beta DDPM forward/reverse schedule."""

    def __init__(self, timesteps: int = 100, beta_start: float = 1e-4, beta_end: float = 0.02) -> None:
        if timesteps < 2 or timesteps > 1000:
            raise ValueError("DDPM timesteps must be in 2..1000")
        if not (0.0 < beta_start < beta_end < 1.0):
            raise ValueError("DDPM beta schedule must satisfy 0 < start < end < 1")
        self.timesteps = timesteps
        self.betas = [
            beta_start + (beta_end - beta_start) * index / (timesteps - 1)
            for index in range(timesteps)
        ]
        self.alphas = [1.0 - beta for beta in self.betas]
        cumulative = 1.0
        self.alpha_bars: list[float] = []
        for alpha in self.alphas:
            cumulative *= alpha
            self.alpha_bars.append(cumulative)

    def add_noise(self, clean: Tensor, noise: Tensor, timesteps: Sequence[int]) -> Tensor:
        if clean.shape != noise.shape or len(timesteps) != clean.shape[0]:
            raise ValueError("clean/noise tensor shapes and timestep batch must match")
        rows: list[list[float]] = []
        coefficients: list[tuple[float, float]] = []
        for timestep in timesteps:
            if not isinstance(timestep, int) or not 0 <= timestep < self.timesteps:
                raise ValueError("timestep is outside the configured DDPM schedule")
            alpha_bar = self.alpha_bars[timestep]
            coefficients.append((math.sqrt(alpha_bar), math.sqrt(1.0 - alpha_bar)))
        for row in range(clean.shape[0]):
            clean_scale, noise_scale = coefficients[row]
            rows.append([
                clean.data[row][col] * clean_scale + noise.data[row][col] * noise_scale
                for col in range(clean.shape[1])
            ])

        def backward() -> None:
            if out.grad is None:
                return
            clean_grad = _ensure_grad(clean) if clean.requires_grad else None
            noise_grad = _ensure_grad(noise) if noise.requires_grad else None
            for row, (clean_scale, noise_scale) in enumerate(coefficients):
                for col, value in enumerate(out.grad[row]):
                    if clean_grad is not None:
                        clean_grad[row][col] += value * clean_scale
                    if noise_grad is not None:
                        noise_grad[row][col] += value * noise_scale

        out = _make_op(rows, (clean, noise), backward)
        return out


def clip_grad_norm(parameters: Iterable[Tensor], maximum: float = 1.0) -> float:
    if maximum <= 0 or not math.isfinite(maximum):
        raise ValueError("gradient norm limit must be finite and positive")
    squared = 0.0
    params = list(parameters)
    for parameter in params:
        if parameter.grad is not None:
            squared += sum(value * value for row in parameter.grad for value in row)
    norm = math.sqrt(squared)
    if not math.isfinite(norm):
        raise FloatingPointError("gradient norm became non-finite")
    if norm > maximum:
        factor = maximum / (norm + 1e-12)
        for parameter in params:
            if parameter.grad is not None:
                for row in parameter.grad:
                    for index in range(len(row)):
                        row[index] *= factor
    return norm


class VAETrainer:
    def __init__(self, seed: int = 307) -> None:
        self.seed = seed

    def fit(
        self,
        model: ReaperConvVAE,
        images: Tensor,
        *,
        epochs: int = 10,
        batch_size: int = 4,
        learning_rate: float = 1e-3,
        beta: float = 1e-3,
        shuffle: bool = True,
        gradient_clip: float = 1.0,
    ) -> TrainingHistory:
        if images.shape[1] != model.image_shape.flattened:
            raise ValueError("VAE dataset shape mismatch")
        if epochs < 1 or batch_size < 1 or learning_rate <= 0:
            raise ValueError("invalid VAE training dimensions or hyperparameters")
        optimizer = Adam(model.parameters(), learning_rate)
        rng = random.Random(self.seed)
        history: list[dict[str, float]] = []
        for epoch in range(epochs):
            order = list(range(images.shape[0]))
            if shuffle:
                rng.shuffle(order)
            epoch_total = 0.0
            epoch_reconstruction = 0.0
            epoch_kl = 0.0
            batches = 0
            for offset in range(0, len(order), batch_size):
                indexes = order[offset:offset + batch_size]
                batch = images.rows(indexes)
                output = model.forward(batch, seed=self.seed + epoch * 1009 + offset)
                total, reconstruction, kl = vae_loss(output, batch, beta)
                model.zero_grad()
                total.backward()
                clip_grad_norm(model.parameters(), gradient_clip)
                optimizer.step()
                epoch_total += total.data[0][0]
                epoch_reconstruction += reconstruction.data[0][0]
                epoch_kl += kl.data[0][0]
                batches += 1
            history.append({
                "epoch": float(epoch + 1),
                "loss": epoch_total / batches,
                "reconstruction": epoch_reconstruction / batches,
                "kl": epoch_kl / batches,
            })
        return TrainingHistory(history)


class DiffusionTrainer:
    def __init__(self, seed: int = 401) -> None:
        self.seed = seed

    def fit(
        self,
        model: ReaperDiffusionUNet,
        latents: Tensor,
        scheduler: DiffusionScheduler,
        *,
        epochs: int = 10,
        batch_size: int = 4,
        learning_rate: float = 1e-3,
        gradient_clip: float = 1.0,
        token_ids: Sequence[Sequence[int]] | None = None,
        token_masks: Sequence[Sequence[bool]] | None = None,
    ) -> TrainingHistory:
        if latents.shape[1] != model.image_shape.flattened:
            raise ValueError("diffusion dataset shape mismatch")
        if epochs < 1 or batch_size < 1 or learning_rate <= 0:
            raise ValueError("invalid diffusion training dimensions or hyperparameters")
        if model.text_conditioner is not None:
            if token_ids is None or token_masks is None:
                raise ValueError("caption-conditioned DDPM training requires token ids and masks")
            if len(token_ids) != latents.shape[0] or len(token_masks) != latents.shape[0]:
                raise ValueError("caption rows must align one-to-one with the latent dataset")
            if any(len(ids) != model.max_text_tokens for ids in token_ids):
                raise ValueError("caption token rows must match the model token budget")
        elif token_ids is not None or token_masks is not None:
            raise ValueError("unconditional DDPM does not accept caption token batches")
        optimizer = Adam(model.parameters(), learning_rate)
        rng = random.Random(self.seed)
        history: list[dict[str, float]] = []
        for epoch in range(epochs):
            order = list(range(latents.shape[0]))
            rng.shuffle(order)
            total_loss = 0.0
            batches = 0
            for offset in range(0, len(order), batch_size):
                indexes = order[offset:offset + batch_size]
                batch = latents.rows(indexes)
                timesteps = [rng.randrange(scheduler.timesteps) for _ in indexes]
                noise = Tensor([
                    [rng.gauss(0.0, 1.0) for _ in range(batch.shape[1])]
                    for _ in indexes
                ])
                noisy = scheduler.add_noise(batch, noise, timesteps)
                batch_tokens = [token_ids[index] for index in indexes] if token_ids is not None else None
                batch_masks = [token_masks[index] for index in indexes] if token_masks is not None else None
                prediction = model(noisy, timesteps, batch_tokens, batch_masks)
                objective = mse_loss(prediction, noise)
                model.zero_grad()
                objective.backward()
                clip_grad_norm(model.parameters(), gradient_clip)
                optimizer.step()
                total_loss += objective.data[0][0]
                batches += 1
            history.append({"epoch": float(epoch + 1), "loss": total_loss / batches})
        return TrainingHistory(history)


def sample_ddpm(
    model: ReaperDiffusionUNet,
    scheduler: DiffusionScheduler,
    count: int = 1,
    seed: int = 503,
    token_ids: Sequence[Sequence[int]] | None = None,
    token_masks: Sequence[Sequence[bool]] | None = None,
) -> Tensor:
    if count < 1 or count > 16:
        raise ValueError("sample count must be in 1..16")
    if model.text_conditioner is not None:
        if token_ids is None or token_masks is None or len(token_ids) != count or len(token_masks) != count:
            raise ValueError("caption-conditioned sampling requires one token row and mask per sample")
    elif token_ids is not None or token_masks is not None:
        raise ValueError("unconditional DDPM does not accept caption conditions")
    rng = random.Random(seed)
    width = model.image_shape.flattened
    current = Tensor([
        [rng.gauss(0.0, 1.0) for _ in range(width)]
        for _ in range(count)
    ])
    for timestep in reversed(range(scheduler.timesteps)):
        predicted_noise = model(current, [timestep] * count, token_ids, token_masks)
        beta = scheduler.betas[timestep]
        alpha = scheduler.alphas[timestep]
        alpha_bar = scheduler.alpha_bars[timestep]
        mean = (current - predicted_noise * (beta / math.sqrt(1.0 - alpha_bar))) * (1.0 / math.sqrt(alpha))
        if timestep > 0:
            previous_alpha_bar = scheduler.alpha_bars[timestep - 1]
            posterior_variance = beta * (1.0 - previous_alpha_bar) / (1.0 - alpha_bar)
            noise = Tensor([
                [rng.gauss(0.0, 1.0) for _ in range(width)]
                for _ in range(count)
            ])
            current = mean + noise * math.sqrt(max(0.0, posterior_variance))
        else:
            current = mean
        # Sampling is inference-only; do not retain an autograd graph across DDPM steps.
        current = Tensor(current.to_list())
    return Tensor([
        [min(4.0, max(-4.0, value)) for value in row]
        for row in current.data
    ])


def load_image_directory(
    directory: str | Path,
    image_shape: ImageShape,
    max_images: int = MAX_DATASET_IMAGES,
) -> Tensor:
    root = Path(directory).expanduser().resolve()
    if not root.is_dir():
        raise ValueError(f"image dataset directory does not exist: {root}")
    if max_images < 1 or max_images > MAX_DATASET_IMAGES:
        raise ValueError(f"max_images must be in 1..{MAX_DATASET_IMAGES}")
    try:
        from PIL import Image, ImageOps
    except ImportError as exc:
        raise RuntimeError("Pillow is required for image datasets; install ImageForge extras") from exc
    allowed = {".png", ".jpg", ".jpeg", ".webp", ".bmp"}
    files = [
        path for path in sorted(root.rglob("*"))
        if path.is_file() and not path.is_symlink() and path.suffix.casefold() in allowed
    ][:max_images]
    if not files:
        raise ValueError(f"no supported images were found under {root}")
    rows: list[list[float]] = []
    resampling = getattr(Image, "Resampling", Image).LANCZOS
    for path in files:
        try:
            with Image.open(path) as source:
                mode = "L" if image_shape.channels == 1 else "RGB"
                image = ImageOps.fit(
                    ImageOps.exif_transpose(source).convert(mode),
                    (image_shape.width, image_shape.height),
                    method=resampling,
                )
                pixels = list(image.getdata())
        except Exception as exc:
            raise ValueError(f"cannot read training image {path}: {exc}") from exc
        if image_shape.channels == 1:
            rows.append([(float(pixel) / 127.5) - 1.0 for pixel in pixels])
        else:
            red = [(float(pixel[0]) / 127.5) - 1.0 for pixel in pixels]
            green = [(float(pixel[1]) / 127.5) - 1.0 for pixel in pixels]
            blue = [(float(pixel[2]) / 127.5) - 1.0 for pixel in pixels]
            rows.append(red + green + blue)
    return Tensor(rows)


def load_captioned_image_directory(
    directory: str | Path,
    image_shape: ImageShape,
    max_images: int = MAX_DATASET_IMAGES,
) -> tuple[Tensor, list[str]]:
    """Load images with adjacent same-stem UTF-8 .txt caption sidecars."""
    root = Path(directory).expanduser().resolve()
    if not root.is_dir():
        raise ValueError(f"image dataset directory does not exist: {root}")
    if max_images < 1 or max_images > MAX_DATASET_IMAGES:
        raise ValueError(f"max_images must be in 1..{MAX_DATASET_IMAGES}")
    allowed = {".png", ".jpg", ".jpeg", ".webp", ".bmp"}
    files = [
        path for path in sorted(root.rglob("*"))
        if path.is_file() and not path.is_symlink() and path.suffix.casefold() in allowed
    ][:max_images]
    if not files:
        raise ValueError(f"no supported images were found under {root}")
    captions: list[str] = []
    for image_path in files:
        caption_path = image_path.with_suffix(".txt")
        if caption_path.is_symlink() or not caption_path.is_file():
            raise ValueError(f"caption sidecar is required for image: {image_path.name}")
        caption = caption_path.read_text(encoding="utf-8").strip()
        if not caption or len(caption) > 4096:
            raise ValueError(f"caption must contain 1..4096 characters: {caption_path.name}")
        captions.append(caption)
    images = load_image_directory(root, image_shape, max_images)
    if images.shape[0] != len(captions):
        raise RuntimeError("caption/image ordering changed while loading the dataset")
    return images, captions


def encode_dataset_latents(
    vae: ReaperConvVAE,
    images: Tensor,
    batch_size: int = 4,
) -> Tensor:
    if batch_size < 1:
        raise ValueError("latent encoding batch size must be positive")
    latents: list[list[float]] = []
    for offset in range(0, images.shape[0], batch_size):
        batch = images.rows(list(range(offset, min(images.shape[0], offset + batch_size))))
        encoded = vae.encode_mean(batch)
        latents.extend(row[:] for row in encoded.data)
    return Tensor(latents)


def save_tensor_images(
    images: Tensor,
    image_shape: ImageShape,
    output_directory: str | Path,
    prefix: str = "sample",
) -> list[str]:
    if images.shape[1] != image_shape.flattened:
        raise ValueError("generated tensor width does not match image shape")
    try:
        from PIL import Image
    except ImportError as exc:
        raise RuntimeError("Pillow is required to write generated images") from exc
    if not isinstance(prefix, str) or not prefix or len(prefix) > 48 or any(
        not (character.isalnum() or character in {"-", "_"}) for character in prefix
    ):
        raise ValueError("image output prefix must contain only letters, digits, hyphens or underscores")
    destination = Path(output_directory).expanduser()
    destination.mkdir(parents=True, exist_ok=True)
    saved: list[str] = []
    pixels_count = image_shape.height * image_shape.width
    for batch, row in enumerate(images.data):
        pixels: list[Any] = []
        for position in range(pixels_count):
            channels = []
            for channel in range(image_shape.channels):
                value = row[channel * pixels_count + position]
                channels.append(int(round((min(1.0, max(-1.0, value)) + 1.0) * 127.5)))
            pixels.append(channels[0] if image_shape.channels == 1 else tuple(channels))
        mode = "L" if image_shape.channels == 1 else "RGB"
        image = Image.new(mode, (image_shape.width, image_shape.height))
        image.putdata(pixels)
        target = destination / f"{prefix}_{batch + 1:04d}.png"
        image.save(target, format="PNG")
        saved.append(str(target))
    return saved


def _load_vae(path: str | Path) -> tuple[ReaperConvVAE, dict[str, Any]]:
    payload = json.loads(Path(path).read_text(encoding="utf-8"))
    metadata = payload.get("metadata", {})
    config = metadata.get("config") if isinstance(metadata, dict) else None
    if not isinstance(config, dict) or config.get("kind") != "conv_vae":
        raise ValueError("VAE checkpoint does not contain a Reaper Vision ConvVAE config")
    shape = ImageShape(
        int(config["channels"]), int(config["height"]), int(config["width"])
    )
    model = ReaperConvVAE(
        shape,
        latent_channels=int(config["latent_channels"]),
        base_channels=int(config["base_channels"]),
        seed=int(config.get("seed", 211)),
    )
    loaded_metadata = load_checkpoint(model, path)
    return model, loaded_metadata


def _load_diffusion(path: str | Path) -> tuple[ReaperDiffusionUNet, DiffusionScheduler, dict[str, Any]]:
    payload = json.loads(Path(path).read_text(encoding="utf-8"))
    metadata = payload.get("metadata", {})
    config = metadata.get("config") if isinstance(metadata, dict) else None
    if not isinstance(config, dict) or config.get("kind") != "latent_ddpm":
        raise ValueError("diffusion checkpoint does not contain a Reaper latent DDPM config")
    latent_shape = FeatureShape(
        int(config["channels"]), int(config["height"]), int(config["width"])
    )
    model = ReaperDiffusionUNet(
        latent_shape,
        base_channels=int(config["base_channels"]),
        time_width=int(config["time_width"]),
        heads=int(config["heads"]),
        seed=int(config.get("seed", 101)),
        vocabulary_size=len(config.get("vocabulary", [])),
        max_text_tokens=int(config.get("max_text_tokens", 64)),
    )
    loaded_metadata = load_checkpoint(model, path)
    schedule = DiffusionScheduler(
        timesteps=int(config["timesteps"]),
        beta_start=float(config["beta_start"]),
        beta_end=float(config["beta_end"]),
    )
    return model, schedule, loaded_metadata


def train_vae_command(args: argparse.Namespace) -> dict[str, Any]:
    shape = ImageShape(args.channels, args.height, args.width)
    images = load_image_directory(args.data, shape, args.max_images)
    model = ReaperConvVAE(shape, args.latent_channels, args.base_channels, args.seed)
    history = VAETrainer(args.seed).fit(
        model, images, epochs=args.epochs, batch_size=args.batch_size,
        learning_rate=args.learning_rate, beta=args.beta,
    )
    metadata = {
        "kind": "conv_vae",
        "config": {
            "channels": shape.channels, "height": shape.height, "width": shape.width,
            "latent_channels": args.latent_channels, "base_channels": args.base_channels,
            "seed": args.seed,
        },
        "training": {"epochs": args.epochs, "samples": images.shape[0], "final_loss": history.final_loss},
    }
    save_checkpoint(model, args.checkpoint, metadata)
    return {"status": "trained", "checkpoint": str(args.checkpoint), "samples": images.shape[0],
            "final_loss": history.final_loss, "history": history.records}


def train_diffusion_command(args: argparse.Namespace) -> dict[str, Any]:
    vae, _vae_metadata = _load_vae(args.vae_checkpoint)
    tokenizer: CaptionTokenizer | None = None
    token_ids: list[list[int]] | None = None
    token_masks: list[list[bool]] | None = None
    if args.captions:
        images, captions = load_captioned_image_directory(args.data, vae.image_shape, args.max_images)
        tokenizer = CaptionTokenizer.fit(captions, args.max_vocab, args.max_text_tokens)
        token_ids, token_masks = tokenizer.encode_batch(captions)
    else:
        images = load_image_directory(args.data, vae.image_shape, args.max_images)
    latents = encode_dataset_latents(vae, images, args.batch_size)
    latent_shape = FeatureShape(
        vae.latent_channels, vae.image_shape.latent_height, vae.image_shape.latent_width
    )
    vocabulary = list(tokenizer.vocabulary) if tokenizer is not None else []
    model = ReaperDiffusionUNet(
        latent_shape,
        base_channels=args.base_channels,
        time_width=args.time_width,
        heads=args.heads,
        seed=args.seed,
        vocabulary_size=len(vocabulary),
        max_text_tokens=args.max_text_tokens,
    )
    scheduler = DiffusionScheduler(args.timesteps, args.beta_start, args.beta_end)
    history = DiffusionTrainer(args.seed).fit(
        model, latents, scheduler, epochs=args.epochs, batch_size=args.batch_size,
        learning_rate=args.learning_rate, token_ids=token_ids, token_masks=token_masks,
    )
    config = {
        "channels": vae.latent_channels,
        "height": vae.image_shape.latent_height,
        "width": vae.image_shape.latent_width,
        "base_channels": args.base_channels, "time_width": args.time_width,
        "heads": args.heads, "timesteps": args.timesteps,
        "beta_start": args.beta_start, "beta_end": args.beta_end,
        "seed": args.seed,
        "vocabulary": vocabulary,
        "max_text_tokens": args.max_text_tokens,
    }
    metadata = {
        "kind": "latent_ddpm",
        "config": config,
        "vae_checkpoint": str(Path(args.vae_checkpoint).expanduser()),
        "training": {
            "epochs": args.epochs,
            "samples": latents.shape[0],
            "final_loss": history.final_loss,
            "conditioning": "caption_cross_attention" if tokenizer is not None else "unconditional",
        },
    }
    save_checkpoint(model, args.checkpoint, metadata)
    return {
        "status": "trained",
        "checkpoint": str(args.checkpoint),
        "samples": latents.shape[0],
        "conditioning": "caption_cross_attention" if tokenizer is not None else "unconditional",
        "vocabulary_size": len(vocabulary),
        "final_loss": history.final_loss,
        "history": history.records,
    }


def sample_command(args: argparse.Namespace) -> dict[str, Any]:
    vae, _ = _load_vae(args.vae_checkpoint)
    model, scheduler, diffusion_metadata = _load_diffusion(args.diffusion_checkpoint)
    expected_shape = FeatureShape(
        vae.latent_channels, vae.image_shape.latent_height, vae.image_shape.latent_width
    )
    if model.image_shape != expected_shape:
        raise ValueError("diffusion checkpoint latent geometry does not match the selected VAE checkpoint")
    token_ids = None
    token_masks = None
    if model.text_conditioner is not None:
        if not args.prompt:
            raise ValueError("this caption-conditioned DDPM checkpoint requires --prompt")
        config = diffusion_metadata["config"]
        tokenizer = CaptionTokenizer(config["vocabulary"], model.max_text_tokens)
        token_ids, token_masks = tokenizer.encode_batch([args.prompt] * args.count)
    elif args.prompt:
        raise ValueError("this DDPM checkpoint is unconditional and cannot use a prompt")
    latent = sample_ddpm(
        model, scheduler, args.count, args.seed, token_ids=token_ids, token_masks=token_masks
    )
    images = vae.decode(latent)
    paths = save_tensor_images(images, vae.image_shape, args.output, "reaper-ddpm")
    return {
        "status": "sampled",
        "images": paths,
        "seed": args.seed,
        "count": args.count,
        "conditioning": "caption_cross_attention" if token_ids is not None else "unconditional",
    }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-vision",
        description="Train and sample Reaper convolutional VAE and latent DDPM models",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    vae = commands.add_parser("train-vae", help="train a convolutional VAE on a local image directory")
    vae.add_argument("--data", required=True)
    vae.add_argument("--checkpoint", required=True)
    vae.add_argument("--width", type=int, default=16)
    vae.add_argument("--height", type=int, default=16)
    vae.add_argument("--channels", type=int, choices=(1, 3), default=3)
    vae.add_argument("--latent-channels", type=int, default=4)
    vae.add_argument("--base-channels", type=int, default=8)
    vae.add_argument("--epochs", type=int, default=10)
    vae.add_argument("--batch-size", type=int, default=4)
    vae.add_argument("--learning-rate", type=float, default=1e-3)
    vae.add_argument("--beta", type=float, default=1e-3)
    vae.add_argument("--max-images", type=int, default=512)
    vae.add_argument("--seed", type=int, default=211)

    diffusion = commands.add_parser("train-diffusion", help="train a latent DDPM denoiser using a trained VAE")
    diffusion.add_argument("--data", required=True)
    diffusion.add_argument("--vae-checkpoint", required=True)
    diffusion.add_argument("--checkpoint", required=True)
    diffusion.add_argument("--base-channels", type=int, default=8)
    diffusion.add_argument("--time-width", type=int, default=32)
    diffusion.add_argument("--heads", type=int, default=4)
    diffusion.add_argument("--epochs", type=int, default=10)
    diffusion.add_argument("--batch-size", type=int, default=4)
    diffusion.add_argument("--learning-rate", type=float, default=1e-3)
    diffusion.add_argument("--timesteps", type=int, default=100)
    diffusion.add_argument("--beta-start", type=float, default=1e-4)
    diffusion.add_argument("--beta-end", type=float, default=0.02)
    diffusion.add_argument("--max-images", type=int, default=512)
    diffusion.add_argument("--captions", action="store_true", help="require same-stem .txt captions and train cross-attention conditioning")
    diffusion.add_argument("--max-vocab", type=int, default=4096)
    diffusion.add_argument("--max-text-tokens", type=int, default=64)
    diffusion.add_argument("--seed", type=int, default=401)

    sample = commands.add_parser("sample", help="sample a latent DDPM checkpoint and decode images")
    sample.add_argument("--vae-checkpoint", required=True)
    sample.add_argument("--diffusion-checkpoint", required=True)
    sample.add_argument("--output", required=True)
    sample.add_argument("--count", type=int, default=1)
    sample.add_argument("--prompt", help="required for caption-conditioned DDPM checkpoints")
    sample.add_argument("--seed", type=int, default=503)
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "train-vae":
            result = train_vae_command(args)
        elif args.command == "train-diffusion":
            result = train_diffusion_command(args)
        else:
            result = sample_command(args)
        print(json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False))
        return 0
    except (OSError, ValueError, RuntimeError, KeyError) as exc:
        parser.exit(2, f"reaper-vision: {exc}\n")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
