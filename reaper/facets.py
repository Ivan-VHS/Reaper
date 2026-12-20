"""One entry point for Reaper's many language facets.

Native Reaper surfaces are spelling/selection profiles over one parser and
semantic core. Foreign paradigms are deliberately labelled isolated adapters;
polyglot files compose those adapters through explicit, ordered blocks.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any, Callable

from .errors import ReaperError
from .multisyntax import (
    MultiSyntaxError,
    list_syntaxes,
    run_polyglot,
    run_source as run_frontend,
    validate_polyglot,
    validate_source as validate_frontend,
)
from .parser import parse
from .syntax_profiles import (
    SyntaxProfile,
    SyntaxProfileError,
    available_syntax_profiles,
    get_syntax_profile,
    resolve_syntax_profile,
)


class FacetError(ValueError):
    """An unknown or invalid Reaper facet selection."""


@dataclass(frozen=True, slots=True)
class FacetSpec:
    facet_id: str
    kind: str
    paradigm: str
    description: str
    extensions: tuple[str, ...]
    status: str
    semantic_contract: str
    profile_id: str | None = None
    frontend_id: str | None = None
    version: str | None = None
    locale: str | None = None

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


_NATIVE_PARADIGMS = {
    "reaper": "structured / flow-first",
    "reaper-flow": "flow-oriented / compositional",
    "classic": "imperative / familiar aliases",
    "most-ru": "Russian-localized / structured",
    "most-uk": "Ukrainian-localized / structured",
    "ka": "Ukrainian-first / structured",
}

_NATIVE_DESCRIPTIONS = {
    "reaper": "Canonical Reaper source surface. The reference language and semantic authority.",
    "reaper-flow": "Flow-first source selection over the canonical Reaper grammar and runtime.",
    "classic": "Familiar let/var/set/fn/return/print spellings mapped to canonical Reaper constructs.",
    "most-ru": "Russian MOST keyword aliases mapped exactly to canonical Reaper tokens.",
    "most-uk": "Ukrainian MOST keyword aliases mapped exactly to canonical Reaper tokens.",
    "ka": "Ukrainian-first Reaper source profile with exact aliases and canonical semantics.",
}

_ALIASES = {
    "native": "reaper",
    "canonical": "reaper",
    "standard": "reaper",
    "core": "reaper",
    "flow": "reaper-flow",
    "flow-first": "reaper-flow",
    "imperative": "classic",
    "traditional": "classic",
    "russian": "most-ru",
    "most-russian": "most-ru",
    "ukrainian-most": "most-uk",
    "ukrainian": "ka",
    "ua": "ka",
    "code-uk": "ka",
    "dataflow": "pipeline",
    "stack": "forth",
    "stack-machine": "forth",
    "befunge": "befunge93",
}

_POLYGLOT = FacetSpec(
    facet_id="polyglot",
    kind="composition",
    paradigm="multi-frontend / explicit composition",
    description="A source-ordered sequence of explicitly tagged, isolated frontend blocks.",
    extensions=(".polyglot",),
    status="implemented",
    semantic_contract="ordered-isolated-adapters",
)

def _build_registry() -> tuple[dict[str, FacetSpec], dict[str, str]]:
    registry: dict[str, FacetSpec] = {}
    extensions: dict[str, str] = {}

    for profile in available_syntax_profiles():
        profile_id = profile.profile_id
        spec = FacetSpec(
            facet_id=profile_id,
            kind="native-surface",
            paradigm=_NATIVE_PARADIGMS.get(profile_id, "canonical Reaper surface"),
            description=_NATIVE_DESCRIPTIONS.get(profile_id, profile.description),
            extensions=tuple(profile.extensions),
            status="experimental" if profile.experimental else "implemented",
            semantic_contract="reaper-canonical-core",
            profile_id=profile_id,
            version=profile.version,
            locale=profile.locale,
        )
        registry[spec.facet_id] = spec
        for extension in spec.extensions:
            previous = extensions.get(extension)
            if previous and previous != spec.facet_id:
                raise RuntimeError(f"facet extension collision: {extension}")
            extensions[extension] = spec.facet_id

    for frontend in list_syntaxes():
        frontend_id = str(frontend["name"])
        if frontend_id == "reaper":
            continue
        spec = FacetSpec(
            facet_id=frontend_id,
            kind="foreign-frontend",
            paradigm=str(frontend["paradigm"]),
            description=str(frontend["description"]),
            extensions=tuple(frontend["extensions"]),
            status=str(frontend["status"]),
            semantic_contract="isolated-frontend-adapter",
            frontend_id=frontend_id,
        )
        registry[spec.facet_id] = spec
        for extension in spec.extensions:
            previous = extensions.get(extension)
            if previous and previous != spec.facet_id:
                raise RuntimeError(f"facet extension collision: {extension}")
            extensions[extension] = spec.facet_id

    registry[_POLYGLOT.facet_id] = _POLYGLOT
    for extension in _POLYGLOT.extensions:
        extensions[extension] = _POLYGLOT.facet_id
    return registry, extensions


_FACETS, _EXTENSIONS = _build_registry()


def list_facets(*, kind: str | None = None) -> list[dict[str, Any]]:
    """Return the stable, serializable facet catalogue."""
    if kind is not None and kind not in {
        "native-surface", "foreign-frontend", "composition"
    }:
        raise FacetError(
            "kind must be native-surface, foreign-frontend, or composition"
        )
    return [
        _FACETS[name].to_dict()
        for name in sorted(_FACETS)
        if kind is None or _FACETS[name].kind == kind
    ]


def resolve_facet(
    facet: str | FacetSpec | None = None,
    *,
    filename: str | Path | None = None,
) -> FacetSpec:
    """Resolve an explicit facet, otherwise use a registered extension.

    There is no source-content guessing. Unknown extensions retain the
    historical canonical Reaper default.
    """
    if isinstance(facet, FacetSpec):
        return facet
    if facet is not None:
        normalized = str(facet).strip().casefold().replace("_", "-")
        normalized = _ALIASES.get(normalized, normalized)
        try:
            return _FACETS[normalized]
        except KeyError as error:
            available = ", ".join(sorted(_FACETS))
            raise FacetError(
                f"unknown facet {facet!r}; available facets: {available}"
            ) from error

    if filename is not None:
        suffix = Path(str(filename).split("?", 1)[0]).suffix.casefold()
        facet_id = _EXTENSIONS.get(suffix)
        if facet_id is not None:
            return _FACETS[facet_id]
        # Retain the native default for memory buffers and unknown extensions.
        native = resolve_syntax_profile(filename=str(filename))
        return _FACETS[native.profile_id]
    return _FACETS["reaper"]


def _effective_native_filename(
    filename: str | Path,
    spec: FacetSpec,
    *,
    explicitly_selected: bool,
) -> str:
    """Make the selected native profile visible to the existing runtime router."""
    original = str(filename)
    path = Path(original)
    suffix = path.suffix.casefold()
    if suffix in spec.extensions and suffix:
        return original
    if not explicitly_selected and suffix:
        return original
    extension = spec.extensions[0]
    if suffix:
        return str(path.with_suffix(extension))
    return original + extension


def check_facet(
    source: str,
    facet: str | FacetSpec | None = None,
    *,
    filename: str | Path = "<memory>",
) -> dict[str, Any]:
    """Check one facet without executing source code."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    spec = resolve_facet(facet, filename=filename)
    name = str(filename)

    if spec.kind == "native-surface":
        assert spec.profile_id is not None
        # Pass the profile explicitly: the parser canonicalizes exact aliases
        # before producing the same Reaper AST used by every native surface.
        parse(source, name, syntax=spec.profile_id)
        return {
            "schema": "reaper.facet-check.v1",
            "facet": spec.facet_id,
            "kind": spec.kind,
            "semantic_contract": spec.semantic_contract,
            "filename": name,
            "source_sha256": hashlib.sha256(source.encode("utf-8")).hexdigest(),
            "valid": True,
            "execution_performed": False,
        }

    if spec.kind == "composition":
        report = validate_polyglot(source, filename=name)
        return {
            **report,
            "facet": spec.facet_id,
            "kind": spec.kind,
            "semantic_contract": spec.semantic_contract,
        }

    assert spec.frontend_id is not None
    report = validate_frontend(spec.frontend_id, source, filename=name)
    return {
        **report,
        "facet": spec.facet_id,
        "kind": spec.kind,
        "semantic_contract": spec.semantic_contract,
    }


def execute_facet(
    source: str,
    facet: str | FacetSpec | None = None,
    *,
    filename: str | Path = "<memory>",
    input_text: str = "",
    max_steps: int = 1_000_000,
    output: Callable[[str], None] | None = None,
) -> dict[str, Any]:
    """Execute one selected facet under its existing bounded frontend."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    if isinstance(max_steps, bool) or not isinstance(max_steps, int) or max_steps < 1:
        raise FacetError("max_steps must be a positive integer")

    spec = resolve_facet(facet, filename=filename)
    name = str(filename)
    if spec.kind == "composition":
        result = run_polyglot(
            source,
            filename=name,
            input_text=input_text,
            max_steps=max_steps,
            output=output,
        )
    elif spec.kind == "native-surface":
        native_name = _effective_native_filename(
            filename,
            spec,
            explicitly_selected=facet is not None,
        )
        # The native interpreter remains the semantic authority. A synthetic
        # extension is used only when an explicit facet overrides the filename.
        result = run_frontend(
            "reaper",
            source,
            filename=native_name,
            input_text=input_text,
            max_steps=max_steps,
            output=output,
        )
    else:
        assert spec.frontend_id is not None
        result = run_frontend(
            spec.frontend_id,
            source,
            filename=name,
            input_text=input_text,
            max_steps=max_steps,
            output=output,
        )

    return {
        **result,
        "facet": spec.facet_id,
        "facet_kind": spec.kind,
        "semantic_contract": spec.semantic_contract,
    }


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-facets",
        description="Select, inspect, validate and run Reaper language facets.",
    )
    parser.add_argument("source", nargs="?", type=Path)
    parser.add_argument("--facet", help="explicit facet id or exact alias")
    parser.add_argument("--list", action="store_true", help="list registered language facets")
    parser.add_argument("--kind", choices=("native-surface", "foreign-frontend", "composition"))
    parser.add_argument("--check", action="store_true", help="validate without executing source")
    parser.add_argument("--json", action="store_true", help="emit a structured JSON report")
    parser.add_argument("--steps", type=int, default=1_000_000, help="execution step budget")
    parser.add_argument("--input", default="", help="bounded text input for supported adapters")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.list:
            if args.source or args.facet or args.check:
                parser.error("--list cannot be combined with a source, --facet or --check")
            result: dict[str, Any] = {
                "schema": "reaper.facet-registry.v1",
                "facets": list_facets(kind=args.kind),
            }
        else:
            if args.source is None:
                parser.error("source is required unless --list is used")
            source = args.source.read_text(encoding="utf-8")
            result = (
                check_facet(source, args.facet, filename=args.source)
                if args.check
                else execute_facet(
                    source,
                    args.facet,
                    filename=args.source,
                    input_text=args.input,
                    max_steps=args.steps,
                )
            )

        if args.json:
            print(json.dumps(result, ensure_ascii=False, indent=2, default=str))
        elif args.list:
            for item in result["facets"]:
                print(
                    f"{item['facet_id']:<12} "
                    f"{item['kind']:<18} "
                    f"{item['paradigm']:<34} "
                    f"{item['status']}"
                )
        elif args.check:
            print(f"Reaper facet check: {result.get('facet', result.get('syntax'))} valid; no execution")
        else:
            for line in result.get("output", []):
                print(line, end="" if line.endswith("\n") else "\n")
            print(
                f"Reaper facet: {result['facet']} "
                f"({result.get('steps', 0)} steps)"
            )
        return 0
    except (OSError, UnicodeError, ReaperError, FacetError, SyntaxProfileError, MultiSyntaxError, ValueError) as error:
        print(f"reaper-facets: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
