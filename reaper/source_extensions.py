"""Semantic role pairs and deterministic source composition for Reaper .rpr files."""
from __future__ import annotations

import hashlib
import os
import re
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Iterable

from .parser import parse

_PAIR = re.compile(r"^[a-z]{2}$", re.ASCII | re.IGNORECASE)
_CHAIN = re.compile(r"^(?:[a-z]{2})+$", re.ASCII | re.IGNORECASE)
_BASE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_-]*$", re.ASCII)
_MARKER = re.compile(r"^\s*(?:#|//)\s*@?reaper-role\s*[:=]\s*([a-z]{2})\s*$", re.I | re.M | re.ASCII)
MAX_ROLE_CODE_LENGTH = 64
DEFAULT_MAX_SOURCE_BYTES = 2_000_000


class SourceExtensionError(ValueError):
    """Invalid semantic role code, filename, or source composition."""


@dataclass(frozen=True, slots=True)
class EssenceRule:
    code: str
    terms: tuple[str, ...]

    def __post_init__(self) -> None:
        if not isinstance(self.code, str) or not _PAIR.fullmatch(self.code):
            raise SourceExtensionError("essence rule code must contain exactly two ASCII letters")
        if not self.terms or any(not isinstance(term, str) or not term for term in self.terms):
            raise SourceExtensionError("essence rules need non-empty matching terms")
        object.__setattr__(self, "code", self.code.lower())
        object.__setattr__(self, "terms", tuple(term.casefold() for term in self.terms))


@dataclass(frozen=True, slots=True)
class CompositionArtifact:
    output_path: Path
    extension_code: str
    source_hashes: tuple[str, str]
    source_bytes: int


DEFAULT_ESSENCE_RULES = (
    EssenceRule("ne", ("neural", "neuro", "inference", "tensor", "нейрофунк")),
    EssenceRule("ka", ("україн", "нехай", "імпортувати", "locale=uk", "most-uk")),
    EssenceRule("cp", ("compiler", "parser", "parse(", "canonical ir", "lowering")),
    EssenceRule("tr", ("transform", "rewrite", "pipeline", "conversion", "mapping")),
    EssenceRule("ax", ("arithmetic", "calculate", "aggregation", "sum(", "product(")),
    EssenceRule("vx", ("virtual machine", "interpreter", "runtime", "bytecode", "execute")),
)


def assign_two_letter_by_essence(code_2: str) -> str:
    """Validate and lowercase one caller-selected two-letter ASCII role code."""
    if not isinstance(code_2, str) or not _PAIR.fullmatch(code_2):
        raise SourceExtensionError(f"expected exactly two ASCII letters, got {code_2!r}")
    return code_2.lower()


def infer_two_letter_by_essence(
    source_text: str,
    *,
    classifier: Callable[[str], str] | None = None,
    rules: Iterable[EssenceRule] = DEFAULT_ESSENCE_RULES,
) -> str:
    """Prefer a source marker, then a host classifier, then deterministic rules.

    Ambiguous or unknown content is rejected; lexical matching is not presented
    as a general semantic understanding of arbitrary source programs.
    """
    if not isinstance(source_text, str) or not source_text.strip():
        raise SourceExtensionError("cannot classify empty source text")
    markers = {
        match.group(1).lower()
        for match in _MARKER.finditer("\n".join(source_text.splitlines()[:32]))
    }
    if len(markers) > 1:
        raise SourceExtensionError("source declares conflicting reaper-role markers")
    if markers:
        return assign_two_letter_by_essence(next(iter(markers)))
    if classifier is not None:
        try:
            return assign_two_letter_by_essence(classifier(source_text))
        except SourceExtensionError:
            raise
        except Exception as error:
            raise SourceExtensionError(f"role classifier failed: {error}") from error

    content = source_text.casefold()
    scores = [(sum(content.count(term) for term in rule.terms), rule.code) for rule in rules]
    scores = [(score, code) for score, code in scores if score]
    if not scores:
        raise SourceExtensionError(
            "source essence is unknown; add '# reaper-role: xx' or supply a classifier"
        )
    best = max(score for score, _ in scores)
    winners = sorted(code for score, code in scores if score == best)
    if len(winners) != 1:
        raise SourceExtensionError("source essence is ambiguous: " + ", ".join(winners))
    return winners[0]


def get_composition_extension(filepath: str | Path) -> str | None:
    """Extract an even-length role-code chain immediately before final .rpr."""
    path = Path(filepath)
    if path.suffix.casefold() != ".rpr":
        return None
    _base, dot, chain = path.name[:-4].rpartition(".")
    if not dot or not _base or len(chain) > MAX_ROLE_CODE_LENGTH or not _CHAIN.fullmatch(chain):
        return None
    return chain.lower()


def get_two_letter_ext(filepath: str | Path) -> str | None:
    code = get_composition_extension(filepath)
    return code if code is not None and len(code) == 2 else None


def get_extension_pairs(filepath: str | Path) -> tuple[str, ...] | None:
    code = get_composition_extension(filepath)
    return tuple(code[i:i + 2] for i in range(0, len(code), 2)) if code else None


def compose_extension_codes(*codes: str) -> str:
    if len(codes) < 2:
        raise SourceExtensionError("composition requires at least two role-code chains")
    normalized = []
    for code in codes:
        if not isinstance(code, str) or not _CHAIN.fullmatch(code):
            raise SourceExtensionError(f"invalid role-code chain: {code!r}")
        normalized.append(code.lower())
    combined = "".join(normalized)
    if len(combined) > MAX_ROLE_CODE_LENGTH:
        raise SourceExtensionError(f"role-code chain exceeds {MAX_ROLE_CODE_LENGTH} letters")
    return combined


def sum_two_exts_into_four(ext_first: str, ext_second: str) -> str:
    return compose_extension_codes(
        assign_two_letter_by_essence(ext_first),
        assign_two_letter_by_essence(ext_second),
    )


def build_merged_rpr_name(base_name: str, ext_first: str, ext_second: str) -> str:
    if not isinstance(base_name, str) or not _BASE.fullmatch(base_name):
        raise SourceExtensionError("base name must use ASCII letters, digits, '_' or '-'")
    return f"{base_name}.{sum_two_exts_into_four(ext_first, ext_second)}.rpr"


def _validate_source(text: str, filename: str) -> None:
    try:
        parse(text, filename)
    except Exception as error:
        raise SourceExtensionError(f"invalid Reaper source in {filename}: {error}") from error


def tag_reaper_source_file(
    filepath: str | Path,
    *,
    code: str | None = None,
    classifier: Callable[[str], str] | None = None,
    rules: Iterable[EssenceRule] = DEFAULT_ESSENCE_RULES,
    max_source_bytes: int = DEFAULT_MAX_SOURCE_BYTES,
) -> Path:
    """Parse, classify and atomically add a role pair without changing source bytes."""
    source = Path(filepath)
    if source.suffix.casefold() != ".rpr" or get_composition_extension(source):
        raise SourceExtensionError("tagging expects an untagged <base>.rpr source")
    if not source.is_file() or max_source_bytes < 1:
        raise SourceExtensionError("source must exist and max_source_bytes must be positive")
    raw = source.read_bytes()
    if len(raw) > max_source_bytes:
        raise SourceExtensionError(f"source exceeds the {max_source_bytes}-byte limit")
    try:
        text = raw.decode("utf-8")
    except UnicodeError as error:
        raise SourceExtensionError("Reaper source must be valid UTF-8") from error
    _validate_source(text, str(source))
    role = assign_two_letter_by_essence(code) if code is not None else infer_two_letter_by_essence(
        text, classifier=classifier, rules=rules
    )
    destination = source.with_name(f"{source.stem}.{role}.rpr")
    if destination.exists():
        raise SourceExtensionError(f"tagged destination already exists: {destination}")
    linked = False
    try:
        os.link(source, destination)
        linked = True
        source.unlink()
    except OSError as error:
        if linked and source.exists():
            try:
                destination.unlink(missing_ok=True)
            except OSError:
                pass
        raise SourceExtensionError(f"cannot tag {source}: {error}") from error
    return destination


def merge_reaper_sources(
    first_filepath: str | Path,
    second_filepath: str | Path,
    *,
    base_name: str = "code",
    output_dir: str | Path | None = None,
    overwrite: bool = False,
    max_source_bytes: int = DEFAULT_MAX_SOURCE_BYTES,
) -> CompositionArtifact:
    """Validate and concatenate two tagged sources in argument order.

    The files and output must share a directory so relative imports retain
    their resolution base. Composition is not execution or IR linking.
    """
    first, second = Path(first_filepath).resolve(), Path(second_filepath).resolve()
    if first == second or first.parent != second.parent:
        raise SourceExtensionError("inputs must be distinct files in the same directory")
    directory = first.parent if output_dir is None else Path(output_dir).resolve()
    if directory != first.parent or max_source_bytes < 1:
        raise SourceExtensionError(
            "output directory must match inputs and source limit must be positive"
        )
    first_code, second_code = get_composition_extension(first), get_composition_extension(second)
    if first_code is None or second_code is None:
        raise SourceExtensionError(
            "both inputs need <base>.<even-letter-role-chain>.rpr filenames"
        )
    role_code = compose_extension_codes(first_code, second_code)
    if not isinstance(base_name, str) or not _BASE.fullmatch(base_name):
        raise SourceExtensionError("base name must use ASCII letters, digits, '_' or '-'")
    destination = directory / f"{base_name}.{role_code}.rpr"
    if destination in {first, second}:
        raise SourceExtensionError("composition output must not overwrite an input")
    if destination.exists() and not overwrite:
        raise SourceExtensionError(f"composition output already exists: {destination}")
    try:
        first_raw, second_raw = first.read_bytes(), second.read_bytes()
        if len(first_raw) + len(second_raw) > max_source_bytes:
            raise SourceExtensionError(f"composition inputs exceed {max_source_bytes} bytes")
        first_text, second_text = first_raw.decode("utf-8"), second_raw.decode("utf-8")
    except UnicodeError as error:
        raise SourceExtensionError("composition inputs must be valid UTF-8") from error
    except OSError as error:
        raise SourceExtensionError(f"cannot read composition input: {error}") from error
    _validate_source(first_text, str(first))
    _validate_source(second_text, str(second))
    first_hash = hashlib.sha256(first_raw).hexdigest()
    second_hash = hashlib.sha256(second_raw).hexdigest()
    boundary = f"\n# Reaper composition boundary: {second.name} sha256={second_hash}\n"
    combined = first_text
    if not combined.endswith(("\n", "\r")):
        combined += "\n"
    combined += boundary + second_text
    encoded = combined.encode("utf-8")
    if len(encoded) > max_source_bytes:
        raise SourceExtensionError(f"composed source exceeds {max_source_bytes} bytes")
    _validate_source(combined, str(destination))

    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "wb", prefix=".reaper-compose-", suffix=".tmp", dir=directory, delete=False
        ) as stream:
            temporary = Path(stream.name)
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        if overwrite:
            os.replace(temporary, destination)
            temporary = None
        else:
            os.link(temporary, destination)
    except FileExistsError as error:
        raise SourceExtensionError(f"composition output already exists: {destination}") from error
    except OSError as error:
        raise SourceExtensionError(f"cannot write composed source {destination}: {error}") from error
    finally:
        if temporary is not None:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass
    return CompositionArtifact(destination, role_code, (first_hash, second_hash), len(encoded))
