"""UI-independent contracts used by the native Kontexa Workbench."""
from __future__ import annotations

from typing import Any

from .engine import MAX_DOCUMENT_CHARS, _normalize_glossary
from .cognition import normalize_editorial_decisions


def document_character_count(value: str) -> int:
    """Count Unicode code points, matching the engine's document contract."""
    return len(value)


def validate_document_for_translation(value: str) -> None:
    if not isinstance(value, str):
        raise ValueError("Документ должен быть текстом UTF-8.")
    if "\x00" in value:
        raise ValueError("Документ содержит неподдерживаемый NUL-символ.")
    if len(value) > MAX_DOCUMENT_CHARS:
        raise ValueError(f"Лимит Kontexa — {MAX_DOCUMENT_CHARS:,} символов.")
    try:
        value.encode("utf-8", errors="strict")
    except UnicodeEncodeError as exc:
        raise ValueError("Документ содержит некорректный Unicode-суррогат.") from exc


def build_translation_request(
    source: str,
    *,
    source_lang: str,
    target_lang: str,
    style: str,
    domain: str,
    glossary: list[dict[str, str]],
    chunk_chars: int,
    semantic_audit: bool,
    editorial_decisions: list[dict[str, Any]] | None = None,
) -> dict[str, Any]:
    """Validate and normalize user-controlled settings before queuing a job."""
    validate_document_for_translation(source)
    if not source.strip():
        raise ValueError("Добавь текст документа перед переводом.")
    for label, value, limit in (
        ("Исходный язык", source_lang, 80),
        ("Целевой язык", target_lang, 80),
        ("Стиль", style, 160),
        ("Домен", domain, 120),
    ):
        if not isinstance(value, str) or not value.strip() or len(value) > limit:
            raise ValueError(f"{label}: недопустимое значение или превышен лимит {limit} символов.")
        if any(ord(char) < 32 for char in value):
            raise ValueError(f"{label}: управляющие символы недопустимы.")
    if source_lang.casefold() == target_lang.casefold():
        raise ValueError("Исходный и целевой языки должны различаться.")
    if target_lang.casefold() in {"auto-detect", "auto-detection"}:
        raise ValueError("Автоопределение доступно только для исходного языка.")
    if isinstance(chunk_chars, bool) or not 800 <= chunk_chars <= 8000:
        raise ValueError("Размер сегмента должен быть от 800 до 8000 символов.")
    if not isinstance(semantic_audit, bool):
        raise ValueError("Параметр аудита должен быть логическим значением.")
    normalized_glossary = _normalize_glossary(glossary)
    approved_decisions = normalize_editorial_decisions(editorial_decisions)
    return {
        "text": source,
        "source_lang": source_lang,
        "target_lang": target_lang,
        "style": style,
        "domain": domain,
        "glossary": normalized_glossary,
        "chunk_chars": chunk_chars,
        "semantic_audit": semantic_audit,
        "editorial_decisions": approved_decisions,
    }
