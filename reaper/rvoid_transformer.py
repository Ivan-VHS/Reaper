"""RVoid Transformer: self-contained, offline decoder-only Transformer for Reaper.

The implementation uses Python's standard library only. It trains from local source
files, learns byte-level next-token prediction with backpropagation and AdamW, and
stores a checksummed local checkpoint. It intentionally ships no pretrained weights.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import hashlib
import json
import math
import os
from pathlib import Path
import random
import re
import stat
import struct
import tempfile
from typing import Iterable, Sequence


SCHEMA = "rvoid.decoder-transformer.v1"
TOKENIZER_SCHEMA = "rvoid.byte-fallback.v1"
MAGIC = b"RVOIDTR1"
BOS = 256
EOS = 257
VOCAB_SIZE = 260
MAX_DOCUMENTS = 20_000
MAX_FILE_BYTES = 1_000_000
MAX_CORPUS_BYTES = 64 * 1024 * 1024
MAX_TRAINING_BYTES = MAX_CORPUS_BYTES
MAX_SEQUENCE_TOKENS = 512
MAX_TRAINING_WINDOWS = 2048
MAX_GENERATION_TOKENS = 8192
MAX_CHECKPOINT_BYTES = 96 * 1024 * 1024
MAX_PARAMETER_COUNT = 2_000_000
MAX_PROMPT_BYTES = 64_000
SOURCE_EXTENSIONS = frozenset({
    ".rpr", ".most", ".py", ".c", ".h", ".cc", ".cpp", ".hpp",
    ".cs", ".js", ".mjs", ".ts", ".tsx", ".json", ".md", ".txt",
})
EXCLUDED_DIRECTORIES = frozenset({
    ".git", ".hg", ".svn", ".venv", "venv", "env", "__pycache__",
    "node_modules", "dist", "build", "target", ".idea", ".vscode",
    ".pytest_cache", ".mypy_cache", "coverage", "vendor", "third_party",
})
SECRET_PATTERN = re.compile(
    r"(?i)(?:api[_-]?key|secret|password|access[_-]?token|private[_-]?key)"
    r"\s*(?::=|=|:)\s*['\"][^'\"]{8,}['\"]"
)


class RVoidTransformerError(ValueError):
    """Invalid Transformer configuration, local corpus, checkpoint or request."""


@dataclass(frozen=True)
class TransformerConfig:
    d_model: int = 32
    n_layers: int = 2
    n_heads: int = 4
    n_kv_heads: int = 2
    d_ff: int = 64
    max_seq_len: int = 256
    rope_theta: float = 10000.0
    rms_epsilon: float = 1e-5

    def validate(self) -> None:
        integer_fields = (self.d_model, self.n_layers, self.n_heads,
                          self.n_kv_heads, self.d_ff, self.max_seq_len)
        if any(isinstance(value, bool) or not isinstance(value, int) for value in integer_fields):
            raise RVoidTransformerError("Transformer dimensions must be integers")
        if not 16 <= self.d_model <= 256:
            raise RVoidTransformerError("d_model must be in 16..256")
        if not 1 <= self.n_layers <= 6:
            raise RVoidTransformerError("n_layers must be in 1..6")
        if not 1 <= self.n_heads <= 8 or self.d_model % self.n_heads:
            raise RVoidTransformerError("n_heads must divide d_model and be in 1..8")
        if not 1 <= self.n_kv_heads <= self.n_heads or self.n_heads % self.n_kv_heads:
            raise RVoidTransformerError("n_kv_heads must divide n_heads")
        if self.d_model // self.n_heads < 4 or (self.d_model // self.n_heads) % 2:
            raise RVoidTransformerError("head dimension must be even and at least 4 for RoPE")
        if not self.d_model <= self.d_ff <= self.d_model * 8:
            raise RVoidTransformerError("d_ff must be between d_model and 8*d_model")
        if not 16 <= self.max_seq_len <= MAX_SEQUENCE_TOKENS:
            raise RVoidTransformerError(f"max_seq_len must be in 16..{MAX_SEQUENCE_TOKENS}")
        if not math.isfinite(self.rope_theta) or self.rope_theta <= 1.0:
            raise RVoidTransformerError("rope_theta must be finite and greater than 1")
        if not math.isfinite(self.rms_epsilon) or not 0.0 < self.rms_epsilon < 0.1:
            raise RVoidTransformerError("rms_epsilon must be finite and in (0, 0.1)")

    @classmethod
    def from_dict(cls, value: object) -> "TransformerConfig":
        if not isinstance(value, dict):
            raise RVoidTransformerError("checkpoint Transformer config is invalid")
        try:
            config = cls(**value)
        except (TypeError, ValueError) as error:
            raise RVoidTransformerError(f"checkpoint Transformer config is invalid: {error}") from error
        config.validate()
        return config


@dataclass(frozen=True)
class TransformerTrainingReport:
    documents: int
    source_bytes: int
    training_tokens: int
    vocabulary_size: int
    steps: int
    initial_loss: float
    final_loss: float
    validation_loss: float
    checkpoint_sha256: str


@dataclass(frozen=True)
class TransformerGeneration:
    text: str
    generated_tokens: int
    stopped_on_eos: bool
    model_id: str


class RVoidByteTokenizer:
    """Lossless UTF-8 byte tokenizer with a stable 260-token vocabulary."""

    schema = TOKENIZER_SCHEMA

    @staticmethod
    def encode(text: str) -> list[int]:
        if not isinstance(text, str):
            raise TypeError("RVoid byte tokenizer expects text")
        return list(text.encode("utf-8"))

    @staticmethod
    def decode(tokens: Sequence[int]) -> str:
        output = bytearray()
        for token in tokens:
            if isinstance(token, bool) or not isinstance(token, int):
                raise TypeError("RVoid byte token IDs must be integers")
            if 0 <= token < 256:
                output.append(token)
        return output.decode("utf-8", errors="replace")


def default_transformer_path() -> Path:
    if os.name == "nt":
        root = Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
    else:
        root = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local" / "share"))
    return root / "Reaper" / "RVoid" / "rvoid-transformer-v1.rvwt"


def _zeros(rows: int, columns: int) -> list[list[float]]:
    return [[0.0] * columns for _ in range(rows)]


def _dot(left: Sequence[float], right: Sequence[float]) -> float:
    return sum(a * b for a, b in zip(left, right))


def _linear_row(source: Sequence[float], weight: Sequence[float], out_size: int) -> list[float]:
    in_size = len(source)
    result = [0.0] * out_size
    for index, value in enumerate(source):
        if value:
            offset = index * out_size
            for column in range(out_size):
                result[column] += value * weight[offset + column]
    return result


def _linear_backward(
    source: Sequence[float], gradient: Sequence[float], weight: Sequence[float],
    weight_gradient: list[float], out_size: int,
) -> list[float]:
    in_size = len(source)
    source_gradient = [0.0] * in_size
    for row, value in enumerate(source):
        offset = row * out_size
        total = 0.0
        for column, grad in enumerate(gradient):
            weight_gradient[offset + column] += value * grad
            total += weight[offset + column] * grad
        source_gradient[row] = total
    return source_gradient


def _rms_norm(vector: Sequence[float], scale: Sequence[float], epsilon: float):
    inverse = 1.0 / math.sqrt(sum(value * value for value in vector) / len(vector) + epsilon)
    output = [vector[index] * inverse * scale[index] for index in range(len(vector))]
    return output, inverse


def _rms_backward(
    vector: Sequence[float], gradient: Sequence[float], scale: Sequence[float],
    inverse: float, scale_gradient: list[float],
) -> list[float]:
    size = len(vector)
    projected = [gradient[index] * scale[index] for index in range(size)]
    dot = sum(projected[index] * vector[index] for index in range(size)) / size
    correction = inverse * inverse * dot
    for index in range(size):
        scale_gradient[index] += gradient[index] * vector[index] * inverse
    return [inverse * (projected[index] - vector[index] * correction) for index in range(size)]


def _silu(value: float) -> float:
    if value >= 0:
        return value / (1.0 + math.exp(-value))
    exponential = math.exp(value)
    return value * exponential / (1.0 + exponential)


def _silu_derivative(value: float) -> float:
    if value >= 0:
        sigmoid = 1.0 / (1.0 + math.exp(-value))
    else:
        exponential = math.exp(value)
        sigmoid = exponential / (1.0 + exponential)
    return sigmoid * (1.0 + value * (1.0 - sigmoid))


def _softmax(values: Sequence[float]) -> list[float]:
    maximum = max(values)
    exponents = [math.exp(value - maximum) for value in values]
    denominator = sum(exponents) or 1.0
    return [value / denominator for value in exponents]


def _rope(vector: Sequence[float], position: int, theta: float) -> list[float]:
    result = list(vector)
    for index in range(0, len(vector), 2):
        frequency = theta ** (-index / len(vector))
        angle = position * frequency
        cosine, sine = math.cos(angle), math.sin(angle)
        first, second = vector[index], vector[index + 1]
        result[index] = first * cosine - second * sine
        result[index + 1] = first * sine + second * cosine
    return result


def _rope_inverse(vector: Sequence[float], position: int, theta: float) -> list[float]:
    result = list(vector)
    for index in range(0, len(vector), 2):
        frequency = theta ** (-index / len(vector))
        angle = position * frequency
        cosine, sine = math.cos(angle), math.sin(angle)
        first, second = vector[index], vector[index + 1]
        result[index] = first * cosine + second * sine
        result[index + 1] = -first * sine + second * cosine
    return result


class RVoidTransformer:
    """Small GPT-style decoder-only Transformer trained on local Reaper source."""

    def __init__(
        self,
        config: TransformerConfig | None = None,
        *,
        model_id: str = "rvoid.reaper.decoder.v1",
        seed: int = 41,
    ) -> None:
        self._np = None
        self._np_parameters = None
        try:
            import numpy as np  # Optional local tensor acceleration; no network or model dependency.
            self._np = np
        except ImportError:
            self._np = None
        if config is None and self._np is None:
            config = TransformerConfig(
                d_model=16, n_layers=1, n_heads=2, n_kv_heads=1,
                d_ff=32, max_seq_len=128,
            )
        self.config = config or TransformerConfig()
        self.config.validate()
        if not isinstance(model_id, str) or not model_id.strip() or len(model_id) > 128:
            raise RVoidTransformerError("model_id must be non-empty text up to 128 characters")
        self.model_id = model_id.strip()
        self.tokenizer = RVoidByteTokenizer()
        self._rng = random.Random(seed)
        self.parameters: dict[str, list[float]] = {}
        self.parameter_shapes: dict[str, tuple[int, ...]] = {}
        self._initialize_parameters()
        self.trained = False
        self.training_documents = 0
        self.training_bytes = 0
        self.training_tokens = 0
        self.training_steps = 0
        self.training_sources: list[str] = []
        self.last_loss = 0.0

    @property
    def _head_dim(self) -> int:
        return self.config.d_model // self.config.n_heads

    @property
    def _kv_dim(self) -> int:
        return self.config.n_kv_heads * self._head_dim

    def _add_parameter(self, name: str, shape: tuple[int, ...], *, scale: float = 0.02, ones: bool = False) -> None:
        count = math.prod(shape)
        if count > MAX_PARAMETER_COUNT:
            raise RVoidTransformerError("model parameter budget exceeded")
        values = [1.0] * count if ones else [self._rng.uniform(-scale, scale) for _ in range(count)]
        self.parameters[name] = values
        self.parameter_shapes[name] = shape

    def _initialize_parameters(self) -> None:
        cfg = self.config
        d, f, kv = cfg.d_model, cfg.d_ff, self._kv_dim
        self._add_parameter("token_embedding", (VOCAB_SIZE, d), scale=0.04)
        for layer in range(cfg.n_layers):
            prefix = f"layer.{layer}."
            self._add_parameter(prefix + "attn_norm", (d,), ones=True)
            self._add_parameter(prefix + "wq", (d, d), scale=math.sqrt(2.0 / (d + d)))
            self._add_parameter(prefix + "wk", (d, kv), scale=math.sqrt(2.0 / (d + kv)))
            self._add_parameter(prefix + "wv", (d, kv), scale=math.sqrt(2.0 / (d + kv)))
            self._add_parameter(prefix + "wo", (d, d), scale=math.sqrt(2.0 / (d + d)))
            self._add_parameter(prefix + "ffn_norm", (d,), ones=True)
            self._add_parameter(prefix + "w_gate", (d, f), scale=math.sqrt(2.0 / (d + f)))
            self._add_parameter(prefix + "w_up", (d, f), scale=math.sqrt(2.0 / (d + f)))
            self._add_parameter(prefix + "w_down", (f, d), scale=math.sqrt(2.0 / (f + d)))
        self._add_parameter("final_norm", (d,), ones=True)
        if sum(len(value) for value in self.parameters.values()) > MAX_PARAMETER_COUNT:
            raise RVoidTransformerError("model parameter budget exceeded")
        self._sync_numpy_from_lists()

    def _sync_numpy_from_lists(self) -> None:
        if self._np is None:
            self._np_parameters = None
            return
        self._np_parameters = {
            name: self._np.asarray(values, dtype=self._np.float64).reshape(self.parameter_shapes[name])
            for name, values in self.parameters.items()
        }

    def _sync_lists_from_numpy(self) -> None:
        if self._np_parameters is None:
            return
        for name, values in self._np_parameters.items():
            self.parameters[name] = values.reshape(-1).tolist()

    def info(self) -> dict[str, object]:
        return {
            "schema": SCHEMA,
            "model_id": self.model_id,
            "tokenizer": TOKENIZER_SCHEMA,
            "architecture": "decoder_only_transformer",
            "attention": "causal_grouped_query_attention",
            "position_encoding": "rope",
            "normalization": "rmsnorm",
            "feed_forward": "swiglu",
            "optimizer": "adamw",
            "vocabulary_size": VOCAB_SIZE,
            "config": self.config.__dict__.copy(),
            "parameters": sum(len(value) for value in self.parameters.values()),
            "documents": self.training_documents,
            "source_bytes": self.training_bytes,
            "training_tokens": self.training_tokens,
            "training_steps": self.training_steps,
            "trained": self.trained,
            "network": False,
            "pretrained_weights": False,
            "tensor_backend": "numpy-local" if self._np_parameters is not None else "python-standard-library",
        }

    def _forward(self, tokens: Sequence[int], *, need_cache: bool = False):
        if self._np_parameters is not None:
            return self._forward_numpy(tokens, need_cache=need_cache)
        return self._forward_python(tokens, need_cache=need_cache)

    def _forward_numpy(self, tokens: Sequence[int], *, need_cache: bool = False):
        np = self._np
        cfg = self.config
        if not tokens or len(tokens) > cfg.max_seq_len:
            raise RVoidTransformerError("Transformer input sequence is empty or exceeds max_seq_len")
        if any(isinstance(token, bool) or not isinstance(token, int) or not 0 <= token < VOCAB_SIZE for token in tokens):
            raise RVoidTransformerError("Transformer input contains an invalid token ID")
        p = self._np_parameters
        d, hdim = cfg.d_model, self._head_dim
        x = p["token_embedding"][np.asarray(tokens, dtype=np.int64)].copy()
        caches = []
        positions = np.arange(len(tokens), dtype=np.float64)[:, None, None]
        pair_indices = np.arange(0, hdim, 2, dtype=np.float64)
        frequencies = np.power(cfg.rope_theta, -pair_indices / hdim)[None, None, :]
        angles = positions * frequencies
        cosine, sine = np.cos(angles), np.sin(angles)
        group_size = cfg.n_heads // cfg.n_kv_heads
        attention_scale = 1.0 / math.sqrt(hdim)
        for layer in range(cfg.n_layers):
            prefix = f"layer.{layer}."
            inv1 = 1.0 / np.sqrt(np.mean(x * x, axis=-1, keepdims=True) + cfg.rms_epsilon)
            norm1 = x * inv1 * p[prefix + "attn_norm"]
            q_raw = (norm1 @ p[prefix + "wq"]).reshape(len(tokens), cfg.n_heads, hdim)
            k_raw = (norm1 @ p[prefix + "wk"]).reshape(len(tokens), cfg.n_kv_heads, hdim)
            v = (norm1 @ p[prefix + "wv"]).reshape(len(tokens), cfg.n_kv_heads, hdim)
            q = np.empty_like(q_raw)
            k = np.empty_like(k_raw)
            q[..., 0::2] = q_raw[..., 0::2] * cosine - q_raw[..., 1::2] * sine
            q[..., 1::2] = q_raw[..., 0::2] * sine + q_raw[..., 1::2] * cosine
            k[..., 0::2] = k_raw[..., 0::2] * cosine - k_raw[..., 1::2] * sine
            k[..., 1::2] = k_raw[..., 0::2] * sine + k_raw[..., 1::2] * cosine
            probabilities = []
            context = np.zeros((len(tokens), cfg.n_heads, hdim), dtype=np.float64)
            causal = np.triu(np.ones((len(tokens), len(tokens)), dtype=bool), k=1)
            for head in range(cfg.n_heads):
                group = head // group_size
                scores = (q[:, head, :] @ k[:, group, :].T) * attention_scale
                scores[causal] = -1e30
                scores -= np.max(scores, axis=-1, keepdims=True)
                probs = np.exp(scores)
                probs /= np.sum(probs, axis=-1, keepdims=True)
                probabilities.append(probs)
                context[:, head, :] = probs @ v[:, group, :]
            context_flat = context.reshape(len(tokens), d)
            attention_output = context_flat @ p[prefix + "wo"]
            residual = x + attention_output
            inv2 = 1.0 / np.sqrt(np.mean(residual * residual, axis=-1, keepdims=True) + cfg.rms_epsilon)
            norm2 = residual * inv2 * p[prefix + "ffn_norm"]
            gates = norm2 @ p[prefix + "w_gate"]
            ups = norm2 @ p[prefix + "w_up"]
            silu = gates / (1.0 + np.exp(-np.clip(gates, -60.0, 60.0)))
            hidden = silu * ups
            x_out = residual + hidden @ p[prefix + "w_down"]
            caches.append({
                "x": x, "norm1": norm1, "inv1": inv1, "q_raw": q_raw, "k_raw": k_raw,
                "q": q, "k": k, "v": v, "probs": probabilities, "context": context_flat,
                "residual": residual, "norm2": norm2, "inv2": inv2,
                "gates": gates, "ups": ups, "silu": silu, "hidden": hidden,
            })
            x = x_out
        final_inv = 1.0 / np.sqrt(np.mean(x * x, axis=-1, keepdims=True) + cfg.rms_epsilon)
        final_norm = x * final_inv * p["final_norm"]
        logits = final_norm @ p["token_embedding"].T
        cache = None
        if need_cache:
            cache = {"tokens": list(tokens), "layers": caches, "states": x,
                     "final_norm": final_norm, "final_inv": final_inv}
        return logits, cache

    def _forward_python(self, tokens: Sequence[int], *, need_cache: bool = False):
        cfg = self.config
        d, hdim = cfg.d_model, self._head_dim
        if not tokens or len(tokens) > cfg.max_seq_len:
            raise RVoidTransformerError("Transformer input sequence is empty or exceeds max_seq_len")
        if any(isinstance(token, bool) or not isinstance(token, int) or not 0 <= token < VOCAB_SIZE for token in tokens):
            raise RVoidTransformerError("Transformer input contains an invalid token ID")
        embedding = self.parameters["token_embedding"]
        states = [embedding[token * d:(token + 1) * d] for token in tokens]
        caches = []

        for layer in range(cfg.n_layers):
            prefix = f"layer.{layer}."
            norm1, inv1 = [], []
            for vector in states:
                normalized, inverse = _rms_norm(vector, self.parameters[prefix + "attn_norm"], cfg.rms_epsilon)
                norm1.append(normalized)
                inv1.append(inverse)
            q_linear = [_linear_row(x, self.parameters[prefix + "wq"], d) for x in norm1]
            k_linear = [_linear_row(x, self.parameters[prefix + "wk"], self._kv_dim) for x in norm1]
            v_linear = [_linear_row(x, self.parameters[prefix + "wv"], self._kv_dim) for x in norm1]
            q = []
            k = []
            for position in range(len(tokens)):
                q.append([
                    _rope(q_linear[position][head * hdim:(head + 1) * hdim], position, cfg.rope_theta)
                    for head in range(cfg.n_heads)
                ])
                k.append([
                    _rope(k_linear[position][head * hdim:(head + 1) * hdim], position, cfg.rope_theta)
                    for head in range(cfg.n_kv_heads)
                ])
            group_size = cfg.n_heads // cfg.n_kv_heads
            attention_probabilities = []
            context = []
            scale = 1.0 / math.sqrt(hdim)
            for position in range(len(tokens)):
                row_probs = []
                row_context = []
                for head in range(cfg.n_heads):
                    group = head // group_size
                    scores = [
                        _dot(q[position][head], k[prior][group]) * scale
                        for prior in range(position + 1)
                    ]
                    probabilities = _softmax(scores)
                    row_probs.append(probabilities)
                    attended = [0.0] * hdim
                    for prior, probability in enumerate(probabilities):
                        base = group * hdim
                        for channel in range(hdim):
                            attended[channel] += probability * v_linear[prior][base + channel]
                    row_context.extend(attended)
                attention_probabilities.append(row_probs)
                context.append(row_context)
            attention_output = [_linear_row(x, self.parameters[prefix + "wo"], d) for x in context]
            residual = [
                [states[pos][channel] + attention_output[pos][channel] for channel in range(d)]
                for pos in range(len(tokens))
            ]
            norm2, inv2 = [], []
            for vector in residual:
                normalized, inverse = _rms_norm(vector, self.parameters[prefix + "ffn_norm"], cfg.rms_epsilon)
                norm2.append(normalized)
                inv2.append(inverse)
            gates = [_linear_row(x, self.parameters[prefix + "w_gate"], cfg.d_ff) for x in norm2]
            ups = [_linear_row(x, self.parameters[prefix + "w_up"], cfg.d_ff) for x in norm2]
            hidden = [
                [_silu(gates[pos][j]) * ups[pos][j] for j in range(cfg.d_ff)]
                for pos in range(len(tokens))
            ]
            feed_forward = [_linear_row(x, self.parameters[prefix + "w_down"], d) for x in hidden]
            output = [
                [residual[pos][channel] + feed_forward[pos][channel] for channel in range(d)]
                for pos in range(len(tokens))
            ]
            caches.append({
                "states": states, "norm1": norm1, "inv1": inv1,
                "q": q, "k": k, "v_linear": v_linear,
                "probs": attention_probabilities, "context": context,
                "residual": residual, "norm2": norm2, "inv2": inv2,
                "gates": gates, "ups": ups, "hidden": hidden,
            })
            states = output

        final_norm, final_inverse = [], []
        final_scale = self.parameters["final_norm"]
        for vector in states:
            normalized, inverse = _rms_norm(vector, final_scale, cfg.rms_epsilon)
            final_norm.append(normalized)
            final_inverse.append(inverse)
        logits = []
        for vector in final_norm:
            row = []
            for token in range(VOCAB_SIZE):
                base = token * d
                row.append(_dot(vector, embedding[base:base + d]))
            logits.append(row)
        result_cache = None
        if need_cache:
            result_cache = {
                "tokens": list(tokens), "layers": caches, "states": states,
                "final_norm": final_norm, "final_inverse": final_inverse,
            }
        return logits, result_cache

    def _loss_and_gradients(self, sequence: Sequence[int]):
        if self._np_parameters is not None:
            return self._loss_and_gradients_numpy(sequence)
        return self._loss_and_gradients_python(sequence)

    def _loss_and_gradients_numpy(self, sequence: Sequence[int]):
        np = self._np
        if len(sequence) < 2:
            raise RVoidTransformerError("training sequence must contain at least two tokens")
        inputs = np.asarray(sequence[:-1], dtype=np.int64)
        targets = np.asarray(sequence[1:], dtype=np.int64)
        logits, cache = self._forward_numpy(inputs.tolist(), need_cache=True)
        length = len(targets)
        logits = logits - np.max(logits, axis=-1, keepdims=True)
        probabilities = np.exp(logits)
        probabilities /= np.sum(probabilities, axis=-1, keepdims=True)
        loss = float(-np.mean(np.log(np.maximum(probabilities[np.arange(length), targets], 1e-12))))
        grad_logits = probabilities
        grad_logits[np.arange(length), targets] -= 1.0
        grad_logits /= length
        p = self._np_parameters
        gradients = {name: np.zeros_like(value) for name, value in p.items()}
        embedding = p["token_embedding"]
        grad_embedding = gradients["token_embedding"]
        grad_final_norm = grad_logits @ embedding
        grad_embedding += grad_logits.T @ cache["final_norm"]
        final_state = cache["states"]
        final_scale = p["final_norm"]
        final_inv = cache["final_inv"]
        projected = grad_final_norm * final_scale
        correction = np.mean(projected * final_state, axis=-1, keepdims=True) * final_inv * final_inv
        grad_state = final_inv * (projected - final_state * correction)
        gradients["final_norm"] += np.sum(grad_final_norm * final_state * final_inv, axis=0)

        cfg = self.config
        d, hdim = cfg.d_model, self._head_dim
        group_size = cfg.n_heads // cfg.n_kv_heads
        scale = 1.0 / math.sqrt(hdim)
        positions = np.arange(length, dtype=np.float64)[:, None, None]
        pair_indices = np.arange(0, hdim, 2, dtype=np.float64)
        frequencies = np.power(cfg.rope_theta, -pair_indices / hdim)[None, None, :]
        angles = positions * frequencies
        cosine, sine = np.cos(angles), np.sin(angles)

        for layer in reversed(range(cfg.n_layers)):
            prefix = f"layer.{layer}."
            c = cache["layers"][layer]
            grad_residual = grad_state.copy()
            grad_hidden = grad_state @ p[prefix + "w_down"].T
            gradients[prefix + "w_down"] += c["hidden"].T @ grad_state
            gates, ups, silu = c["gates"], c["ups"], c["silu"]
            sigmoid = 1.0 / (1.0 + np.exp(-np.clip(gates, -60.0, 60.0)))
            silu_prime = sigmoid * (1.0 + gates * (1.0 - sigmoid))
            grad_gate = grad_hidden * ups * silu_prime
            grad_up = grad_hidden * silu
            gradients[prefix + "w_gate"] += c["norm2"].T @ grad_gate
            gradients[prefix + "w_up"] += c["norm2"].T @ grad_up
            grad_norm2 = grad_gate @ p[prefix + "w_gate"].T + grad_up @ p[prefix + "w_up"].T
            residual = c["residual"]
            inv2 = c["inv2"]
            projected2 = grad_norm2 * p[prefix + "ffn_norm"]
            correction2 = np.mean(projected2 * residual, axis=-1, keepdims=True) * inv2 * inv2
            grad_residual += inv2 * (projected2 - residual * correction2)
            gradients[prefix + "ffn_norm"] += np.sum(grad_norm2 * residual * inv2, axis=0)

            grad_context = (grad_residual @ p[prefix + "wo"].T).reshape(length, cfg.n_heads, hdim)
            gradients[prefix + "wo"] += c["context"].T @ grad_residual
            grad_q_rot = np.zeros_like(c["q"])
            grad_k_rot = np.zeros_like(c["k"])
            grad_v = np.zeros_like(c["v"])
            for head in range(cfg.n_heads):
                group = head // group_size
                probs = c["probs"][head]
                dctx = grad_context[:, head, :]
                value_group = c["v"][:, group, :]
                grad_probs = dctx @ value_group.T
                grad_v[:, group, :] += probs.T @ dctx
                grad_scores = probs * (grad_probs - np.sum(probs * grad_probs, axis=-1, keepdims=True))
                grad_q_rot[:, head, :] = (grad_scores @ c["k"][:, group, :]) * scale
                grad_k_rot[:, group, :] += (grad_scores.T @ c["q"][:, head, :]) * scale
            grad_q_raw = np.empty_like(grad_q_rot)
            grad_k_raw = np.empty_like(grad_k_rot)
            grad_q_raw[..., 0::2] = grad_q_rot[..., 0::2] * cosine + grad_q_rot[..., 1::2] * sine
            grad_q_raw[..., 1::2] = -grad_q_rot[..., 0::2] * sine + grad_q_rot[..., 1::2] * cosine
            grad_k_raw[..., 0::2] = grad_k_rot[..., 0::2] * cosine + grad_k_rot[..., 1::2] * sine
            grad_k_raw[..., 1::2] = -grad_k_rot[..., 0::2] * sine + grad_k_rot[..., 1::2] * cosine
            grad_q_flat = grad_q_raw.reshape(length, d)
            grad_k_flat = grad_k_raw.reshape(length, self._kv_dim)
            grad_v_flat = grad_v.reshape(length, self._kv_dim)
            gradients[prefix + "wq"] += c["norm1"].T @ grad_q_flat
            gradients[prefix + "wk"] += c["norm1"].T @ grad_k_flat
            gradients[prefix + "wv"] += c["norm1"].T @ grad_v_flat
            grad_norm1 = (
                grad_q_flat @ p[prefix + "wq"].T
                + grad_k_flat @ p[prefix + "wk"].T
                + grad_v_flat @ p[prefix + "wv"].T
            )
            x = c["x"]
            inv1 = c["inv1"]
            projected1 = grad_norm1 * p[prefix + "attn_norm"]
            correction1 = np.mean(projected1 * x, axis=-1, keepdims=True) * inv1 * inv1
            grad_state = grad_residual + inv1 * (projected1 - x * correction1)
            gradients[prefix + "attn_norm"] += np.sum(grad_norm1 * x * inv1, axis=0)

        np.add.at(grad_embedding, inputs, grad_state)
        return loss, gradients

    def _loss_and_gradients_python(self, sequence: Sequence[int]):
        if len(sequence) < 2:
            raise RVoidTransformerError("training sequence must contain at least two tokens")
        inputs, targets = sequence[:-1], sequence[1:]
        logits, cache = self._forward(inputs, need_cache=True)
        length = len(targets)
        probabilities: list[list[float]] = []
        loss = 0.0
        logit_gradients = []
        for position, target in enumerate(targets):
            probs = _softmax(logits[position])
            probability = max(probs[target], 1e-12)
            loss -= math.log(probability)
            probs[target] -= 1.0
            logit_gradients.append([value / length for value in probs])
            probabilities.append(probs)
        loss /= length
        cfg = self.config
        d, f, hdim = cfg.d_model, cfg.d_ff, self._head_dim
        gradients = {name: [0.0] * len(value) for name, value in self.parameters.items()}
        embedding = self.parameters["token_embedding"]
        embedding_gradient = gradients["token_embedding"]
        final_norm_gradient = []
        for position in range(length):
            vector = cache["final_norm"][position]
            grad_norm = [0.0] * d
            for token in range(VOCAB_SIZE):
                grad_logit = logit_gradients[position][token]
                base = token * d
                if grad_logit:
                    for channel in range(d):
                        embedding_gradient[base + channel] += grad_logit * vector[channel]
                        grad_norm[channel] += grad_logit * embedding[base + channel]
            final_norm_gradient.append(
                _rms_backward(
                    cache["states"][position], grad_norm, self.parameters["final_norm"],
                    cache["final_inverse"][position], gradients["final_norm"],
                )
            )

        state_gradient = final_norm_gradient
        for layer in reversed(range(cfg.n_layers)):
            prefix = f"layer.{layer}."
            layer_cache = cache["layers"][layer]
            state_in = layer_cache["states"]
            residual = layer_cache["residual"]
            norm2 = layer_cache["norm2"]
            hidden = layer_cache["hidden"]
            gates = layer_cache["gates"]
            ups = layer_cache["ups"]
            residual_gradient = [list(row) for row in state_gradient]
            norm2_gradient = []
            for position in range(length):
                grad_down_input = _linear_backward(
                    hidden[position], state_gradient[position], self.parameters[prefix + "w_down"],
                    gradients[prefix + "w_down"], d,
                )
                gate_gradient = [
                    grad_down_input[index] * ups[position][index] * _silu_derivative(gates[position][index])
                    for index in range(f)
                ]
                up_gradient = [
                    grad_down_input[index] * _silu(gates[position][index])
                    for index in range(f)
                ]
                from_gate = _linear_backward(
                    norm2[position], gate_gradient, self.parameters[prefix + "w_gate"],
                    gradients[prefix + "w_gate"], f,
                )
                from_up = _linear_backward(
                    norm2[position], up_gradient, self.parameters[prefix + "w_up"],
                    gradients[prefix + "w_up"], f,
                )
                grad_norm2 = [from_gate[index] + from_up[index] for index in range(d)]
                from_norm = _rms_backward(
                    residual[position], grad_norm2, self.parameters[prefix + "ffn_norm"],
                    layer_cache["inv2"][position], gradients[prefix + "ffn_norm"],
                )
                residual_gradient[position] = [
                    residual_gradient[position][index] + from_norm[index] for index in range(d)
                ]

            context_gradient = []
            for position in range(length):
                context_gradient.append(_linear_backward(
                    layer_cache["context"][position], residual_gradient[position],
                    self.parameters[prefix + "wo"], gradients[prefix + "wo"], d,
                ))
            q_gradient = [[[0.0] * hdim for _ in range(cfg.n_heads)] for _ in range(length)]
            k_gradient_rotated = [[[0.0] * hdim for _ in range(cfg.n_kv_heads)] for _ in range(length)]
            v_gradient = [[0.0] * self._kv_dim for _ in range(length)]
            group_size = cfg.n_heads // cfg.n_kv_heads
            scale = 1.0 / math.sqrt(hdim)
            for position in range(length):
                for head in range(cfg.n_heads):
                    group = head // group_size
                    base = head * hdim
                    grad_context_head = context_gradient[position][base:base + hdim]
                    probabilities = layer_cache["probs"][position][head]
                    probability_gradients = []
                    for prior, probability in enumerate(probabilities):
                        v_base = group * hdim
                        probability_gradients.append(_dot(grad_context_head, layer_cache["v_linear"][prior][v_base:v_base + hdim]))
                        for channel in range(hdim):
                            v_gradient[prior][v_base + channel] += probability * grad_context_head[channel]
                    projection = sum(
                        probabilities[index] * probability_gradients[index]
                        for index in range(len(probabilities))
                    )
                    for prior, probability in enumerate(probabilities):
                        score_gradient = probability * (probability_gradients[prior] - projection)
                        for channel in range(hdim):
                            q_gradient[position][head][channel] += score_gradient * layer_cache["k"][prior][group][channel] * scale
                            k_gradient_rotated[prior][group][channel] += score_gradient * layer_cache["q"][position][head][channel] * scale
            q_linear_gradient = [[0.0] * d for _ in range(length)]
            k_linear_gradient = [[0.0] * self._kv_dim for _ in range(length)]
            for position in range(length):
                for head in range(cfg.n_heads):
                    inverse_rotated = _rope_inverse(q_gradient[position][head], position, cfg.rope_theta)
                    base = head * hdim
                    q_linear_gradient[position][base:base + hdim] = inverse_rotated
                for head in range(cfg.n_kv_heads):
                    inverse_rotated = _rope_inverse(k_gradient_rotated[position][head], position, cfg.rope_theta)
                    base = head * hdim
                    k_linear_gradient[position][base:base + hdim] = inverse_rotated
            norm1_gradient = []
            for position in range(length):
                from_q = _linear_backward(
                    layer_cache["norm1"][position], q_linear_gradient[position],
                    self.parameters[prefix + "wq"], gradients[prefix + "wq"], d,
                )
                from_k = _linear_backward(
                    layer_cache["norm1"][position], k_linear_gradient[position],
                    self.parameters[prefix + "wk"], gradients[prefix + "wk"], self._kv_dim,
                )
                from_v = _linear_backward(
                    layer_cache["norm1"][position], v_gradient[position],
                    self.parameters[prefix + "wv"], gradients[prefix + "wv"], self._kv_dim,
                )
                grad_norm1 = [from_q[index] + from_k[index] + from_v[index] for index in range(d)]
                from_norm = _rms_backward(
                    state_in[position], grad_norm1, self.parameters[prefix + "attn_norm"],
                    layer_cache["inv1"][position], gradients[prefix + "attn_norm"],
                )
                norm1_gradient.append([
                    residual_gradient[position][index] + from_norm[index] for index in range(d)
                ])
            state_gradient = norm1_gradient

        for position, token in enumerate(inputs):
            base = token * d
            for channel in range(d):
                embedding_gradient[base + channel] += state_gradient[position][channel]
        return loss, gradients

    def _training_windows(self, documents: Sequence[tuple[str, str]]) -> tuple[list[list[int]], int, int]:
        windows: list[list[int]] = []
        source_bytes = 0
        token_count = 0
        seen_windows = 0
        sampler = random.Random(991)
        maximum_windows = self.config.max_seq_len + 1
        for label, source in documents:
            raw = source.encode("utf-8")
            source_bytes += len(raw)
            if not raw:
                continue
            safe_name = Path(label).name.replace("\n", " ").replace("\r", " ")[:160]
            task_prefix = (
                "# RVoid local Transformer task\n"
                f"# Request: Recreate local module {safe_name} in Reaper style.\n"
                "# Generate a complete Reaper program below.\n"
            ).encode("utf-8")
            encoded = [BOS, *task_prefix, *raw, EOS]
            token_count += len(raw)
            if len(encoded) <= maximum_windows:
                candidates = [encoded]
            else:
                candidates = []
                stride = max(8, self.config.max_seq_len // 2)
                start = 0
                while start < len(encoded) - 1:
                    candidate = encoded[start:start + maximum_windows]
                    if len(candidate) >= 2:
                        candidates.append(candidate)
                    if start + maximum_windows >= len(encoded):
                        break
                    start += stride
            for candidate in candidates:
                seen_windows += 1
                if len(windows) < MAX_TRAINING_WINDOWS:
                    windows.append(candidate)
                else:
                    replacement = sampler.randrange(seen_windows)
                    if replacement < MAX_TRAINING_WINDOWS:
                        windows[replacement] = candidate
        if not windows:
            raise RVoidTransformerError("local corpus did not produce any training sequences")
        return windows, source_bytes, token_count

    def train(
        self,
        documents: Iterable[str | tuple[str, str]],
        *,
        steps: int = 100,
        learning_rate: float = 0.001,
        seed: int = 7,
        progress=None,
    ) -> TransformerTrainingReport:
        if isinstance(steps, bool) or not isinstance(steps, int) or not 1 <= steps <= 20_000:
            raise RVoidTransformerError("training steps must be in 1..20000")
        if isinstance(learning_rate, bool) or not isinstance(learning_rate, (int, float)) or not math.isfinite(learning_rate) or not 1e-5 <= learning_rate <= 0.02:
            raise RVoidTransformerError("learning_rate must be finite and in 1e-5..0.02")
        prepared: list[tuple[str, str]] = []
        seen: set[bytes] = set()
        byte_count = 0
        for item in documents:
            if len(prepared) >= MAX_DOCUMENTS:
                raise RVoidTransformerError(f"corpus exceeds {MAX_DOCUMENTS} documents")
            if isinstance(item, tuple):
                label, source = item
            else:
                label, source = "local-memory", item
            if not isinstance(label, str) or not isinstance(source, str):
                raise TypeError("documents must be text or (label, text) pairs")
            encoded = source.encode("utf-8")
            if not encoded or len(encoded) > MAX_FILE_BYTES:
                continue
            digest = hashlib.sha256(encoded).digest()
            if digest in seen:
                continue
            seen.add(digest)
            if byte_count + len(encoded) > MAX_CORPUS_BYTES:
                raise RVoidTransformerError("training corpus byte budget exceeded")
            prepared.append((label[:512], source))
            byte_count += len(encoded)
        if not prepared:
            raise RVoidTransformerError("no eligible local documents were supplied")
        windows, source_bytes, token_count = self._training_windows(prepared)
        if self.training_documents + len(prepared) > MAX_DOCUMENTS:
            raise RVoidTransformerError("cumulative training document budget exceeded")
        if self.training_bytes + source_bytes > MAX_CORPUS_BYTES:
            raise RVoidTransformerError("cumulative training byte budget exceeded")
        if self.training_tokens + token_count > MAX_TRAINING_BYTES:
            raise RVoidTransformerError("cumulative training token budget exceeded")
        rng = random.Random(seed)
        rng.shuffle(windows)
        validation = windows[-max(1, len(windows) // 10):] if len(windows) >= 10 else windows[-1:]
        training = windows[:-len(validation)] if len(windows) > len(validation) else windows
        if not training:
            training = windows
        evaluation = validation or training[:1]
        initial_loss = self._average_loss(training[:min(4, len(training))])
        beta1, beta2, epsilon, weight_decay = 0.9, 0.999, 1e-8, 0.01
        clip_norm = 1.0
        if self._np_parameters is not None:
            np = self._np
            first_moment = {name: np.zeros_like(values) for name, values in self._np_parameters.items()}
            second_moment = {name: np.zeros_like(values) for name, values in self._np_parameters.items()}
            for step in range(1, steps + 1):
                sequence = training[(step - 1) % len(training)]
                loss, gradients = self._loss_and_gradients_numpy(sequence)
                gradient_norm = math.sqrt(sum(float(np.sum(value * value)) for value in gradients.values()))
                if not math.isfinite(loss) or not math.isfinite(gradient_norm):
                    raise RVoidTransformerError("non-finite loss or gradient detected; training stopped")
                clip = clip_norm / max(clip_norm, gradient_norm)
                beta1_correction = 1.0 - beta1 ** step
                beta2_correction = 1.0 - beta2 ** step
                for name, parameters in self._np_parameters.items():
                    value = gradients[name] * clip
                    first_moment[name] = beta1 * first_moment[name] + (1.0 - beta1) * value
                    second_moment[name] = beta2 * second_moment[name] + (1.0 - beta2) * value * value
                    m_hat = first_moment[name] / beta1_correction
                    v_hat = second_moment[name] / beta2_correction
                    parameters -= learning_rate * (m_hat / (np.sqrt(v_hat) + epsilon) + weight_decay * parameters)
                self.training_steps += 1
                self.last_loss = float(loss)
                if progress is not None and (step == 1 or step % 10 == 0 or step == steps):
                    progress("train", step, steps, float(loss))
            self._sync_lists_from_numpy()
        else:
            first_moment = {name: [0.0] * len(values) for name, values in self.parameters.items()}
            second_moment = {name: [0.0] * len(values) for name, values in self.parameters.items()}
            for step in range(1, steps + 1):
                sequence = training[(step - 1) % len(training)]
                loss, gradients = self._loss_and_gradients_python(sequence)
                norm_squared = sum(value * value for values in gradients.values() for value in values)
                gradient_norm = math.sqrt(norm_squared)
                if not math.isfinite(loss) or not math.isfinite(gradient_norm):
                    raise RVoidTransformerError("non-finite loss or gradient detected; training stopped")
                clip = clip_norm / max(clip_norm, gradient_norm)
                beta1_correction = 1.0 - beta1 ** step
                beta2_correction = 1.0 - beta2 ** step
                for name, parameters in self.parameters.items():
                    moment = first_moment[name]
                    variance = second_moment[name]
                    grad = gradients[name]
                    for index in range(len(parameters)):
                        value = grad[index] * clip
                        moment[index] = beta1 * moment[index] + (1.0 - beta1) * value
                        variance[index] = beta2 * variance[index] + (1.0 - beta2) * value * value
                        m_hat = moment[index] / beta1_correction
                        v_hat = variance[index] / beta2_correction
                        parameters[index] -= learning_rate * (m_hat / (math.sqrt(v_hat) + epsilon) + weight_decay * parameters[index])
                self.training_steps += 1
                self.last_loss = loss
                if progress is not None and (step == 1 or step % 10 == 0 or step == steps):
                    progress("train", step, steps, loss)
        final_loss = self._average_loss(training[:min(8, len(training))])
        validation_loss = self._average_loss(evaluation[:min(8, len(evaluation))])
        self.trained = True
        self.training_documents += len(prepared)
        self.training_bytes += source_bytes
        self.training_tokens += token_count
        for label, _source in prepared:
            if len(self.training_sources) < 256 and label not in self.training_sources:
                self.training_sources.append(label)
        return TransformerTrainingReport(
            documents=len(prepared), source_bytes=source_bytes,
            training_tokens=token_count, vocabulary_size=VOCAB_SIZE,
            steps=steps, initial_loss=initial_loss, final_loss=final_loss,
            validation_loss=validation_loss, checkpoint_sha256=self.digest(),
        )
    def _average_loss(self, windows: Sequence[Sequence[int]]) -> float:
        if not windows:
            return 0.0
        values = []
        for sequence in windows:
            inputs, targets = sequence[:-1], sequence[1:]
            logits, _cache = self._forward(inputs)
            if self._np_parameters is not None:
                np = self._np
                shifted = logits - np.max(logits, axis=-1, keepdims=True)
                probabilities = np.exp(shifted)
                probabilities /= np.sum(probabilities, axis=-1, keepdims=True)
                loss = -float(np.mean(np.log(np.maximum(probabilities[np.arange(len(targets)), targets], 1e-12))))
            else:
                loss = 0.0
                for position, target in enumerate(targets):
                    probabilities = _softmax(logits[position])
                    loss -= math.log(max(probabilities[target], 1e-12))
                loss /= len(targets)
            values.append(loss)
        return sum(values) / len(values)

    def train_directory(self, root: str | Path, *, steps: int = 100, learning_rate: float = 0.001, progress=None) -> TransformerTrainingReport:
        base = Path(root).expanduser()
        if base.is_symlink() or not base.is_dir():
            raise RVoidTransformerError("training root must be an existing non-symlink directory")
        resolved = base.resolve()
        documents: list[tuple[str, str]] = []
        byte_count = 0
        visited = 0
        skipped = 0
        for directory, dirnames, filenames in os.walk(resolved, followlinks=False):
            current = Path(directory)
            dirnames[:] = sorted(
                name for name in dirnames
                if name.casefold() not in EXCLUDED_DIRECTORIES and not (current / name).is_symlink()
            )
            for filename in sorted(filenames):
                path = current / filename
                if path.is_symlink() or not path.is_file() or path.suffix.casefold() not in SOURCE_EXTENSIONS:
                    continue
                visited += 1
                if visited > MAX_DOCUMENTS:
                    raise RVoidTransformerError(f"project has more than {MAX_DOCUMENTS} source candidates")
                try:
                    flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
                    descriptor = os.open(path, flags)
                    with os.fdopen(descriptor, "rb") as handle:
                        details = os.fstat(handle.fileno())
                        if not stat.S_ISREG(details.st_mode) or not 0 < details.st_size <= MAX_FILE_BYTES:
                            skipped += 1
                            continue
                        if byte_count + details.st_size > MAX_CORPUS_BYTES:
                            skipped += 1
                            continue
                        raw = handle.read(MAX_FILE_BYTES + 1)
                    if len(raw) != details.st_size:
                        skipped += 1
                        continue
                    source = raw.decode("utf-8")
                except (OSError, UnicodeError):
                    skipped += 1
                    continue
                if SECRET_PATTERN.search(source):
                    skipped += 1
                    continue
                try:
                    relative = path.relative_to(resolved).as_posix()
                except ValueError:
                    skipped += 1
                    continue
                documents.append((relative, source))
                byte_count += len(raw)
                if progress is not None and len(documents) % 100 == 0:
                    progress("scan", len(documents), byte_count, 0.0)
        if not documents:
            raise RVoidTransformerError("no eligible, non-secret UTF-8 source files were found")
        return self.train(documents, steps=steps, learning_rate=learning_rate, progress=progress)

    def generate(
        self,
        prompt: str,
        *,
        max_new_tokens: int = 2048,
        temperature: float = 0.8,
        top_k: int = 32,
        seed: int = 0,
    ) -> TransformerGeneration:
        if not self.trained:
            raise RVoidTransformerError("RVoid Transformer has no trained checkpoint; train it on a local corpus first")
        if not isinstance(prompt, str) or len(prompt.encode("utf-8")) > MAX_PROMPT_BYTES:
            raise RVoidTransformerError(f"prompt must be text up to {MAX_PROMPT_BYTES} UTF-8 bytes")
        if isinstance(max_new_tokens, bool) or not isinstance(max_new_tokens, int) or not 1 <= max_new_tokens <= MAX_GENERATION_TOKENS:
            raise RVoidTransformerError(f"max_new_tokens must be in 1..{MAX_GENERATION_TOKENS}")
        if isinstance(temperature, bool) or not isinstance(temperature, (int, float)) or not math.isfinite(temperature) or not 0.05 <= temperature <= 2.0:
            raise RVoidTransformerError("temperature must be finite and in 0.05..2.0")
        if isinstance(top_k, bool) or not isinstance(top_k, int) or not 1 <= top_k <= VOCAB_SIZE:
            raise RVoidTransformerError(f"top_k must be in 1..{VOCAB_SIZE}")
        tokens = [BOS, *self.tokenizer.encode(prompt)]
        if len(tokens) > self.config.max_seq_len:
            tokens = [BOS, *tokens[-(self.config.max_seq_len - 1):]]
        rng = random.Random(seed)
        generated: list[int] = []
        stopped = False
        for _ in range(max_new_tokens):
            context = tokens[-self.config.max_seq_len:]
            logits, _cache = self._forward(context)
            row = logits[-1]
            scaled = [value / float(temperature) for value in row]
            candidates = sorted(range(EOS + 1), key=lambda token: (-scaled[token], token))[:top_k]
            candidate_probs = _softmax([scaled[token] for token in candidates])
            next_token = rng.choices(candidates, weights=candidate_probs, k=1)[0]
            if next_token == EOS:
                stopped = True
                break
            if next_token == BOS:
                next_token = 10
            generated.append(next_token)
            tokens.append(next_token)
        return TransformerGeneration(
            text=self.tokenizer.decode(generated), generated_tokens=len(generated),
            stopped_on_eos=stopped, model_id=self.model_id,
        )

    def generate_program(
        self,
        specification: str,
        *,
        max_new_tokens: int = 4096,
        temperature: float = 0.7,
        top_k: int = 32,
        seed: int = 0,
    ) -> TransformerGeneration:
        """Generate a whole Reaper source unit from a task-conditioned local prompt."""
        clean = " ".join(str(specification).split())
        if not clean:
            raise RVoidTransformerError("program specification cannot be empty")
        prompt = (
            "# RVoid local Transformer task\n"
            "# Request: " + clean[:4000] + "\n"
            "# Generate a complete Reaper program below.\n"
        )
        return self.generate(
            prompt, max_new_tokens=max_new_tokens,
            temperature=temperature, top_k=top_k, seed=seed,
        )

    def _parameter_manifest(self) -> list[dict[str, object]]:
        manifest = []
        offset = 0
        for name in sorted(self.parameters):
            values = self.parameters[name]
            shape = self.parameter_shapes[name]
            manifest.append({"name": name, "shape": list(shape), "offset": offset, "count": len(values)})
            offset += len(values)
        return manifest

    def _serialized(self) -> tuple[bytes, bytes]:
        values = []
        for name in sorted(self.parameters):
            values.extend(self.parameters[name])
        try:
            parameter_bytes = struct.pack("<" + "f" * len(values), *values)
        except (OverflowError, struct.error) as error:
            raise RVoidTransformerError(f"checkpoint contains invalid parameters: {error}") from error
        metadata = {
            "schema": SCHEMA,
            "model_id": self.model_id,
            "tokenizer": TOKENIZER_SCHEMA,
            "config": self.config.__dict__,
            "training": {
                "trained": self.trained,
                "documents": self.training_documents,
                "bytes": self.training_bytes,
                "tokens": self.training_tokens,
                "steps": self.training_steps,
                "last_loss": self.last_loss,
                "sources": self.training_sources[:256],
            },
            "parameter_manifest": self._parameter_manifest(),
        }
        header = json.dumps(metadata, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
        if len(header) > 1_000_000:
            raise RVoidTransformerError("checkpoint metadata exceeds its size limit")
        body = MAGIC + struct.pack("<I", len(header)) + header + parameter_bytes
        digest = hashlib.sha256(body).digest()
        return body + digest, digest

    def digest(self) -> str:
        _encoded, digest = self._serialized()
        return digest.hex()

    def save(self, path: str | Path | None = None) -> Path:
        if not self.trained:
            raise RVoidTransformerError("cannot save untrained Transformer weights")
        target = Path(path) if path is not None else default_transformer_path()
        if target.is_symlink():
            raise RVoidTransformerError("refusing to replace a symbolic-link checkpoint")
        encoded, _digest = self._serialized()
        if len(encoded) > MAX_CHECKPOINT_BYTES:
            raise RVoidTransformerError("Transformer checkpoint exceeds its size budget")
        target.parent.mkdir(parents=True, exist_ok=True)
        descriptor, temporary_name = tempfile.mkstemp(prefix=target.name + ".", suffix=".tmp", dir=str(target.parent))
        temporary = Path(temporary_name)
        try:
            with os.fdopen(descriptor, "wb") as handle:
                handle.write(encoded)
                handle.flush()
                os.fsync(handle.fileno())
            try:
                os.chmod(temporary, 0o600)
            except OSError:
                pass
            temporary.replace(target)
            try:
                os.chmod(target, 0o600)
            except OSError:
                pass
        except Exception:
            temporary.unlink(missing_ok=True)
            raise
        return target

    @classmethod
    def load(cls, path: str | Path) -> "RVoidTransformer":
        target = Path(path).expanduser()
        if target.is_symlink() or not target.is_file():
            raise RVoidTransformerError("checkpoint must be a regular non-symlink file")
        try:
            flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
            descriptor = os.open(target, flags)
            with os.fdopen(descriptor, "rb") as handle:
                data = handle.read(MAX_CHECKPOINT_BYTES + 1)
        except OSError as error:
            raise RVoidTransformerError(f"cannot read Transformer checkpoint: {error}") from error
        if len(data) > MAX_CHECKPOINT_BYTES or len(data) < 8 + 4 + 32 or not data.startswith(MAGIC):
            raise RVoidTransformerError("Transformer checkpoint size or magic is invalid")
        body, digest = data[:-32], data[-32:]
        if hashlib.sha256(body).digest() != digest:
            raise RVoidTransformerError("Transformer checkpoint SHA-256 verification failed")
        header_size = struct.unpack("<I", body[8:12])[0]
        if not 1 <= header_size <= 1_000_000 or 12 + header_size > len(body):
            raise RVoidTransformerError("Transformer checkpoint metadata length is invalid")
        try:
            metadata = json.loads(body[12:12 + header_size].decode("utf-8"))
        except (UnicodeError, json.JSONDecodeError, RecursionError) as error:
            raise RVoidTransformerError(f"Transformer checkpoint metadata is invalid: {error}") from error
        if not isinstance(metadata, dict) or metadata.get("schema") != SCHEMA or metadata.get("tokenizer") != TOKENIZER_SCHEMA:
            raise RVoidTransformerError("unsupported Transformer checkpoint schema or tokenizer")
        model_id = metadata.get("model_id")
        if not isinstance(model_id, str) or not model_id.strip() or len(model_id) > 128:
            raise RVoidTransformerError("Transformer checkpoint model identity is invalid")
        config = TransformerConfig.from_dict(metadata.get("config"))
        model = cls(config, model_id=model_id, seed=1)
        manifest = metadata.get("parameter_manifest")
        if not isinstance(manifest, list) or len(manifest) != len(model.parameters):
            raise RVoidTransformerError("Transformer parameter manifest is invalid")
        expected_names = sorted(model.parameters)
        expected_offset = 0
        for entry, expected_name in zip(sorted(manifest, key=lambda row: row.get("name", "") if isinstance(row, dict) else ""), expected_names):
            if not isinstance(entry, dict) or entry.get("name") != expected_name:
                raise RVoidTransformerError("Transformer parameter manifest name mismatch")
            shape = entry.get("shape")
            count = entry.get("count")
            offset = entry.get("offset")
            if shape != list(model.parameter_shapes[expected_name]) or count != len(model.parameters[expected_name]) or offset != expected_offset:
                raise RVoidTransformerError("Transformer parameter manifest shape or offset mismatch")
            expected_offset += count
        parameter_bytes = body[12 + header_size:]
        if len(parameter_bytes) != expected_offset * 4 or expected_offset > MAX_PARAMETER_COUNT:
            raise RVoidTransformerError("Transformer parameter payload length is invalid")
        unpacked = struct.unpack("<" + "f" * expected_offset, parameter_bytes)
        index = 0
        for name in expected_names:
            count = len(model.parameters[name])
            values = list(unpacked[index:index + count])
            if any(not math.isfinite(value) or abs(value) > 1e6 for value in values):
                raise RVoidTransformerError("Transformer checkpoint contains non-finite or excessive weights")
            model.parameters[name] = values
            index += count
        training = metadata.get("training")
        if not isinstance(training, dict) or not isinstance(training.get("trained"), bool):
            raise RVoidTransformerError("Transformer training metadata is invalid")
        try:
            model.training_documents = int(training.get("documents", 0))
            model.training_bytes = int(training.get("bytes", 0))
            model.training_tokens = int(training.get("tokens", 0))
            model.training_steps = int(training.get("steps", 0))
            model.last_loss = float(training.get("last_loss", 0.0))
        except (TypeError, ValueError, OverflowError) as error:
            raise RVoidTransformerError("Transformer training metadata contains invalid values") from error
        if (
            not 0 <= model.training_documents <= MAX_DOCUMENTS
            or not 0 <= model.training_bytes <= MAX_CORPUS_BYTES
            or not 0 <= model.training_tokens <= MAX_TRAINING_BYTES
            or not 0 <= model.training_steps <= 20_000
            or not math.isfinite(model.last_loss)
            or model.last_loss < 0
        ):
            raise RVoidTransformerError("Transformer training statistics exceed bounds")
        sources = training.get("sources", [])
        if not isinstance(sources, list) or len(sources) > 256 or any(not isinstance(item, str) or len(item) > 512 for item in sources):
            raise RVoidTransformerError("Transformer training sources metadata is invalid")
        model.training_sources = list(sources)
        model.trained = training["trained"]
        if not model.trained:
            raise RVoidTransformerError("Transformer checkpoint has no trained weights")
        model._sync_numpy_from_lists()
        return model


def train_transformer_project(
    root: str | Path,
    *,
    output_path: str | Path | None = None,
    steps: int = 100,
    learning_rate: float = 0.001,
    config: TransformerConfig | None = None,
    progress=None,
) -> tuple[RVoidTransformer, TransformerTrainingReport, Path]:
    model = RVoidTransformer(config)
    report = model.train_directory(root, steps=steps, learning_rate=learning_rate, progress=progress)
    artifact = model.save(output_path)
    return model, report, artifact


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper-rvoid-transformer", description="Train and run the local RVoid decoder-only Transformer")
    commands = parser.add_subparsers(dest="command", required=True)
    info_parser = commands.add_parser("info", help="show local Transformer checkpoint status")
    info_parser.add_argument("--model", type=Path, default=default_transformer_path())
    train_parser = commands.add_parser("train", help="train on an explicitly selected local source tree")
    train_parser.add_argument("--root", type=Path, required=True)
    train_parser.add_argument("--model", type=Path, default=default_transformer_path())
    train_parser.add_argument("--steps", type=int, default=100)
    train_parser.add_argument("--learning-rate", type=float, default=0.001)
    generate_parser = commands.add_parser("generate", help="generate a complete Reaper program from a request")
    generate_parser.add_argument("--model", type=Path, default=default_transformer_path())
    generate_parser.add_argument("--prompt", required=True)
    generate_parser.add_argument("--max-tokens", type=int, default=4096)
    args = parser.parse_args(argv)
    try:
        if args.command == "info":
            if args.model.is_file():
                model = RVoidTransformer.load(args.model)
                print(json.dumps(model.info(), ensure_ascii=False, indent=2))
            else:
                print(json.dumps({"schema": SCHEMA, "trained": False, "checkpoint": str(args.model), "network": False}, ensure_ascii=False, indent=2))
            return 0
        if args.command == "train":
            model, report, artifact = train_transformer_project(
                args.root, output_path=args.model, steps=args.steps, learning_rate=args.learning_rate
            )
            print(json.dumps({"report": report.__dict__, "checkpoint": str(artifact), "model": model.info()}, ensure_ascii=False, indent=2))
            return 0
        model = RVoidTransformer.load(args.model)
        result = model.generate_program(args.prompt, max_new_tokens=args.max_tokens)
        print(result.text, end="" if result.text.endswith("\n") else "\n")
        return 0
    except (OSError, RVoidTransformerError, ValueError) as error:
        parser.exit(2, f"reaper-rvoid-transformer: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
