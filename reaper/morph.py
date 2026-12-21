"""Typed grammatical-role concepts for Reaper MORPH v1.

MORPH keeps a concept identity separate from the grammatical role exposed
by that concept. Every role is explicitly declared; the runtime never guesses
behavior from a concept name.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

MORPH_ROLES = frozenset({
    "noun", "adjective", "verb", "adverb",
    "participle", "gerund", "pronoun", "numeral",
})

class MorphRoleError(LookupError):
    """A requested grammatical role is not declared by a concept."""

@dataclass(slots=True)
class MorphConcept:
    """A concept with explicitly declared value and callable roles."""
    name: str
    roles: dict[str, Any] = field(default_factory=dict)

    def resolve(self, role: str) -> Any:
        if role not in MORPH_ROLES:
            raise MorphRoleError(f"unknown grammatical role '{role}'")
        try:
            return self.roles[role]
        except KeyError as error:
            raise MorphRoleError(f"concept '{self.name}' does not declare role '{role}'") from error

    def has_role(self, role: str) -> bool:
        return role in self.roles

    def __repr__(self) -> str:
        declared = ", ".join(sorted(self.roles))
        return f"MorphConcept({self.name!r}, roles=[{declared}])"
