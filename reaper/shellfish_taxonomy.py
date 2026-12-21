"""Shellfish taxonomy constructor builtins for Reaper.

The constructors are data-only and deterministic. They do not add grammar,
grant host capabilities, perform I/O, or imply native C17 backend parity.
"""
from __future__ import annotations

import math
from typing import Any, Callable


# One-word public function name, normalized taxonomy rank, and one-word subject.
SHELLFISH_FUNCTION_SPECS: tuple[tuple[str, str, str], ...] = (
    ("prawn", "kind", "Prawn"),
    ("crevette", "category", "Crevette"),
    ("gambas", "class", "Gambas"),
    ("scampi", "variety", "Scampi"),
    ("crangon", "sort", "Crangon"),
    ("caridean", "form", "Caridean"),
    ("decapod", "group", "Decapod"),
    ("crustacean", "style", "Crustacean"),
    ("shellfish", "model", "Shellfish"),
    ("seafood", "genre", "Seafood"),
    ("prawnlet", "species", "Prawnlet"),
    ("krill", "classification", "Krill"),
    ("mantis", "variant", "Mantis"),
    ("rock", "pattern", "Rock"),
    ("tiger", "format", "Tiger"),
    ("king", "design", "King"),
    ("grass", "structure", "Grass"),
    ("sand", "family", "Sand"),
    ("freshwater", "configuration", "Freshwater"),
    ("marine", "taxonomy", "Marine"),
)

SHELLFISH_FUNCTION_NAMES = frozenset(
    item[0] for item in SHELLFISH_FUNCTION_SPECS
)


def _copy_metadata(
    value: Any,
    *,
    item_limit: int,
    text_limit: int,
    depth: int = 0,
) -> Any:
    """Copy a bounded JSON-like metadata value without retaining caller maps."""
    if depth > 64:
        raise ValueError("metadata nesting limit (64) exceeded")
    if value is None or isinstance(value, (bool, int)):
        return value
    if isinstance(value, float):
        if not math.isfinite(value):
            raise ValueError("metadata numbers must be finite")
        return value
    if isinstance(value, str):
        if len(value) > text_limit:
            raise ValueError(f"metadata text length limit ({text_limit}) exceeded")
        return value
    if isinstance(value, (list, tuple)):
        if len(value) > item_limit:
            raise ValueError(f"metadata item limit ({item_limit}) exceeded")
        return [
            _copy_metadata(
                item, item_limit=item_limit, text_limit=text_limit, depth=depth + 1
            )
            for item in value
        ]
    if isinstance(value, dict):
        if len(value) > item_limit:
            raise ValueError(f"metadata item limit ({item_limit}) exceeded")
        copied: dict[str, Any] = {}
        for key, item in value.items():
            if not isinstance(key, str):
                raise TypeError("metadata map keys must be text")
            if len(key) > text_limit:
                raise ValueError(f"metadata key length limit ({text_limit}) exceeded")
            copied[key] = _copy_metadata(
                item, item_limit=item_limit, text_limit=text_limit, depth=depth + 1
            )
        return copied
    raise TypeError(
        "metadata values must contain only nothing, booleans, numbers, text, lists, and maps"
    )


def install_shellfish_taxonomy_builtins(
    interpreter: Any,
    register: Callable[..., None],
) -> None:
    """Install the twenty one-word taxonomy constructors."""
    item_limit = interpreter.max_collection_items
    text_limit = interpreter.max_text_length

    def constructor(
        function_name: str,
        rank: str,
        subject: str,
    ) -> Callable[..., dict[str, Any]]:
        def create(label: Any, metadata: Any = None) -> dict[str, Any]:
            if not isinstance(label, str):
                raise TypeError(f"{function_name}() label must be text")
            if not label.strip():
                raise ValueError(f"{function_name}() label must not be empty")
            if len(label) > text_limit:
                raise ValueError(
                    f"{function_name}() label length limit ({text_limit}) exceeded"
                )
            if metadata is None:
                copied_metadata: dict[str, Any] = {}
            elif not isinstance(metadata, dict):
                raise TypeError(f"{function_name}() metadata must be a map or nothing")
            else:
                copied_metadata = _copy_metadata(
                    metadata, item_limit=item_limit, text_limit=text_limit
                )
            return {
                "schema": "reaper.shellfish-taxonomy/v1",
                "type": "taxonomy_node",
                "function": function_name,
                "rank": rank,
                "subject": subject,
                "label": label,
                "metadata": copied_metadata,
            }

        return create

    for function_name, rank, subject in SHELLFISH_FUNCTION_SPECS:
        register(
            function_name,
            constructor(function_name, rank, subject),
            1,
            2,
        )
