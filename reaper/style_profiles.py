"""Named Reaper source presentation profiles.

Profiles affect whitespace and visual density only. They do not define grammar,
types, evaluation order, permissions, runtime behavior, or ABI contracts.
"""

from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True, slots=True)
class StyleProfile:
    profile_id: str
    title: str
    description: str
    indent_width: int
    max_blank_lines: int
    characteristics: tuple[str, ...]


_PROFILES: dict[str, StyleProfile] = {
    "neo-modern": StyleProfile(
        profile_id="neo-modern",
        title="Neo-Modern",
        description="Balanced contemporary formatting with clear hierarchy and low visual noise.",
        indent_width=4,
        max_blank_lines=1,
        characteristics=("contemporary", "clean-lined", "refined", "digital-first", "human-centered", "balanced"),
    ),
    "minimal": StyleProfile(
        profile_id="minimal",
        title="Minimal",
        description="A light, uncluttered layout with compact two-space indentation.",
        indent_width=2,
        max_blank_lines=1,
        characteristics=("minimalist", "uncluttered", "lean", "simple", "efficient"),
    ),
    "compact": StyleProfile(
        profile_id="compact",
        title="Compact",
        description="Dense formatting for small screens, narrow diffs, and concise source views.",
        indent_width=2,
        max_blank_lines=0,
        characteristics=("compact", "streamlined", "space-efficient", "functional", "utilitarian"),
    ),
    "expressive": StyleProfile(
        profile_id="expressive",
        title="Expressive",
        description="More breathing room for deliberate grouping and long-form source files.",
        indent_width=4,
        max_blank_lines=2,
        characteristics=("expressive", "spacious", "elegant", "polished", "readable"),
    ),
    "classic": StyleProfile(
        profile_id="classic",
        title="Classic",
        description="A familiar four-space layout that preserves up to two blank lines.",
        indent_width=4,
        max_blank_lines=2,
        characteristics=("stable", "familiar", "consistent", "conservative"),
    ),
}


def list_style_profiles() -> tuple[StyleProfile, ...]:
    """Return supported profiles in stable display order."""
    return tuple(_PROFILES.values())


def get_style_profile(profile_id: str) -> StyleProfile:
    """Resolve a profile by its exact, stable identifier."""
    if not isinstance(profile_id, str):
        raise ValueError("style profile must be a string")
    try:
        return _PROFILES[profile_id]
    except KeyError as error:
        available = ", ".join(_PROFILES)
        raise ValueError(
            f"unknown Reaper style profile {profile_id!r}; available profiles: {available}"
        ) from error
