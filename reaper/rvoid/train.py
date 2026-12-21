"""Offline code-corpus pretraining for RVoid Code (no remote model/provider calls)."""
from __future__ import annotations

import argparse
import hashlib
import random
from pathlib import Path
from typing import Sequence

try:
    import torch
    from torch.nn import functional as F
except ImportError as exc:  # pragma: no cover
    raise RuntimeError("Install local runtime dependencies with pip install 'reaper-lang[rvoid]'") from exc

from .checkpoint import load_checkpoint, save_checkpoint
from .model import TransformerConfig, TransformerLM
from .tokenizer import ByteBPETokenizer


CODE_EXTENSIONS = {
    ".py", ".rpr", ".c", ".h", ".cc", ".cpp", ".hpp", ".cxx", ".cs",
    ".java", ".kt", ".rs", ".go", ".zig", ".js", ".jsx", ".ts", ".tsx",
    ".html", ".css", ".scss", ".json", ".yaml", ".yml", ".toml", ".xml",
    ".sql", ".sh", ".ps1", ".bat", ".md", ".cmake", ".txt",
}
EXCLUDED_DIRS = {
    ".git", ".hg", ".svn", ".venv", "venv", "node_modules", "vendor",
    "build", "dist", "__pycache__", ".mypy_cache", ".pytest_cache",
}


def collect_corpus(root: Path, max_file_bytes: int = 1_000_000) -> list[tuple[str, str]]:
    if not root.is_dir():
        raise ValueError(f"corpus directory does not exist: {root}")
    documents: list[tuple[str, str]] = []
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in CODE_EXTENSIONS:
            continue
        relative = path.relative_to(root)
        if any(part in EXCLUDED_DIRS or part.startswith(".") for part in relative.parts):
            continue
        try:
            if path.stat().st_size == 0 or path.stat().st_size > max_file_bytes:
                continue
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        if len(text.strip()) >= 40:
            documents.append((relative.as_posix(), text))
    if len(documents) < 3:
        raise ValueError("at least three readable source files are required for train/validation/test splits")
    return documents


def split_corpus(
    documents: Sequence[tuple[str, str]],
) -> tuple[list[tuple[str, str]], list[tuple[str, str]], list[tuple[str, str]]]:
    ordered = sorted(
        documents,
        key=lambda item: hashlib.sha256(item[0].encode("utf-8")).hexdigest(),
    )
    count = len(ordered)
    train_end = max(1, min(count - 2, round(count * 0.8)))
    validation_end = max(train_end + 1, min(count - 1, round(count * 0.9)))
    train = ordered[:train_end]
    validation = ordered[train_end:validation_end]
    test = ordered[validation_end:]
    if not train or not validation or not test:
        raise ValueError("corpus split failed; provide at least three sufficiently large source files")
    return train, validation, test


def _packed_stream(
    documents: Sequence[tuple[str, str]],
    tokenizer: ByteBPETokenizer,
    device: torch.device,
) -> torch.Tensor:
    tokens: list[int] = []
    for _, text in documents:
        tokens.extend(tokenizer.encode(text))
        tokens.append(tokenizer.eos_id)
    if len(tokens) < 3:
        raise ValueError("a dataset split does not contain enough tokens")
    return torch.tensor(tokens, dtype=torch.long, device=device)


def _batch(stream: torch.Tensor, batch_size: int, context: int) -> tuple[torch.Tensor, torch.Tensor]:
    if stream.numel() <= context + 1:
        raise ValueError(
            f"dataset split has {stream.numel()} tokens; at least {context + 2} are required"
        )
    offsets = torch.randint(0, stream.numel() - context - 1, (batch_size,), device=stream.device)
    positions = offsets.unsqueeze(1) + torch.arange(context, device=stream.device).unsqueeze(0)
    return stream[positions], stream[positions + 1]


@torch.inference_mode()
def _evaluate(
    model: TransformerLM,
    stream: torch.Tensor,
    batch_size: int,
    context: int,
    batches: int,
) -> float:
    model.eval()
    losses: list[float] = []
    for _ in range(batches):
        inputs, targets = _batch(stream, batch_size, context)
        logits, _ = model(inputs)
        losses.append(float(F.cross_entropy(
            logits.reshape(-1, logits.shape[-1]), targets.reshape(-1)
        ).item()))
    return sum(losses) / len(losses)


def train(args: argparse.Namespace) -> Path:
    random.seed(args.seed)
    torch.manual_seed(args.seed)
    if torch.cuda.is_available():
        torch.cuda.manual_seed_all(args.seed)

    documents = collect_corpus(Path(args.data))
    train_docs, validation_docs, test_docs = split_corpus(documents)
    corpus_hash = hashlib.sha256()
    for name, text in documents:
        corpus_hash.update(name.encode("utf-8"))
        corpus_hash.update(b"\0")
        corpus_hash.update(text.encode("utf-8"))
        corpus_hash.update(b"\0")

    tokenizer_samples: list[str] = []
    remaining = args.tokenizer_sample_chars
    for _, source_text in train_docs:
        if remaining <= 0:
            break
        sample = source_text[:remaining]
        if sample:
            tokenizer_samples.append(sample)
            remaining -= len(sample)
    tokenizer = ByteBPETokenizer.train(
        tokenizer_samples,
        vocab_size=args.vocab_size,
        min_pair_frequency=args.min_pair_frequency,
    )
    split_sizes = [
        sum(len(tokenizer.encode(text)) + 1 for _, text in split)
        for split in (train_docs, validation_docs, test_docs)
    ]
    if min(split_sizes) < args.context_tokens + 2:
        raise ValueError(
            "each train/validation/test split must contain context_tokens + 2 tokens; "
            "lower --context-tokens or add source files"
        )

    device = torch.device(args.device)
    streams = (
        _packed_stream(train_docs, tokenizer, device),
        _packed_stream(validation_docs, tokenizer, device),
        _packed_stream(test_docs, tokenizer, device),
    )
    config = TransformerConfig(
        vocab_size=tokenizer.vocab_size,
        context_tokens=args.context_tokens,
        hidden_size=args.hidden_size,
        layer_count=args.layers,
        query_heads=args.heads,
        kv_heads=args.kv_heads,
        ffn_width=args.ffn_width,
    )
    model = TransformerLM(config).to(device)
    optimizer = torch.optim.AdamW(
        model.parameters(), lr=args.learning_rate, weight_decay=0.1,
        betas=(0.9, 0.95),
    )
    best_validation = float("inf")
    best_step = 0
    out_dir = Path(args.output)
    metadata = {
        "status": "trained",
        "training_method": "causal-language-model-next-token-pretraining",
        "seed": args.seed,
        "steps": args.steps,
        "best_step": 0,
        "train_files": len(train_docs),
        "validation_files": len(validation_docs),
        "test_files": len(test_docs),
        "corpus_sha256": corpus_hash.hexdigest(),
        "tokenizer_vocab_size": tokenizer.vocab_size,
        "tokenizer_sample_chars": args.tokenizer_sample_chars,
        "device": str(device),
        "training_loss": None,
        "validation_loss": None,
        "heldout_test_loss": None,
    }
    last_training_loss = float("nan")

    for step in range(1, args.steps + 1):
        model.train()
        inputs, targets = _batch(streams[0], args.batch_size, args.context_tokens)
        optimizer.zero_grad(set_to_none=True)
        logits, _ = model(inputs)
        loss = F.cross_entropy(logits.reshape(-1, logits.shape[-1]), targets.reshape(-1))
        if not torch.isfinite(loss):
            raise RuntimeError(f"non-finite training loss at step {step}")
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), max_norm=1.0)
        optimizer.step()
        last_training_loss = float(loss.item())

        if step % args.eval_interval == 0 or step == args.steps:
            validation_loss = _evaluate(
                model, streams[1], args.batch_size, args.context_tokens, args.eval_batches
            )
            if validation_loss < best_validation:
                best_validation = validation_loss
                best_step = step
                metadata.update({
                    "best_step": best_step,
                    "training_loss": last_training_loss,
                    "validation_loss": best_validation,
                })
                save_checkpoint(out_dir, model, tokenizer, metadata)

    if best_step == 0:
        raise RuntimeError("training did not produce a valid checkpoint")
    best_model, best_tokenizer, _ = load_checkpoint(out_dir, device=device)
    test_loss = _evaluate(
        best_model, streams[2], args.batch_size, args.context_tokens, args.eval_batches
    )
    metadata["heldout_test_loss"] = test_loss
    save_checkpoint(out_dir, best_model, best_tokenizer, metadata)
    return out_dir


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-rvoid-train",
        description="Train an RVoid next-token model locally from a source-code corpus.",
    )
    parser.add_argument("--data", required=True, help="directory containing source-code files")
    parser.add_argument("--output", required=True, help="directory for the resulting checkpoint")
    parser.add_argument("--steps", type=int, default=2000)
    parser.add_argument("--batch-size", type=int, default=8)
    parser.add_argument("--context-tokens", type=int, default=512)
    parser.add_argument("--vocab-size", type=int, default=1024)
    parser.add_argument("--hidden-size", type=int, default=256)
    parser.add_argument("--layers", type=int, default=4)
    parser.add_argument("--heads", type=int, default=8)
    parser.add_argument("--kv-heads", type=int, default=2)
    parser.add_argument("--ffn-width", type=int, default=768)
    parser.add_argument("--learning-rate", type=float, default=3e-4)
    parser.add_argument("--eval-interval", type=int, default=100)
    parser.add_argument("--eval-batches", type=int, default=8)
    parser.add_argument("--min-pair-frequency", type=int, default=2)
    parser.add_argument("--tokenizer-sample-chars", type=int, default=80000)
    parser.add_argument("--seed", type=int, default=20261221)
    parser.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if args.steps < 1 or args.batch_size < 1 or args.eval_interval < 1 or args.eval_batches < 1:
        raise SystemExit("steps, batch size, eval interval and eval batches must be positive")
    if args.tokenizer_sample_chars < 1:
        raise SystemExit("tokenizer sample size must be positive")
    if not 0.0 < args.learning_rate <= 0.01:
        raise SystemExit("learning rate must be in (0, 0.01]")
    result = train(args)
    print(f"RVOID_TRAINING:PASS checkpoint={result}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
