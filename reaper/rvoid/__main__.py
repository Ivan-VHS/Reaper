"""RVoid runtime command line entry point."""
from __future__ import annotations

import argparse
from pathlib import Path
import torch

from .checkpoint import load_checkpoint
from .generation import generate


def main() -> int:
    parser = argparse.ArgumentParser(prog="reaper-rvoid", description="Run a local RVoid code model.")
    parser.add_argument("--model", required=True, help="directory containing model.json, weights.npz and tokenizer.json")
    parser.add_argument("--prompt", required=True, help="code-generation prompt")
    parser.add_argument("--max-new-tokens", type=int, default=512)
    parser.add_argument("--temperature", type=float, default=0.2)
    parser.add_argument("--top-k", type=int, default=50)
    parser.add_argument("--top-p", type=float, default=0.95)
    parser.add_argument("--seed", type=int)
    parser.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    args = parser.parse_args()
    model, tokenizer, metadata = load_checkpoint(Path(args.model), device=args.device)
    print(generate(
        model, tokenizer, args.prompt,
        max_new_tokens=args.max_new_tokens,
        temperature=args.temperature,
        top_k=args.top_k,
        top_p=args.top_p,
        seed=args.seed,
    ))
    print(f"\n[RVoid weights: {metadata['weights_sha256']}]")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
