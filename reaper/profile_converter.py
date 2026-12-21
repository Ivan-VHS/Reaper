"""Source-preserving, bidirectional converter for Reaper keyword profiles."""
from __future__ import annotations
from dataclasses import dataclass
from typing import Any, Callable
import hashlib
import json

class ProfileConversionError(ValueError):
    """Conversion would alter semantics or cannot be parsed by the target profile."""

@dataclass(frozen=True, slots=True)
class ConversionResult:
    source_profile: str
    target_profile: str
    source: str
    converted: str
    semantic_sha256: str
    changed_tokens: int

def _json_value(value: Any) -> Any:
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    if isinstance(value, (tuple, list)):
        return [_json_value(x) for x in value]
    if isinstance(value, dict):
        return {str(key): _json_value(value[key]) for key in sorted(value, key=str)}
    return {"type": type(value).__name__}

def _ast_shape(node: Any) -> Any:
    return {"kind": getattr(node, "kind", None), "value": _json_value(getattr(node, "value", None)),
            "metadata": _json_value(getattr(node, "metadata", None)),
            "children": [_ast_shape(child) for child in (getattr(node, "children", None) or [])]}

def ast_fingerprint(tree: Any) -> str:
    payload = json.dumps(_ast_shape(tree), ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(payload.encode("utf-8")).hexdigest()

def convert_source(source: str, filename: str, target_profile_id: str, *,
                   source_profile_id: str | None = None, tokenizer: Callable[..., list[Any]] | None = None,
                   parser: Callable[..., Any] | None = None, profile_resolver: Callable[..., Any] | None = None) -> ConversionResult:
    if not isinstance(source, str):
        raise TypeError("source must be text")
    if tokenizer is None:
        from .lexer import tokenize as tokenizer
    if parser is None:
        from .parser import parse as parser
    if profile_resolver is None:
        from .syntax_profiles import resolve_syntax_profile as profile_resolver
    source_profile = profile_resolver(source_profile_id, filename)
    target_profile = profile_resolver(target_profile_id, None)
    if getattr(target_profile, "profile_id", None) != target_profile_id:
        raise ProfileConversionError(f"target profile did not resolve exactly: {target_profile_id}")
    source_ast = parser(source, filename, syntax=source_profile.profile_id)
    tokens = tokenizer(source, filename, syntax=source_profile.profile_id)
    aliases = dict(getattr(target_profile, "keyword_aliases", {}))
    reverse = {}
    for spelling, canonical in sorted(aliases.items()):
        reverse.setdefault(canonical, spelling)
    if target_profile_id == "ka":
        reverse.update({"make":"нехай", "vary":"змінна", "change":"змінити", "craft":"функція",
            "yield":"повернути", "emit":"вивести", "when":"якщо", "otherwise":"інакше",
            "each":"для_кожного", "in":"серед", "loop":"цикл", "while":"поки",
            "continue":"продовжити", "true":"істина", "false":"хиба", "nothing":"нічого",
            "and":"і", "or":"або", "not":"не", "import":"імпорт", "export":"експорт", "as":"як"})
    keyword_kinds = {value.upper() for value in aliases.values()}
    keyword_kinds.update({"MAKE","VARY","CHANGE","CRAFT","YIELD","EMIT","WHEN","OTHERWISE","EACH","IN","LOOP",
        "WHILE","CONTINUE","TRUE","FALSE","NOTHING","AND","OR","NOT","IMPORT","EXPORT","AS","ATTEMPT","RECOVER","FINALLY","THROW"})
    edits = []
    for token in tokens:
        if getattr(token, "kind", "") not in keyword_kinds or getattr(token, "span", None) is None:
            continue
        canonical = token.kind.lower()
        replacement = canonical if target_profile_id in {"reaper", "reaper-flow", "classic"} else reverse.get(canonical, canonical)
        if source[token.span.start:token.span.end] != replacement:
            edits.append((token.span.start, token.span.end, replacement))
    converted = source
    for start, end, replacement in reversed(edits):
        converted = converted[:start] + replacement + converted[end:]
    from pathlib import Path
    suffix = {"reaper":".rpr","reaper-flow":".rflow","ka":".ka","most-ru":".most","most-uk":".most-uk","classic":".rclass"}.get(target_profile_id)
    output_name = str(Path(filename).with_suffix(suffix)) if suffix else filename
    destination_ast = parser(converted, output_name, syntax=target_profile_id)
    source_hash, target_hash = ast_fingerprint(source_ast), ast_fingerprint(destination_ast)
    if source_hash != target_hash:
        raise ProfileConversionError("canonical AST fingerprint changed during profile conversion")
    return ConversionResult(source_profile.profile_id, target_profile_id, source, converted, source_hash, len(edits))
