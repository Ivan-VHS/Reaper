"""Verified, non-executable RVoid checkpoint format (JSON + NPZ tensors)."""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
from typing import Any

try:
    import numpy as np
    import torch
except ImportError as exc:  # pragma: no cover
    raise RuntimeError("Install local runtime dependencies with pip install 'reaper-lang[rvoid]'") from exc

from .model import TransformerConfig, TransformerLM
from .tokenizer import ByteBPETokenizer


CHECKPOINT_SCHEMA = "rvoid.checkpoint.v1"
WEIGHTS_FILENAME = "weights.npz"
MODEL_FILENAME = "model.json"
TOKENIZER_FILENAME = "tokenizer.json"


def sha256_file(path: str | Path) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _atomic_json(path: Path, payload: dict[str, Any]) -> None:
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(
        json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
        encoding="utf-8",
    )
    os.replace(temporary, path)


def save_checkpoint(
    directory: str | Path,
    model: TransformerLM,
    tokenizer: ByteBPETokenizer,
    training_metadata: dict[str, Any] | None = None,
) -> dict[str, str]:
    destination = Path(directory)
    destination.mkdir(parents=True, exist_ok=True)
    if model.config.vocab_size != tokenizer.vocab_size:
        raise ValueError("model vocabulary size does not match the tokenizer")

    weights_path = destination / WEIGHTS_FILENAME
    temporary_weights = destination / (WEIGHTS_FILENAME + ".tmp")
    arrays = {
        name: tensor.detach().cpu().contiguous().numpy()
        for name, tensor in model.state_dict().items()
    }
    with temporary_weights.open("wb") as stream:
        np.savez_compressed(stream, **arrays)
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temporary_weights, weights_path)

    tokenizer_path = destination / TOKENIZER_FILENAME
    temporary_tokenizer = destination / (TOKENIZER_FILENAME + ".tmp")
    temporary_tokenizer.write_text(
        json.dumps(tokenizer.to_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n",
        encoding="utf-8",
    )
    os.replace(temporary_tokenizer, tokenizer_path)

    model_payload: dict[str, Any] = {
        "schema": CHECKPOINT_SCHEMA,
        "model_config": model.config.to_dict(),
        "weights_file": WEIGHTS_FILENAME,
        "weights_sha256": sha256_file(weights_path),
        "tokenizer_file": TOKENIZER_FILENAME,
        "tokenizer_sha256": sha256_file(tokenizer_path),
        "training": training_metadata or {},
    }
    _atomic_json(destination / MODEL_FILENAME, model_payload)
    return {
        "weights_sha256": model_payload["weights_sha256"],
        "tokenizer_sha256": model_payload["tokenizer_sha256"],
    }


def load_checkpoint(
    directory: str | Path,
    device: str | torch.device = "cpu",
) -> tuple[TransformerLM, ByteBPETokenizer, dict[str, Any]]:
    source = Path(directory)
    model_payload = json.loads((source / MODEL_FILENAME).read_text(encoding="utf-8"))
    if not isinstance(model_payload, dict) or model_payload.get("schema") != CHECKPOINT_SCHEMA:
        raise ValueError("unsupported RVoid checkpoint schema")

    weights_name = model_payload.get("weights_file")
    tokenizer_name = model_payload.get("tokenizer_file")
    if weights_name != WEIGHTS_FILENAME or tokenizer_name != TOKENIZER_FILENAME:
        raise ValueError("checkpoint file names are not canonical")

    weights_path = source / WEIGHTS_FILENAME
    tokenizer_path = source / TOKENIZER_FILENAME
    if sha256_file(weights_path) != model_payload.get("weights_sha256"):
        raise ValueError("checkpoint weights SHA-256 mismatch")
    if sha256_file(tokenizer_path) != model_payload.get("tokenizer_sha256"):
        raise ValueError("checkpoint tokenizer SHA-256 mismatch")

    tokenizer_data = json.loads(tokenizer_path.read_text(encoding="utf-8"))
    if not isinstance(tokenizer_data, dict):
        raise ValueError("tokenizer artifact must be a JSON object")
    tokenizer = ByteBPETokenizer.from_dict(tokenizer_data)

    raw_config = model_payload.get("model_config")
    if not isinstance(raw_config, dict):
        raise ValueError("model_config must be a JSON object")
    config = TransformerConfig.from_dict(raw_config)
    if config.vocab_size != tokenizer.vocab_size:
        raise ValueError("checkpoint vocabulary and tokenizer sizes do not match")

    model = TransformerLM(config)
    expected = model.state_dict()
    with np.load(weights_path, allow_pickle=False) as archive:
        if set(archive.files) != set(expected):
            missing = sorted(set(expected) - set(archive.files))
            extra = sorted(set(archive.files) - set(expected))
            raise ValueError(f"checkpoint tensor inventory mismatch; missing={missing}, extra={extra}")
        state: dict[str, torch.Tensor] = {}
        for name, target in expected.items():
            array = archive[name]
            if array.dtype.kind not in "fiu" or tuple(array.shape) != tuple(target.shape):
                raise ValueError(f"invalid checkpoint tensor shape or dtype: {name}")
            if not np.isfinite(array).all():
                raise ValueError(f"checkpoint tensor contains non-finite values: {name}")
            state[name] = torch.from_numpy(np.array(array, copy=True)).to(dtype=target.dtype)
    model.load_state_dict(state, strict=True)
    model.to(device)
    model.eval()

    training = model_payload.get("training", {})
    if not isinstance(training, dict):
        raise ValueError("training metadata must be an object")
    return model, tokenizer, {
        "schema": CHECKPOINT_SCHEMA,
        "weights_sha256": model_payload["weights_sha256"],
        "tokenizer_sha256": model_payload["tokenizer_sha256"],
        "training": training,
    }
