"""Autoregressive RVoid generation with local sampling and per-layer KV cache."""
from __future__ import annotations

from collections.abc import Callable
import math
from typing import Any

try:
    import torch
except ImportError as exc:  # pragma: no cover
    raise RuntimeError("Install local runtime dependencies with pip install 'reaper-lang[rvoid]'") from exc

from .model import TransformerLM
from .tokenizer import ByteBPETokenizer


def _sample_next(
    logits: torch.Tensor,
    generated: list[int],
    temperature: float,
    top_k: int,
    top_p: float,
    repetition_penalty: float,
    generator: torch.Generator | None,
) -> int:
    logits = logits.float().clone()
    if repetition_penalty != 1.0:
        for token_id in set(generated[-128:]):
            if logits[token_id] < 0:
                logits[token_id] *= repetition_penalty
            else:
                logits[token_id] /= repetition_penalty

    if temperature == 0.0:
        return int(torch.argmax(logits).item())
    logits /= temperature

    if top_k > 0 and top_k < logits.numel():
        threshold = torch.topk(logits, top_k).values[-1]
        logits[logits < threshold] = -torch.inf

    if 0.0 < top_p < 1.0:
        sorted_logits, sorted_indices = torch.sort(logits, descending=True)
        probabilities = torch.softmax(sorted_logits, dim=-1)
        cumulative = torch.cumsum(probabilities, dim=-1)
        remove = cumulative - probabilities >= top_p
        sorted_logits[remove] = -torch.inf
        filtered = torch.full_like(logits, -torch.inf)
        filtered.scatter_(0, sorted_indices, sorted_logits)
        logits = filtered

    probabilities = torch.softmax(logits, dim=-1)
    if not torch.isfinite(probabilities).all() or probabilities.sum() <= 0:
        raise RuntimeError("sampler produced an invalid probability distribution")
    return int(torch.multinomial(probabilities, 1, generator=generator).item())


@torch.inference_mode()
def generate(
    model: TransformerLM,
    tokenizer: ByteBPETokenizer,
    prompt: str,
    *,
    max_new_tokens: int = 512,
    temperature: float = 0.2,
    top_k: int = 50,
    top_p: float = 0.95,
    repetition_penalty: float = 1.05,
    seed: int | None = None,
    on_token: Callable[[int, str], Any] | None = None,
) -> str:
    if not isinstance(prompt, str):
        raise TypeError("prompt must be str")
    if isinstance(max_new_tokens, bool) or not isinstance(max_new_tokens, int) or not 0 <= max_new_tokens <= 8192:
        raise ValueError("max_new_tokens must be between 0 and 8192")
    if not math.isfinite(temperature) or not 0 <= temperature <= 5:
        raise ValueError("temperature must be finite and in [0, 5]")
    if isinstance(top_k, bool) or not isinstance(top_k, int) or top_k < 0:
        raise ValueError("top_k must be a non-negative integer")
    if not math.isfinite(top_p) or not 0 < top_p <= 1:
        raise ValueError("top_p must be finite and in (0, 1]")
    if not math.isfinite(repetition_penalty) or not 0.5 <= repetition_penalty <= 2:
        raise ValueError("repetition_penalty must be finite and in [0.5, 2]")
    if max_new_tokens == 0:
        return ""

    device = next(model.parameters()).device
    prompt_ids = tokenizer.encode(prompt)
    if not prompt_ids:
        prompt_ids = [tokenizer.eos_id]
    if len(prompt_ids) >= model.config.context_tokens:
        prompt_ids = prompt_ids[-(model.config.context_tokens - 1):]
    input_ids = torch.tensor([prompt_ids], dtype=torch.long, device=device)
    model.eval()

    generator = None
    if seed is not None:
        generator = torch.Generator(device=device)
        generator.manual_seed(seed)

    logits, cache = model(input_ids, use_cache=True)
    generated: list[int] = []
    for _ in range(min(max_new_tokens, model.config.context_tokens - len(prompt_ids))):
        token_id = _sample_next(
            logits[0, -1], generated, temperature, top_k, top_p,
            repetition_penalty, generator,
        )
        if token_id == tokenizer.eos_id:
            break
        generated.append(token_id)
        if on_token is not None:
            # The callback receives the cumulative valid UTF-8 prefix, avoiding
            # replacement characters when a multi-byte code point spans tokens.
            on_token(token_id, tokenizer.decode(generated))
        if len(prompt_ids) + len(generated) >= model.config.context_tokens:
            break
        next_id = torch.tensor([[token_id]], dtype=torch.long, device=device)
        logits, cache = model(next_id, past_key_values=cache, use_cache=True)
    return tokenizer.decode(generated)
