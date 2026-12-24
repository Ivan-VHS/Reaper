"""Q-baka: safe, data-only syntax federation for Reaper.

Q-baka composes surface vocabularies into versioned Reaper syntax profiles.
It never loads executable extension code: aliases resolve only to canonical
Reaper keywords and every profile uses the existing parser and runtime.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from threading import RLock
from typing import Any, Mapping

from .syntax_profiles import (
    CORE_KEYWORDS,
    SyntaxProfile,
    SyntaxProfileError,
    available_syntax_profiles,
    get_syntax_profile,
    register_syntax_profile,
    supported_source_extensions,
)

REGISTRY_SCHEMA = "reaper.qbaka.registry.v1"
VALIDATION_SCHEMA = "reaper.qbaka.validation.v1"
MAX_REGISTRY_BYTES = 1_048_576
MAX_PROFILES = 128
MAX_EXTENDS = 16
MAX_ALIASES = 256
MAX_DESCRIPTION_CHARS = 240
# Targets accepted by the implemented Reaper parser, not merely reserved words.
CANONICAL_KEYWORD_TARGETS = frozenset({
    "make", "vary", "reg", "change", "craft", "scenario", "yield", "emit",
    "when", "otherwise", "each", "in", "loop", "while", "continue",
    "true", "false", "nothing", "and", "or", "not", "import", "export", "as",
})
_PROFILE_ID = re.compile(r"^[a-z][a-z0-9-]{1,47}$")
_VERSION = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-[a-z0-9.-]+)?$")
_AUTOLOAD_LOCK = RLock()
_AUTOLOAD_DONE = False
_AUTOLOAD_REPORT: dict[str, Any] = {
    "loaded": [],
    "errors": [],
    "registry": "",
}


class QbakaError(ValueError):
    """Invalid Q-baka manifest, incompatible extension, or registry failure."""


@dataclass(frozen=True, slots=True)
class QbakaProposal:
    """A declarative, non-executable syntax extension proposal."""

    profile_id: str
    version: str
    extensions: tuple[str, ...]
    extends: tuple[str, ...]
    keyword_aliases: Mapping[str, str]
    description: str = "Q-baka composed syntax profile."
    locale: str = "en"
    unicode_identifiers: bool = False

    @classmethod
    def from_mapping(cls, value: Mapping[str, Any]) -> "QbakaProposal":
        if not isinstance(value, Mapping):
            raise QbakaError("profile manifest must be a JSON object")
        allowed = {
            "profile_id", "version", "extensions", "extends",
            "keyword_aliases", "description", "locale",
            "unicode_identifiers",
        }
        unknown = set(value) - allowed
        if unknown:
            raise QbakaError(
                "unknown manifest fields: " + ", ".join(sorted(map(str, unknown)))
            )
        required = {"profile_id", "version", "extensions", "keyword_aliases"}
        missing = required - set(value)
        if missing:
            raise QbakaError(
                "missing manifest fields: " + ", ".join(sorted(missing))
            )
        extensions = value["extensions"]
        parents = value.get("extends", ["reaper"])
        aliases = value["keyword_aliases"]
        if not isinstance(extensions, list) or not all(isinstance(x, str) for x in extensions):
            raise QbakaError("extensions must be an array of strings")
        if not isinstance(parents, list) or not all(isinstance(x, str) for x in parents):
            raise QbakaError("extends must be an array of syntax profile IDs")
        if not isinstance(aliases, dict):
            raise QbakaError("keyword_aliases must be a JSON object")
        if not isinstance(value.get("unicode_identifiers", False), bool):
            raise QbakaError("unicode_identifiers must be a boolean")
        for field_name in ("profile_id", "version", "description", "locale"):
            if field_name in value and not isinstance(value[field_name], str):
                raise QbakaError(f"{field_name} must be a string")
        return cls(
            profile_id=value["profile_id"],
            version=value["version"],
            extensions=tuple(extensions),
            extends=tuple(parents),
            keyword_aliases=dict(aliases),
            description=value.get("description", "Q-baka composed syntax profile."),
            locale=value.get("locale", "en"),
            unicode_identifiers=value.get("unicode_identifiers", False),
        )

    def to_dict(self) -> dict[str, Any]:
        return {
            "profile_id": self.profile_id,
            "version": self.version,
            "extensions": list(self.extensions),
            "extends": list(self.extends),
            "keyword_aliases": dict(sorted(self.keyword_aliases.items())),
            "description": self.description,
            "locale": self.locale,
            "unicode_identifiers": self.unicode_identifiers,
        }


def _proposal_shape_errors(proposal: QbakaProposal) -> list[str]:
    """Check persisted manifest fields before they reach the profile registry."""
    errors: list[str] = []
    profile_id = proposal.profile_id
    if (
        not isinstance(profile_id, str)
        or profile_id != profile_id.strip()
        or not _PROFILE_ID.fullmatch(profile_id)
    ):
        errors.append("profile_id must be a trimmed lowercase slug (2–48 characters)")

    version = proposal.version
    if not isinstance(version, str) or not _VERSION.fullmatch(version):
        errors.append("version must be semantic version text such as 1.0.0")

    extensions = proposal.extensions
    if not 1 <= len(extensions) <= 16:
        errors.append("extensions must contain between 1 and 16 suffixes")
    normalized = tuple(
        extension.casefold() for extension in extensions
        if isinstance(extension, str)
    )
    if len(normalized) != len(extensions):
        errors.append("extensions must contain only strings")
    if len(set(normalized)) != len(normalized):
        errors.append("extensions must not contain duplicates")
    if any(
        extension != extension.strip()
        or not extension.startswith(".")
        or extension == "."
        or len(extension) > 16
        or not extension.isascii()
        or not extension[1:].replace("-", "").replace("_", "").isalnum()
        for extension in normalized
    ):
        errors.append("extensions must be simple ASCII suffixes such as .qbk")

    if len(proposal.extends) > MAX_EXTENDS:
        errors.append(f"extends may contain at most {MAX_EXTENDS} profiles")
    if len(set(proposal.extends)) != len(proposal.extends):
        errors.append("extends must not contain duplicate profile IDs")
    if not all(isinstance(parent, str) and parent.strip() for parent in proposal.extends):
        errors.append("extends must contain non-empty profile IDs")
    if proposal.locale not in {"en", "ru", "uk", "most"}:
        errors.append("locale must be one of: en, ru, uk, most")
    if not isinstance(proposal.description, str) or len(proposal.description.strip()) > MAX_DESCRIPTION_CHARS:
        errors.append(f"description must contain at most {MAX_DESCRIPTION_CHARS} characters")
    if len(proposal.keyword_aliases) > MAX_ALIASES:
        errors.append(f"keyword_aliases may contain at most {MAX_ALIASES} entries")
    return errors


def _default_registry_path() -> Path:
    configured = os.environ.get("REAPER_QBAKA_REGISTRY")
    if configured:
        return Path(configured).expanduser()
    return Path.home() / ".reaper" / "qbaka" / "registry.v1.json"


def _registered_id(profile_id: str) -> str:
    return f"qbaka-{profile_id}"


def _is_identifier(value: str, *, unicode_identifiers: bool) -> bool:
    if not value or len(value) > 64:
        return False
    first = value[0]
    if first != "_" and not (first.isalpha() and (unicode_identifiers or first.isascii())):
        return False
    for char in value[1:]:
        if char == "_":
            continue
        if not char.isalnum() or (not unicode_identifiers and not char.isascii()):
            return False
    return True


def _read_registry(path: Path) -> dict[str, Any]:
    if not path.exists():
        return {"schema": REGISTRY_SCHEMA, "profiles": []}
    try:
        if path.stat().st_size > MAX_REGISTRY_BYTES:
            raise QbakaError("Q-baka registry exceeds the 1 MiB size limit")
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise QbakaError(f"cannot read Q-baka registry {path}: {error}") from error
    if not isinstance(data, dict) or data.get("schema") != REGISTRY_SCHEMA:
        raise QbakaError(f"registry must use schema {REGISTRY_SCHEMA}")
    profiles = data.get("profiles")
    if not isinstance(profiles, list) or len(profiles) > MAX_PROFILES:
        raise QbakaError(f"registry profiles must be an array of at most {MAX_PROFILES} items")
    if not all(isinstance(item, dict) for item in profiles):
        raise QbakaError("every registry profile must be a JSON object")
    return {"schema": REGISTRY_SCHEMA, "profiles": profiles}


def _write_registry(path: Path, data: Mapping[str, Any]) -> None:
    encoded = json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    if len(encoded.encode("utf-8")) > MAX_REGISTRY_BYTES:
        raise QbakaError("updated Q-baka registry would exceed the 1 MiB size limit")
    path.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{path.name}.", suffix=".tmp", dir=str(path.parent)
    )
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, path)
    except OSError:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise


class QbakaEngine:
    """Validate, compose, install and inspect Q-baka syntax profiles."""

    def __init__(self, registry_path: str | Path | None = None) -> None:
        self.registry_path = Path(registry_path).expanduser() if registry_path else _default_registry_path()
        self._lock = RLock()

    def validate(
        self,
        proposal: QbakaProposal | Mapping[str, Any],
        *,
        installed_ids: set[str] | None = None,
    ) -> dict[str, Any]:
        item = proposal if isinstance(proposal, QbakaProposal) else QbakaProposal.from_mapping(proposal)
        errors: list[str] = []
        warnings: list[str] = []
        # Load installed parent profiles from this registry before composition.
        # This enables Q-baka profiles to inherit from earlier Q-baka profiles.
        registry_report = ensure_installed_profiles(self.registry_path, force=True)
        warnings.extend(
            f"registry profile skipped: {message}"
            for message in registry_report["errors"]
        )
        profile_id = item.profile_id.strip()
        registered_id = _registered_id(profile_id)

        if not _PROFILE_ID.fullmatch(profile_id) or profile_id != item.profile_id:
            errors.append("profile_id must be a trimmed lowercase slug (2–48 characters)")
        if not _VERSION.fullmatch(item.version) or item.version != item.version.strip():
            errors.append("version must be semantic version text such as 1.0.0")
        if not item.extensions or len(item.extensions) > 16:
            errors.append("extensions must contain between 1 and 16 suffixes")
        normalized_extensions = tuple(ext.casefold() for ext in item.extensions)
        if len(set(normalized_extensions)) != len(normalized_extensions):
            errors.append("extensions must not contain duplicates")
        if any(
            not ext.startswith(".") or ext == "." or len(ext) > 16
            or ext != ext.strip() or not ext.isascii()
            or not ext[1:].replace("-", "").replace("_", "").isalnum()
            for ext in normalized_extensions
        ):
            errors.append("extensions must be simple suffixes such as .qbk")
        if len(item.extends) > MAX_EXTENDS:
            errors.append(f"extends may contain at most {MAX_EXTENDS} profiles")
        if len(set(item.extends)) != len(item.extends):
            errors.append("extends must not contain duplicate profile IDs")
        if item.locale not in {"en", "ru", "uk", "most"}:
            errors.append("locale must be one of: en, ru, uk, most")
        if len(item.description.strip()) > MAX_DESCRIPTION_CHARS:
            errors.append(f"description may contain at most {MAX_DESCRIPTION_CHARS} characters")
        if len(item.keyword_aliases) > MAX_ALIASES:
            errors.append(f"keyword_aliases may contain at most {MAX_ALIASES} entries")

        installed = installed_ids or set()
        if profile_id in installed:
            errors.append(f"Q-baka profile {profile_id!r} is already installed")

        existing_registered: SyntaxProfile | None = None
        try:
            existing_registered = get_syntax_profile(registered_id)
        except SyntaxProfileError:
            pass
        if existing_registered is not None:
            errors.append(f"syntax profile ID {registered_id!r} is already registered")

        parents: list[SyntaxProfile] = []
        for parent_id in item.extends:
            try:
                parents.append(get_syntax_profile(parent_id))
            except SyntaxProfileError:
                errors.append(f"unknown parent syntax profile: {parent_id}")
        if len(parents) != len(item.extends):
            parents = []

        merged: dict[str, str] = {}
        for parent in parents:
            for alias, canonical in parent.keyword_aliases.items():
                if canonical not in CANONICAL_KEYWORD_TARGETS:
                    continue
                previous = merged.get(alias)
                if previous is not None and previous != canonical:
                    errors.append(
                        f"parent profiles disagree about alias {alias!r}: "
                        f"{previous!r} versus {canonical!r}"
                    )
                else:
                    merged[alias] = canonical

        for extension in normalized_extensions:
            if extension in supported_source_extensions():
                errors.append(f"source extension {extension!r} is already assigned")

        for alias, canonical in item.keyword_aliases.items():
            if not isinstance(alias, str) or not isinstance(canonical, str):
                errors.append("keyword aliases must map strings to strings")
                continue
            if not _is_identifier(alias, unicode_identifiers=item.unicode_identifiers):
                errors.append(f"alias {alias!r} is not a valid profile identifier")
                continue
            if canonical not in CANONICAL_KEYWORD_TARGETS:
                errors.append(
                    f"alias {alias!r} must map to a keyword supported by the current Reaper parser"
                )
                continue
            previous = merged.get(alias)
            if alias in CORE_KEYWORDS and previous is None:
                errors.append(
                    f"alias {alias!r} cannot shadow a reserved Reaper spelling"
                )
            elif previous is not None and previous != canonical:
                errors.append(
                    f"alias {alias!r} conflicts with inherited mapping to {previous!r}"
                )
            else:
                merged[alias] = canonical

        if not item.unicode_identifiers and any(
            not alias.isascii() for alias in merged
        ):
            errors.append("Unicode aliases require unicode_identifiers=true")

        if not item.keyword_aliases:
            warnings.append("profile adds no new aliases; it only composes its parent vocabularies")

        return {
            "schema": VALIDATION_SCHEMA,
            "profile_id": profile_id,
            "registered_profile_id": registered_id,
            "valid": not errors,
            "errors": errors,
            "warnings": warnings,
            "extends": list(item.extends),
            "extensions": list(normalized_extensions),
            "effective_keyword_aliases": dict(sorted(merged.items())),
            "grammar_id": "reaper-core-v1",
            "execution_performed": False,
        }

    def _make_syntax_profile(
        self, proposal: QbakaProposal, effective_aliases: Mapping[str, str]
    ) -> SyntaxProfile:
        return SyntaxProfile(
            profile_id=_registered_id(proposal.profile_id),
            version=proposal.version,
            extensions=tuple(ext.casefold() for ext in proposal.extensions),
            keyword_aliases=dict(effective_aliases),
            description=proposal.description.strip() or "Q-baka composed syntax profile.",
            experimental=False,
            grammar_id="reaper-core-v1",
            default_locale=proposal.locale,
            unicode_identifiers=proposal.unicode_identifiers,
        )

    def install(self, proposal: QbakaProposal | Mapping[str, Any]) -> dict[str, Any]:
        item = proposal if isinstance(proposal, QbakaProposal) else QbakaProposal.from_mapping(proposal)
        with self._lock:
            current = _read_registry(self.registry_path)
            installed_ids = {
                raw.get("profile_id") for raw in current["profiles"]
                if isinstance(raw.get("profile_id"), str)
            }
            report = self.validate(item, installed_ids=installed_ids)
            if not report["valid"]:
                raise QbakaError("; ".join(report["errors"]))

            if len(current["profiles"]) >= MAX_PROFILES:
                raise QbakaError(
                    f"Q-baka registry has reached the {MAX_PROFILES}-profile limit"
                )
            updated = {
                "schema": REGISTRY_SCHEMA,
                "profiles": [*current["profiles"], item.to_dict()],
            }
            _write_registry(self.registry_path, updated)
            try:
                register_syntax_profile(
                    self._make_syntax_profile(item, report["effective_keyword_aliases"])
                )
            except Exception as error:
                try:
                    _write_registry(self.registry_path, current)
                except Exception as rollback_error:
                    raise QbakaError(
                        f"profile registration failed ({error}); registry rollback failed ({rollback_error})"
                    ) from error
                raise QbakaError(f"profile registration failed: {error}") from error

        return {
            "schema": REGISTRY_SCHEMA,
            "installed": True,
            "profile_id": item.profile_id,
            "syntax_profile_id": report["registered_profile_id"],
            "extensions": report["extensions"],
            "extends": report["extends"],
            "registry": str(self.registry_path),
        }

    def list_installed(self) -> list[dict[str, Any]]:
        data = _read_registry(self.registry_path)
        result = []
        for raw in data["profiles"]:
            proposal = QbakaProposal.from_mapping(raw)
            result.append({
                "profile_id": proposal.profile_id,
                "syntax_profile_id": _registered_id(proposal.profile_id),
                "version": proposal.version,
                "extensions": list(proposal.extensions),
                "extends": list(proposal.extends),
                "locale": proposal.locale,
                "unicode_identifiers": proposal.unicode_identifiers,
            })
        return result


def ensure_installed_profiles(
    registry_path: str | Path | None = None,
    *,
    force: bool = False,
) -> dict[str, Any]:
    """Load data-only Q-baka profiles before syntax-profile resolution."""
    global _AUTOLOAD_DONE, _AUTOLOAD_REPORT
    is_default = registry_path is None
    with _AUTOLOAD_LOCK:
        if is_default and _AUTOLOAD_DONE and not force:
            return dict(_AUTOLOAD_REPORT)

        engine = QbakaEngine(registry_path)
        report: dict[str, Any] = {
            "registry": str(engine.registry_path),
            "loaded": [],
            "errors": [],
        }
        try:
            data = _read_registry(engine.registry_path)
        except QbakaError as error:
            report["errors"].append(str(error))
            if is_default:
                _AUTOLOAD_DONE = True
                _AUTOLOAD_REPORT = report
            return report

        pending = list(data["profiles"])
        seen_ids: set[str] = set()
        if len(pending) > MAX_PROFILES:
            report["errors"].append("registry profile count exceeds limit")
            pending = []

        while pending:
            progressed = False
            for raw in tuple(pending):
                try:
                    proposal = QbakaProposal.from_mapping(raw)
                    shape_errors = _proposal_shape_errors(proposal)
                    if shape_errors:
                        raise QbakaError("; ".join(shape_errors))
                    if proposal.profile_id in seen_ids:
                        raise QbakaError(f"duplicate profile ID {proposal.profile_id!r}")
                    parents: list[SyntaxProfile] = []
                    unavailable = False
                    for parent_id in proposal.extends:
                        try:
                            parents.append(get_syntax_profile(parent_id))
                        except SyntaxProfileError:
                            unavailable = True
                            break
                    if unavailable:
                        continue

                    merged: dict[str, str] = {}
                    for parent in parents:
                        for alias, canonical in parent.keyword_aliases.items():
                            if canonical not in CANONICAL_KEYWORD_TARGETS:
                                continue
                            previous = merged.get(alias)
                            if previous is not None and previous != canonical:
                                raise QbakaError(
                                    f"parent profiles disagree about alias {alias!r}"
                                )
                            merged[alias] = canonical

                    for alias, canonical in proposal.keyword_aliases.items():
                        if not isinstance(alias, str) or not isinstance(canonical, str):
                            raise QbakaError("keyword aliases must map strings to strings")
                        if not _is_identifier(alias, unicode_identifiers=proposal.unicode_identifiers):
                            raise QbakaError(f"invalid alias identifier {alias!r}")
                        if canonical not in CANONICAL_KEYWORD_TARGETS:
                            raise QbakaError(
                                f"alias {alias!r} maps to a keyword unsupported by the current Reaper parser"
                            )
                        previous = merged.get(alias)
                        if alias in CORE_KEYWORDS and previous is None:
                            raise QbakaError(
                                f"alias {alias!r} cannot shadow a reserved Reaper spelling"
                            )
                        if previous is not None and previous != canonical:
                            raise QbakaError(f"alias {alias!r} conflicts with an inherited mapping")
                        merged[alias] = canonical

                    if not proposal.unicode_identifiers and any(
                        not alias.isascii() for alias in merged
                    ):
                        raise QbakaError("Unicode aliases require unicode_identifiers=true")

                    profile = engine._make_syntax_profile(proposal, merged)
                    try:
                        existing = get_syntax_profile(profile.profile_id)
                    except SyntaxProfileError:
                        existing = None
                    if existing is not None:
                        if (
                            existing.version != profile.version
                            or existing.extensions != profile.extensions
                            or dict(existing.keyword_aliases) != dict(profile.keyword_aliases)
                            or existing.locale != profile.locale
                            or existing.unicode_identifiers != profile.unicode_identifiers
                        ):
                            raise QbakaError(
                                f"registered profile {profile.profile_id!r} differs from the registry"
                            )
                    else:
                        for extension in profile.extensions:
                            if extension in supported_source_extensions():
                                raise QbakaError(f"source extension {extension!r} is already assigned")
                        register_syntax_profile(profile)

                    report["loaded"].append(profile.profile_id)
                    seen_ids.add(proposal.profile_id)
                    pending.remove(raw)
                    progressed = True
                except (QbakaError, ValueError, TypeError) as error:
                    report["errors"].append(str(error))
                    pending.remove(raw)
                    progressed = True
            if not progressed:
                for raw in pending:
                    profile_id = raw.get("profile_id", "<unknown>")
                    report["errors"].append(
                        f"profile {profile_id!r} has an unresolved parent or dependency cycle"
                    )
                break

        if is_default:
            _AUTOLOAD_DONE = True
            _AUTOLOAD_REPORT = report
        return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-qbaka",
        description="Validate and install safe, data-only Q-baka syntax profiles.",
    )
    actions = parser.add_mutually_exclusive_group(required=True)
    actions.add_argument("--list", action="store_true", help="list profiles in the registry")
    actions.add_argument("--validate", metavar="MANIFEST", help="validate one profile manifest without installing it")
    actions.add_argument("--install", metavar="MANIFEST", help="install one validated profile manifest")
    parser.add_argument("--registry", metavar="PATH", help="registry file (defaults to ~/.reaper/qbaka/registry.v1.json)")
    parser.add_argument("--json", action="store_true", help="write structured JSON output")
    args = parser.parse_args(argv)

    try:
        engine = QbakaEngine(args.registry)
        if args.list:
            result: Any = {
                "schema": REGISTRY_SCHEMA,
                "profiles": engine.list_installed(),
                "registry": str(engine.registry_path),
            }
        else:
            manifest_path = Path(args.validate or args.install)
            raw = json.loads(manifest_path.read_text(encoding="utf-8"))
            proposal = QbakaProposal.from_mapping(raw)
            if args.validate:
                result = engine.validate(
                    proposal,
                    installed_ids={
                        item["profile_id"] for item in engine.list_installed()
                    },
                )
            else:
                result = engine.install(proposal)

        if args.json:
            print(json.dumps(result, ensure_ascii=False, indent=2))
        elif args.list:
            if not result["profiles"]:
                print("No Q-baka profiles installed.")
            for item in result["profiles"]:
                print(
                    f"{item['syntax_profile_id']:<28} "
                    f"{', '.join(item['extensions'])} "
                    f"v{item['version']}"
                )
        elif result.get("valid"):
            print(f"Q-baka profile {result['profile_id']}: valid; no code executed")
        elif result.get("installed"):
            print(
                f"Installed {result['syntax_profile_id']} "
                f"({', '.join(result['extensions'])})"
            )
        else:
            print("Q-baka profile validation failed: " + "; ".join(result["errors"]))
            return 1
        return 0
    except (OSError, UnicodeError, json.JSONDecodeError, QbakaError) as error:
        print(f"reaper-qbaka: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
