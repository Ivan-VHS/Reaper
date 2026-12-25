"""Local decoder-only Transformer for RVoid Code.

The model implementation is intentionally provider-free. PyTorch is used only as
a local tensor/math backend; prompts, weights and generated code remain local.
"""
from __future__ import annotations

from dataclasses import asdict, dataclass
import math
from typing import Sequence

try:
    import torch
    from torch import Tensor, nn
    from torch.nn import functional as F
except ImportError as exc:  # pragma: no cover - exercised on minimal installs
    raise RuntimeError(
        "RVoid Transformer needs the optional local runtime dependencies. "
        "Install with: pip install 'reaper-lang[rvoid]'"
    ) from exc


MAX_MODEL_PARAMETERS = 100_000_000


@dataclass(frozen=True)
class TransformerConfig:
    vocab_size: int
    context_tokens: int = 2048
    hidden_size: int = 256
    layer_count: int = 4
    query_heads: int = 8
    kv_heads: int = 2
    ffn_width: int = 768
    tied_embeddings: bool = True
    rope_theta: float = 10000.0
    rms_norm_eps: float = 1e-5

    def __post_init__(self) -> None:
        integer_fields = (
            "vocab_size", "context_tokens", "hidden_size", "layer_count",
            "query_heads", "kv_heads", "ffn_width",
        )
        for name in integer_fields:
            value = getattr(self, name)
            if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
                raise ValueError(f"{name} must be a positive integer")
        if self.vocab_size < 257 or self.vocab_size > 65536:
            raise ValueError("vocab_size must be between 257 and 65536")
        if self.context_tokens < 2 or self.context_tokens > 32768:
            raise ValueError("context_tokens must be between 2 and 32768")
        if self.hidden_size > 4096 or self.layer_count > 64:
            raise ValueError("model dimensions exceed the v1 runtime safety limits")
        if self.hidden_size % self.query_heads:
            raise ValueError("hidden_size must be divisible by query_heads")
        if self.query_heads % self.kv_heads:
            raise ValueError("query_heads must be divisible by kv_heads")
        if self.hidden_size // self.query_heads % 2:
            raise ValueError("head dimension must be even for RoPE")
        if not self.hidden_size <= self.ffn_width <= self.hidden_size * 8:
            raise ValueError("ffn_width must be between hidden_size and 8x hidden_size")
        if not math.isfinite(self.rope_theta) or self.rope_theta <= 1.0:
            raise ValueError("rope_theta must be finite and greater than one")
        if not math.isfinite(self.rms_norm_eps) or self.rms_norm_eps <= 0.0:
            raise ValueError("rms_norm_eps must be finite and positive")
        if self.parameter_count > MAX_MODEL_PARAMETERS:
            raise ValueError("model exceeds the v1 parameter limit")

    @property
    def head_dim(self) -> int:
        return self.hidden_size // self.query_heads

    @property
    def parameter_count(self) -> int:
        h = self.hidden_size
        kv_width = self.kv_heads * self.head_dim
        attention = 2 * h * h + 2 * h * kv_width
        mlp = 3 * h * self.ffn_width
        norms = 2 * h
        embeddings = self.vocab_size * h
        output = 0 if self.tied_embeddings else self.vocab_size * h
        return embeddings + output + h + self.layer_count * (attention + mlp + norms)

    def to_dict(self) -> dict[str, object]:
        return asdict(self)

    @classmethod
    def from_dict(cls, value: dict[str, object]) -> "TransformerConfig":
        allowed = set(cls.__dataclass_fields__)
        if set(value) != allowed:
            raise ValueError("model config fields do not match the v1 schema")
        return cls(**value)


class RMSNorm(nn.Module):
    def __init__(self, width: int, eps: float) -> None:
        super().__init__()
        self.weight = nn.Parameter(torch.ones(width))
        self.eps = eps

    def forward(self, value: Tensor) -> Tensor:
        variance = value.float().pow(2).mean(dim=-1, keepdim=True)
        normalized = value * torch.rsqrt(variance + self.eps).to(value.dtype)
        return normalized * self.weight


def _rotate_half(value: Tensor) -> Tensor:
    first, second = value.chunk(2, dim=-1)
    return torch.cat((-second, first), dim=-1)


def _apply_rope(value: Tensor, offset: int, theta: float) -> Tensor:
    sequence_length = value.shape[1]
    head_dim = value.shape[-1]
    positions = torch.arange(offset, offset + sequence_length, device=value.device, dtype=torch.float32)
    frequencies = torch.arange(0, head_dim, 2, device=value.device, dtype=torch.float32)
    inverse = 1.0 / (theta ** (frequencies / head_dim))
    angles = torch.outer(positions, inverse)
    angles = torch.cat((angles, angles), dim=-1).to(value.dtype)
    cosine = angles.cos().unsqueeze(0).unsqueeze(2)
    sine = angles.sin().unsqueeze(0).unsqueeze(2)
    return value * cosine + _rotate_half(value) * sine


class GroupedQueryAttention(nn.Module):
    def __init__(self, config: TransformerConfig) -> None:
        super().__init__()
        self.query_heads = config.query_heads
        self.kv_heads = config.kv_heads
        self.head_dim = config.head_dim
        self.groups = config.query_heads // config.kv_heads
        self.rope_theta = config.rope_theta
        self.q_proj = nn.Linear(config.hidden_size, config.query_heads * self.head_dim, bias=False)
        self.k_proj = nn.Linear(config.hidden_size, config.kv_heads * self.head_dim, bias=False)
        self.v_proj = nn.Linear(config.hidden_size, config.kv_heads * self.head_dim, bias=False)
        self.o_proj = nn.Linear(config.hidden_size, config.hidden_size, bias=False)

    def forward(
        self,
        value: Tensor,
        past_key_value: tuple[Tensor, Tensor] | None = None,
        use_cache: bool = False,
    ) -> tuple[Tensor, tuple[Tensor, Tensor] | None]:
        batch, sequence, _ = value.shape
        query = self.q_proj(value).view(batch, sequence, self.query_heads, self.head_dim)
        key = self.k_proj(value).view(batch, sequence, self.kv_heads, self.head_dim)
        val = self.v_proj(value).view(batch, sequence, self.kv_heads, self.head_dim)
        offset = 0 if past_key_value is None else past_key_value[0].shape[1]
        query = _apply_rope(query, offset, self.rope_theta)
        key = _apply_rope(key, offset, self.rope_theta)

        if past_key_value is not None:
            if sequence != 1:
                raise ValueError("KV-cache continuation accepts one new token per step")
            key = torch.cat((past_key_value[0], key), dim=1)
            val = torch.cat((past_key_value[1], val), dim=1)

        present = (key, val) if use_cache else None
        key_for_attention = key.repeat_interleave(self.groups, dim=2)
        value_for_attention = val.repeat_interleave(self.groups, dim=2)
        query = query.transpose(1, 2)
        key_for_attention = key_for_attention.transpose(1, 2)
        value_for_attention = value_for_attention.transpose(1, 2)

        attended = F.scaled_dot_product_attention(
            query,
            key_for_attention,
            value_for_attention,
            is_causal=(past_key_value is None),
        )
        attended = attended.transpose(1, 2).contiguous().view(batch, sequence, -1)
        return self.o_proj(attended), present


class SwiGLU(nn.Module):
    def __init__(self, config: TransformerConfig) -> None:
        super().__init__()
        self.gate_proj = nn.Linear(config.hidden_size, config.ffn_width, bias=False)
        self.up_proj = nn.Linear(config.hidden_size, config.ffn_width, bias=False)
        self.down_proj = nn.Linear(config.ffn_width, config.hidden_size, bias=False)

    def forward(self, value: Tensor) -> Tensor:
        return self.down_proj(F.silu(self.gate_proj(value)) * self.up_proj(value))


class TransformerBlock(nn.Module):
    def __init__(self, config: TransformerConfig) -> None:
        super().__init__()
        self.attention_norm = RMSNorm(config.hidden_size, config.rms_norm_eps)
        self.attention = GroupedQueryAttention(config)
        self.mlp_norm = RMSNorm(config.hidden_size, config.rms_norm_eps)
        self.mlp = SwiGLU(config)

    def forward(
        self,
        value: Tensor,
        past_key_value: tuple[Tensor, Tensor] | None = None,
        use_cache: bool = False,
    ) -> tuple[Tensor, tuple[Tensor, Tensor] | None]:
        attention, present = self.attention(
            self.attention_norm(value), past_key_value=past_key_value, use_cache=use_cache
        )
        value = value + attention
        value = value + self.mlp(self.mlp_norm(value))
        return value, present


class TransformerLM(nn.Module):
    def __init__(self, config: TransformerConfig) -> None:
        super().__init__()
        self.config = config
        self.token_embedding = nn.Embedding(config.vocab_size, config.hidden_size)
        self.layers = nn.ModuleList(TransformerBlock(config) for _ in range(config.layer_count))
        self.final_norm = RMSNorm(config.hidden_size, config.rms_norm_eps)
        self.output_projection = None if config.tied_embeddings else nn.Linear(
            config.hidden_size, config.vocab_size, bias=False
        )

    def forward(
        self,
        token_ids: Tensor,
        past_key_values: Sequence[tuple[Tensor, Tensor] | None] | None = None,
        use_cache: bool = False,
    ) -> tuple[Tensor, tuple[tuple[Tensor, Tensor], ...] | None]:
        if token_ids.ndim != 2 or token_ids.shape[1] == 0:
            raise ValueError("token_ids must have shape [batch, non-empty sequence]")
        if token_ids.dtype != torch.long:
            raise TypeError("token_ids must use torch.int64 token IDs")
        if past_key_values is not None and len(past_key_values) != len(self.layers):
            raise ValueError("KV-cache layer count does not match the model")
        past_length = 0 if past_key_values is None else past_key_values[0][0].shape[1]
        if past_length + token_ids.shape[1] > self.config.context_tokens:
            raise ValueError("request exceeds the configured context window")

        hidden = self.token_embedding(token_ids)
        presents: list[tuple[Tensor, Tensor]] = []
        for index, layer in enumerate(self.layers):
            past = None if past_key_values is None else past_key_values[index]
            hidden, present = layer(hidden, past_key_value=past, use_cache=use_cache)
            if present is not None:
                presents.append(present)

        hidden = self.final_norm(hidden)
        if self.output_projection is None:
            logits = F.linear(hidden, self.token_embedding.weight)
        else:
            logits = self.output_projection(hidden)
        return logits, tuple(presents) if use_cache else None
