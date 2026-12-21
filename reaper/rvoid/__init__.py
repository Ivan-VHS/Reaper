"""RVoid local Transformer and code-generation runtime.

Install the optional local tensor backend with:
    pip install 'reaper-lang[rvoid]'
"""
from .tokenizer import ByteBPETokenizer

__all__ = ["ByteBPETokenizer"]
