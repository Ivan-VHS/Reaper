"""RVoid model runtime package.

Importing the package does not load the optional tensor backend. Model classes
are resolved lazily so the base Reaper language remains dependency-free.
"""
from __future__ import annotations

from .tokenizer import ByteBPETokenizer

_MODEL_EXPORTS = {
    "TransformerConfig": ("reaper.rvoid.model", "TransformerConfig"),
    "TransformerLM": ("reaper.rvoid.model", "TransformerLM"),
    "generate": ("reaper.rvoid.generation", "generate"),
    "load_checkpoint": ("reaper.rvoid.checkpoint", "load_checkpoint"),
    "save_checkpoint": ("reaper.rvoid.checkpoint", "save_checkpoint"),
}


def __getattr__(name: str):
    target = _MODEL_EXPORTS.get(name)
    if target is None:
        raise AttributeError(f"module {__name__!r} has no attribute {name!r}")
    from importlib import import_module
    module = import_module(target[0])
    return getattr(module, target[1])


__all__ = [
    "ByteBPETokenizer",
    "TransformerConfig",
    "TransformerLM",
    "generate",
    "load_checkpoint",
    "save_checkpoint",
]
