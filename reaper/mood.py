"""Mood modifier vocabulary and normalized function contracts for Reaper."""

from __future__ import annotations

from typing import Any, Iterable


SUPER_MODIFIERS = frozenset({
    "super",
    "ultra", "hyper", "mega", "supreme", "overdrive", "hypersonic", "colossal", "mammoth", "titan", "titanic", "monumental", "gargantuan", "cosmic", "astral", "celestial", "transcendent", "godlike", "mythic", "legendary", "epic", "heroic", "unstoppable", "invincible", "relentless", "ferocious", "furious", "blazing", "scorching", "volcanic", "seismic", "thunderous", "booming", "crushing", "heavyweight", "maximum", "maxed", "peak", "apex", "zenith", "prime", "sovereign", "alpha", "omega", "supercharged", "turbocharged", "amplified", "magnified", "high-voltage", "electric", "untamed"
})
SAD_MODIFIERS = frozenset({
    "sad",
    "melancholic", "melancholy", "sorrowful", "mournful", "woeful", "gloomy", "somber", "bleak", "dismal", "dreary", "forlorn", "desolate", "lonely", "lonesome", "isolated", "hollow", "empty", "numb", "heartbroken", "anguished", "grief-stricken", "tearful", "weeping", "wistful", "nostalgic", "regretful", "remorseful", "heavy-hearted", "downcast", "dejected", "despondent", "hopeless", "melancholia", "dirge-like", "elegiac", "lamenting", "plaintive", "bittersweet", "fading", "dim", "shadowed", "ashy", "cold", "frostbitten", "rain-soaked", "midnight", "brooding", "sullen", "morose", "tragic"
})
HAPPY_MODIFIERS = frozenset({
    "happy",
    "joyful", "joyous", "cheerful", "merry", "jovial", "gleeful", "elated", "euphoric", "ecstatic", "blissful", "radiant", "sunny", "sunlit", "bright", "luminous", "beaming", "bubbly", "buoyant", "upbeat", "uplifting", "exuberant", "vibrant", "lively", "sprightly", "playful", "carefree", "lighthearted", "breezy", "warm", "golden", "festive", "celebratory", "jubilant", "triumphant", "hopeful", "optimistic", "grateful", "serene", "content", "tranquil", "peppy", "perky", "zesty", "sparkling", "shimmering", "feel-good", "heartwarming", "spirited", "vivacious", "sun-drenched"
})
COMPOUND_MODIFIERS = frozenset({"superhappy", "supersad"})
MOOD_MODIFIERS = SUPER_MODIFIERS | SAD_MODIFIERS | HAPPY_MODIFIERS | COMPOUND_MODIFIERS

_RESULT_EXPECTATIONS = {
    "truthy": "a truthy value",
    "falsy": "a falsy value",
    "boolean": "a Boolean value",
    "true": "the Boolean value true",
    "false": "the Boolean value false",
}


def is_mood_modifier(word: str) -> bool:
    """Return whether a spelling is one of the exact registered modifiers."""
    return isinstance(word, str) and word in MOOD_MODIFIERS


def mood_modifier_family(word: str) -> str | None:
    """Return the stable family name for a registered mood descriptor."""
    if not isinstance(word, str):
        return None
    if word in COMPOUND_MODIFIERS:
        return "compound"
    if word in SUPER_MODIFIERS:
        return "intensity"
    if word in SAD_MODIFIERS:
        return "negative"
    if word in HAPPY_MODIFIERS:
        return "positive"
    return None


def build_mood_profile(modifiers: Iterable[str]) -> dict[str, Any]:
    """Normalize modifiers without coercing or changing returned values."""
    words = tuple(modifiers)
    if len(words) > 8:
        raise ValueError("a function may have at most eight mood modifiers")
    if any(not is_mood_modifier(word) for word in words):
        raise ValueError("unknown mood modifier")
    if len(set(words)) != len(words):
        raise ValueError("a mood modifier cannot be repeated")

    expanded: list[str] = []
    for word in words:
        if word == "superhappy":
            expanded.extend(("super", "happy"))
        elif word == "supersad":
            expanded.extend(("super", "sad"))
        else:
            expanded.append(word)

    intensity = [word for word in expanded if word in SUPER_MODIFIERS]
    positive = [word for word in expanded if word in HAPPY_MODIFIERS]
    negative = [word for word in expanded if word in SAD_MODIFIERS]
    if len(intensity) > 1:
        raise ValueError("choose only one intensity modifier")
    if positive and negative:
        raise ValueError("positive and negative mood modifiers cannot be combined")

    result_contract = None
    has_super = "super" in expanded
    has_happy = "happy" in expanded
    has_sad = "sad" in expanded
    if has_super and has_happy:
        result_contract = "true"
    elif has_super and has_sad:
        result_contract = "false"
    elif has_super:
        result_contract = "boolean"
    elif has_happy:
        result_contract = "truthy"
    elif has_sad:
        result_contract = "falsy"

    valence = "positive" if positive else "negative" if negative else None
    return {
        "schema": "reaper.mood-profile.v1",
        "modifiers": list(words),
        "intensity": intensity[0] if intensity else None,
        "valence": valence,
        "descriptors": [
            word for word in words
            if word in SAD_MODIFIERS or word in HAPPY_MODIFIERS or word in COMPOUND_MODIFIERS
        ],
        "result_contract": result_contract,
    }


def result_contract_expectation(contract: str) -> str:
    """Return a readable expectation for a known result contract."""
    return _RESULT_EXPECTATIONS.get(contract, "a valid result")
