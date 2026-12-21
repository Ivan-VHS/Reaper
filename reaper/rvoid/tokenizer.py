"""Deterministic UTF-8 byte-level BPE tokenizer owned by the RVoid runtime."""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass
import heapq
import json
from pathlib import Path
from typing import Iterable, Sequence


TOKENIZER_SCHEMA = "rvoid.byte-bpe.v1"
BASE_VOCAB_SIZE = 256


@dataclass(frozen=True)
class ByteBPETokenizer:
    merges: tuple[tuple[int, int], ...]

    def __post_init__(self) -> None:
        available = BASE_VOCAB_SIZE
        for index, pair in enumerate(self.merges):
            if len(pair) != 2 or any(not isinstance(item, int) for item in pair):
                raise ValueError("each BPE merge must contain two integer token IDs")
            if pair[0] < 0 or pair[1] < 0 or pair[0] >= available or pair[1] >= available:
                raise ValueError(f"merge {index} references a token that does not exist yet")
            available += 1

    @property
    def eos_id(self) -> int:
        return BASE_VOCAB_SIZE + len(self.merges)

    @property
    def vocab_size(self) -> int:
        return self.eos_id + 1

    @classmethod
    def train(
        cls,
        texts: Iterable[str],
        vocab_size: int = 1024,
        min_pair_frequency: int = 2,
    ) -> "ByteBPETokenizer":
        if not 257 <= vocab_size <= 65536:
            raise ValueError("vocab_size must be between 257 and 65536")
        if min_pair_frequency < 2:
            raise ValueError("min_pair_frequency must be at least 2")

        sequences = [list(text.encode("utf-8")) for text in texts if text]
        if not sequences:
            raise ValueError("cannot train a tokenizer on an empty corpus")

        merges: list[tuple[int, int]] = []
        next_id = BASE_VOCAB_SIZE
        while next_id < vocab_size:
            counts: Counter[tuple[int, int]] = Counter()
            for sequence in sequences:
                counts.update(zip(sequence, sequence[1:]))
            if not counts:
                break
            best_pair, frequency = min(
                counts.items(),
                key=lambda item: (-item[1], item[0][0], item[0][1]),
            )
            if frequency < min_pair_frequency:
                break
            merges.append(best_pair)
            for index, sequence in enumerate(sequences):
                merged: list[int] = []
                cursor = 0
                while cursor < len(sequence):
                    if cursor + 1 < len(sequence) and (sequence[cursor], sequence[cursor + 1]) == best_pair:
                        merged.append(next_id)
                        cursor += 2
                    else:
                        merged.append(sequence[cursor])
                        cursor += 1
                sequences[index] = merged
            next_id += 1
        return cls(tuple(merges))

    def encode(self, text: str, add_eos: bool = False) -> list[int]:
        if not isinstance(text, str):
            raise TypeError("text must be str")
        tokens = list(text.encode("utf-8"))
        if tokens and self.merges:
            ranks = {pair: rank for rank, pair in enumerate(self.merges)}
            previous = [index - 1 for index in range(len(tokens))]
            following = [index + 1 if index + 1 < len(tokens) else -1 for index in range(len(tokens))]
            active = [True] * len(tokens)
            heap: list[tuple[int, int, int]] = []

            def push_pair(left: int, right: int) -> None:
                rank = ranks.get((tokens[left], tokens[right]))
                if rank is not None:
                    heapq.heappush(heap, (rank, left, right))

            for index in range(len(tokens) - 1):
                push_pair(index, index + 1)

            while heap:
                rank, left, right = heapq.heappop(heap)
                if not active[left] or not active[right] or following[left] != right:
                    continue
                if ranks.get((tokens[left], tokens[right])) != rank:
                    continue

                tokens[left] = BASE_VOCAB_SIZE + rank
                active[right] = False
                following[left] = following[right]
                if following[right] != -1:
                    previous[following[right]] = left

                before = previous[left]
                after = following[left]
                if before != -1:
                    push_pair(before, left)
                if after != -1:
                    push_pair(left, after)

            encoded: list[int] = []
            cursor = 0
            while cursor != -1:
                encoded.append(tokens[cursor])
                cursor = following[cursor]
            tokens = encoded

        if add_eos:
            tokens.append(self.eos_id)
        return tokens

    def decode(self, token_ids: Sequence[int], skip_special_tokens: bool = True) -> str:
        pieces: list[bytes] = [bytes((index,)) for index in range(BASE_VOCAB_SIZE)]
        for left, right in self.merges:
            pieces.append(pieces[left] + pieces[right])

        output = bytearray()
        for token_id in token_ids:
            if token_id == self.eos_id and skip_special_tokens:
                continue
            if not isinstance(token_id, int) or token_id < 0 or token_id >= self.eos_id:
                raise ValueError(f"token ID {token_id!r} is outside the tokenizer vocabulary")
            output.extend(pieces[token_id])
        return output.decode("utf-8", errors="replace")

    def to_dict(self) -> dict[str, object]:
        return {
            "schema": TOKENIZER_SCHEMA,
            "base_vocab_size": BASE_VOCAB_SIZE,
            "eos_id": self.eos_id,
            "merges": [[left, right] for left, right in self.merges],
        }

    @classmethod
    def from_dict(cls, data: dict[str, object]) -> "ByteBPETokenizer":
        if data.get("schema") != TOKENIZER_SCHEMA or data.get("base_vocab_size") != BASE_VOCAB_SIZE:
            raise ValueError("unsupported RVoid tokenizer schema")
        raw_merges = data.get("merges")
        if not isinstance(raw_merges, list):
            raise ValueError("tokenizer merges must be a list")
        merges: list[tuple[int, int]] = []
        for item in raw_merges:
            if not isinstance(item, list) or len(item) != 2:
                raise ValueError("malformed BPE merge")
            if not all(isinstance(value, int) for value in item):
                raise ValueError("BPE merge IDs must be integers")
            merges.append((item[0], item[1]))
        tokenizer = cls(tuple(merges))
        if data.get("eos_id") != tokenizer.eos_id:
            raise ValueError("tokenizer EOS ID does not match its merge table")
        return tokenizer

    def save(self, path: str | Path) -> None:
        destination = Path(path)
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(
            json.dumps(self.to_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n",
            encoding="utf-8",
        )

    @classmethod
    def load(cls, path: str | Path) -> "ByteBPETokenizer":
        data = json.loads(Path(path).read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            raise ValueError("tokenizer file must contain a JSON object")
        return cls.from_dict(data)
