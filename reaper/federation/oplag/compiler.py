"""OPLAG bootstrap compiler: parse, validate and emit static platform manifests.

This module never loads native libraries, installs drivers, extracts package files,
executes payloads or contacts external services.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any

LANGUAGE_VERSION = "1.0.0"
MAX_SOURCE_BYTES = 1024 * 1024
MAX_PATH_LENGTH = 1024
MAX_FILE_BYTES = 512 * 1024 * 1024
_ALLOWED_ARCHITECTURES = {"x86", "x64", "arm64", "any"}
_ALLOWED_CONFIG_FORMATS = {"json", "toml", "yaml", "ini"}
_ALLOWED_LIBRARY_ABIS = {"cdecl", "stdcall", "win64", "system"}
_ALLOWED_SURFACE_LANGUAGES = {"html", "javascript", "css", "slint", "rust", "python", "reaper", "pytyliki", "toml"}
_ALLOWED_SURFACE_RENDERERS = {
    "browser_dom", "slint_native", "tk_native", "native_host",
    "reaper_ui_ir", "pytyliki_native",
}
_ALLOWED_SURFACE_OWNERS = {"reaper", "pytyliki"}
_ALLOWED_SURFACE_STATUSES = {"legacy", "internal", "generated"}
_ID_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_.-]{0,127}$")
_TARGET_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.+-]{0,127}$")
_PATH_COMPONENT_RE = re.compile(r"^[A-Za-z0-9_.@+-]+$")
_WINDOWS_RESERVED_COMPONENT_RE = re.compile(r"^(?:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\..*)?$", re.IGNORECASE)
_POLICY_DEFAULTS: dict[str, bool | int] = {
    "allow_driver_install": False,
    "allow_dll_load": False,
    "allow_network": False,
    "static_inspection_only": True,
    "max_file_bytes": MAX_FILE_BYTES,
}
_CLOUD_POLICY_DEFAULTS: dict[str, bool] = {
    "allow_cloud_provisioning": False,
    "allow_remote_execution": False,
    "allow_public_network": False,
    "allow_secret_export": False,
}
_CLOUD_DECLARATIONS = {
    "cloud", "compute", "storage", "queue", "network", "identity",
    "service", "autoscale", "replica", "slo", "depends",
}


@dataclass(frozen=True)
class Diagnostic:
    code: str
    message: str
    line: int
    column: int
    byte_offset: int

    def __str__(self) -> str:
        return f"{self.code} at {self.line}:{self.column} (byte {self.byte_offset}): {self.message}"


class OplagError(ValueError):
    """An OPLAG source or manifest validation error."""

    def __init__(self, diagnostic: Diagnostic) -> None:
        self.diagnostic = diagnostic
        super().__init__(str(diagnostic))


@dataclass(frozen=True)
class Token:
    kind: str
    value: str | int | bool
    line: int
    column: int
    start: int
    end: int


def _fail(
    code: str,
    message: str,
    line: int,
    column: int,
    byte_offset: int,
) -> None:
    raise OplagError(Diagnostic(code, message, line, column, byte_offset))


def _tokenize_line(line: str, line_number: int, base_offset: int) -> list[Token]:
    tokens: list[Token] = []
    index = 0
    while index < len(line):
        char = line[index]
        if char in " \t":
            index += 1
            continue
        if char == "#":
            break

        start = index
        if char == '"':
            index += 1
            escaped = False
            while index < len(line):
                current = line[index]
                if escaped:
                    escaped = False
                elif current == "\\":
                    escaped = True
                elif current == '"':
                    break
                index += 1
            if index >= len(line) or line[index] != '"':
                _fail(
                    "OPLAG-E0002",
                    "unterminated string literal",
                    line_number,
                    len(line[:start].encode("utf-8")) + 1,
                    base_offset + len(line[:start].encode("utf-8")),
                )
            index += 1
            raw = line[start:index]
            try:
                value = json.loads(raw)
            except json.JSONDecodeError as error:
                _fail(
                    "OPLAG-E0002",
                    f"invalid string escape: {error.msg}",
                    line_number,
                    len(line[:start].encode("utf-8")) + 1,
                    base_offset + len(line[:start].encode("utf-8")),
                )
            if not isinstance(value, str) or len(value.encode("utf-8")) > 4096:
                _fail(
                    "OPLAG-E0003",
                    "string literal exceeds the 4096-byte limit",
                    line_number,
                    len(line[:start].encode("utf-8")) + 1,
                    base_offset + len(line[:start].encode("utf-8")),
                )
            kind = "string"
        else:
            while index < len(line) and line[index] not in " \t#":
                index += 1
            raw = line[start:index]
            if raw == "true":
                value, kind = True, "boolean"
            elif raw == "false":
                value, kind = False, "boolean"
            elif raw.isascii() and raw.isdecimal():
                value, kind = int(raw), "integer"
            elif _ID_RE.fullmatch(raw):
                value, kind = raw, "identifier"
            else:
                _fail(
                    "OPLAG-E0004",
                    f"unsupported token {raw!r}; use ASCII identifiers and quoted strings",
                    line_number,
                    len(line[:start].encode("utf-8")) + 1,
                    base_offset + len(line[:start].encode("utf-8")),
                )

        start_byte = base_offset + len(line[:start].encode("utf-8"))
        end_byte = base_offset + len(line[:index].encode("utf-8"))
        tokens.append(
            Token(
                kind=kind,
                value=value,
                line=line_number,
                column=len(line[:start].encode("utf-8")) + 1,
                start=start_byte,
                end=end_byte,
            )
        )
    return tokens


def _expect_count(tokens: list[Token], accepted: set[int], statement: str) -> None:
    if len(tokens) in accepted:
        return
    token = tokens[-1] if tokens else Token("identifier", statement, 1, 1, 0, 0)
    expected = " or ".join(str(value) for value in sorted(accepted))
    _fail(
        "OPLAG-E0005",
        f"{statement} expects {expected} tokens, got {len(tokens)}",
        token.line,
        token.column,
        token.start,
    )


def _keyword(tokens: list[Token], index: int, expected: str) -> None:
    if index >= len(tokens) or tokens[index].kind != "identifier" or tokens[index].value != expected:
        token = tokens[min(index, len(tokens) - 1)]
        _fail(
            "OPLAG-E0006",
            f"expected keyword {expected!r}",
            token.line,
            token.column,
            token.start,
        )


def _value(
    tokens: list[Token],
    index: int,
    kind: str,
    description: str,
) -> str | int | bool:
    if index >= len(tokens) or tokens[index].kind != kind:
        token = tokens[min(index, len(tokens) - 1)]
        _fail(
            "OPLAG-E0007",
            f"expected {description}",
            token.line,
            token.column,
            token.start,
        )
    return tokens[index].value


def _validate_id(value: str, token: Token) -> str:
    if not _ID_RE.fullmatch(value):
        _fail("OPLAG-E0010", f"invalid identifier {value!r}", token.line, token.column, token.start)
    return value


def _safe_relative_path(value: str, token: Token, label: str) -> str:
    parts = value.split("/")
    if (
        not value
        or len(value) > MAX_PATH_LENGTH
        or value.startswith("/")
        or "\\" in value
        or ":" in value
        or any(part in {"", ".", ".."} for part in parts)
        or any(
            not _PATH_COMPONENT_RE.fullmatch(part)
            or part.endswith(".")
            or _WINDOWS_RESERVED_COMPONENT_RE.fullmatch(part)
            for part in parts
        )
    ):
        _fail(
            "OPLAG-E0011",
            f"{label} must be a canonical, relative, slash-separated path without traversal",
            token.line,
            token.column,
            token.start,
        )
    return value



def _resolve_dependencies(
    resources: list[dict[str, Any]],
    declarations: list[tuple[str, str, Token]],
) -> list[str]:
    """Resolve a deterministic prerequisite-first order without executing resources."""
    by_id = {resource["id"]: resource for resource in resources}
    dependents: dict[str, list[str]] = {resource_id: [] for resource_id in by_id}
    pending: dict[str, int] = {resource_id: 0 for resource_id in by_id}
    seen: set[tuple[str, str]] = set()

    for resource_id, dependency_id, token in declarations:
        if resource_id not in by_id:
            _fail("OPLAG-E0035", f"dependency source {resource_id!r} is not declared",
                  token.line, token.column, token.start)
        if dependency_id not in by_id:
            _fail("OPLAG-E0036", f"dependency target {dependency_id!r} is not declared",
                  token.line, token.column, token.start)
        if resource_id == dependency_id:
            _fail("OPLAG-E0037", "a resource cannot depend on itself",
                  token.line, token.column, token.start)
        edge = (resource_id, dependency_id)
        if edge in seen:
            _fail("OPLAG-E0038", f"duplicate dependency {resource_id!r} -> {dependency_id!r}",
                  token.line, token.column, token.start)
        seen.add(edge)
        by_id[resource_id].setdefault("dependencies", []).append(dependency_id)
        dependents[dependency_id].append(resource_id)
        pending[resource_id] += 1

    for resource in resources:
        if "dependencies" in resource:
            resource["dependencies"].sort()

    ready = sorted(resource_id for resource_id, count in pending.items() if count == 0)
    order: list[str] = []
    while ready:
        current = ready.pop(0)
        order.append(current)
        for dependent in sorted(dependents[current]):
            pending[dependent] -= 1
            if pending[dependent] == 0:
                ready.append(dependent)
                ready.sort()

    if len(order) != len(resources):
        cycle_nodes = sorted(resource_id for resource_id, count in pending.items() if count > 0)
        token = next((item[2] for item in declarations
                      if item[0] in cycle_nodes and item[1] in cycle_nodes),
                     Token("identifier", "depends", 1, 1, 0, 0))
        _fail("OPLAG-E0039", f"resource dependency cycle: {', '.join(cycle_nodes)}",
              token.line, token.column, token.start)
    return order


def parse_source(source: str) -> dict[str, Any]:
    """Parse the supported line-oriented OPLAG v1 declaration subset."""
    if not isinstance(source, str):
        raise TypeError("source must be text")
    encoded = source.encode("utf-8")
    if len(encoded) > MAX_SOURCE_BYTES:
        _fail("OPLAG-E0001", "source exceeds the 1 MiB limit", 1, 1, 0)
    if source.startswith("\ufeff"):
        _fail("OPLAG-E0001", "UTF-8 BOM is not part of the canonical source format", 1, 1, 0)

    header_seen = False
    language_version = 0
    project: dict[str, str] | None = None
    resources: list[dict[str, Any]] = []
    surfaces: list[dict[str, Any]] = []
    surface_ids: set[str] = set()
    surface_paths: set[str] = set()
    requirements: list[str] = []
    policies: dict[str, bool | int] = {}
    resource_ids: set[str] = set()
    resource_paths: set[str] = set()
    dependency_declarations: list[tuple[str, str, Token]] = []
    first_statement_seen = False
    byte_offset = 0

    for line_number, raw_line in enumerate(source.splitlines(keepends=True), start=1):
        line = raw_line.rstrip("\r\n")
        tokens = _tokenize_line(line, line_number, byte_offset)
        byte_offset += len(raw_line.encode("utf-8"))
        if not tokens:
            continue

        command_token = tokens[0]
        if command_token.kind != "identifier":
            _fail("OPLAG-E0004", "declaration names must be ASCII identifiers", command_token.line, command_token.column, command_token.start)
        if not first_statement_seen:
            first_statement_seen = True
            if command_token.value != "oplag":
                _fail(
                    "OPLAG-E0008",
                    "the first declaration must be an OPLAG language-version header",
                    command_token.line,
                    command_token.column,
                    command_token.start,
                )

        command = command_token.value
        if command == "oplag":
            _expect_count(tokens, {2}, "oplag")
            if header_seen:
                _fail("OPLAG-E0009", "duplicate language header", command_token.line, command_token.column, command_token.start)
            version = _value(tokens, 1, "integer", "language version")
            if version not in {1, 2}:
                _fail("OPLAG-E0009", "only OPLAG language versions 1 and 2 are supported", tokens[1].line, tokens[1].column, tokens[1].start)
            language_version = int(version)
            header_seen = True
            continue

        if not header_seen:
            _fail("OPLAG-E0008", "language header must precede declarations", command_token.line, command_token.column, command_token.start)

        if command in _CLOUD_DECLARATIONS:
            if language_version != 2:
                _fail(
                    "OPLAG-E0050",
                    "cloud declarations require the 'oplag 2' language header",
                    command_token.line,
                    command_token.column,
                    command_token.start,
                )
            continue

        if command == "project":
            _expect_count(tokens, {6}, "project")
            if project is not None:
                _fail("OPLAG-E0012", "exactly one project declaration is allowed", command_token.line, command_token.column, command_token.start)
            project_id = _validate_id(str(_value(tokens, 1, "identifier", "project identifier")), tokens[1])
            _keyword(tokens, 2, "version")
            version = str(_value(tokens, 3, "string", "quoted project version"))
            _keyword(tokens, 4, "target")
            target = str(_value(tokens, 5, "string", "quoted target triple"))
            if not version or len(version) > 64 or any(char.isspace() for char in version):
                _fail("OPLAG-E0013", "project version must be non-empty and whitespace-free", tokens[3].line, tokens[3].column, tokens[3].start)
            if not _TARGET_RE.fullmatch(target):
                _fail("OPLAG-E0014", "target must be a bounded ASCII target triple", tokens[5].line, tokens[5].column, tokens[5].start)
            project = {"id": project_id, "version": version, "target": target}
            continue

        if command == "surface":
            _expect_count(tokens, {12}, "surface")
            surface_id = _validate_id(
                str(_value(tokens, 1, "identifier", "surface identifier")),
                tokens[1],
            )
            _keyword(tokens, 2, "source")
            source_path = _safe_relative_path(
                str(_value(tokens, 3, "string", "quoted frontend source path")),
                tokens[3],
                "frontend source path",
            )
            _keyword(tokens, 4, "language")
            source_language = str(_value(tokens, 5, "identifier", "frontend source language"))
            if source_language not in _ALLOWED_SURFACE_LANGUAGES:
                _fail("OPLAG-E0044", f"unsupported frontend source language {source_language!r}", tokens[5].line, tokens[5].column, tokens[5].start)
            _keyword(tokens, 6, "renderer")
            renderer = str(_value(tokens, 7, "identifier", "frontend renderer"))
            if renderer not in _ALLOWED_SURFACE_RENDERERS:
                _fail("OPLAG-E0045", f"unsupported frontend renderer {renderer!r}", tokens[7].line, tokens[7].column, tokens[7].start)
            _keyword(tokens, 8, "owner")
            owner = str(_value(tokens, 9, "identifier", "internal language owner"))
            if owner not in _ALLOWED_SURFACE_OWNERS:
                _fail("OPLAG-E0046", f"unsupported frontend owner {owner!r}", tokens[9].line, tokens[9].column, tokens[9].start)
            _keyword(tokens, 10, "status")
            status = str(_value(tokens, 11, "identifier", "frontend migration status"))
            if status not in _ALLOWED_SURFACE_STATUSES:
                _fail("OPLAG-E0047", f"unsupported frontend migration status {status!r}", tokens[11].line, tokens[11].column, tokens[11].start)
            if status == "internal" and (
                source_language not in {"reaper", "pytyliki"}
                or renderer not in {"reaper_ui_ir", "pytyliki_native"}
            ):
                _fail("OPLAG-E0050", "an internal surface must use Reaper or Pytyliki source and an internal renderer", tokens[5].line, tokens[5].column, tokens[5].start)
            if surface_id in surface_ids:
                _fail("OPLAG-E0048", f"duplicate frontend surface identifier {surface_id!r}", tokens[1].line, tokens[1].column, tokens[1].start)
            folded_source = source_path.casefold()
            if folded_source in surface_paths:
                _fail("OPLAG-E0049", f"duplicate frontend source path {source_path!r}", tokens[3].line, tokens[3].column, tokens[3].start)
            surface_ids.add(surface_id)
            surface_paths.add(folded_source)
            surfaces.append({
                "id": surface_id,
                "source": source_path,
                "language": source_language,
                "renderer": renderer,
                "owner": owner,
                "status": status,
                "_source": {"line": command_token.line, "column": command_token.column, "byte_offset": command_token.start},
            })
            continue

        if command in {"config", "driver", "library"}:
            if command == "config":
                _expect_count(tokens, {6, 8}, "config")
                resource_id = _validate_id(str(_value(tokens, 1, "identifier", "resource identifier")), tokens[1])
                _keyword(tokens, 2, "path")
                path = _safe_relative_path(str(_value(tokens, 3, "string", "quoted resource path")), tokens[3], "resource path")
                _keyword(tokens, 4, "format")
                file_format = str(_value(tokens, 5, "identifier", "configuration format"))
                if file_format not in _ALLOWED_CONFIG_FORMATS:
                    _fail("OPLAG-E0015", f"unsupported configuration format {file_format!r}", tokens[5].line, tokens[5].column, tokens[5].start)
                extension_map = {"json": {".json"}, "toml": {".toml"}, "yaml": {".yaml", ".yml"}, "ini": {".ini", ".cfg"}}
                if Path(path).suffix.lower() not in extension_map[file_format]:
                    _fail("OPLAG-E0016", f"path extension does not match {file_format!r}", tokens[3].line, tokens[3].column, tokens[3].start)
                resource: dict[str, Any] = {"id": resource_id, "kind": "config", "path": path, "format": file_format}
                if len(tokens) == 8:
                    _keyword(tokens, 6, "schema")
                    schema_path = _safe_relative_path(str(_value(tokens, 7, "string", "quoted schema path")), tokens[7], "schema path")
                    if Path(schema_path).suffix.lower() != ".json":
                        _fail("OPLAG-E0017", "configuration schema path must end in .json", tokens[7].line, tokens[7].column, tokens[7].start)
                    resource["schema"] = schema_path
            elif command == "driver":
                _expect_count(tokens, {6, 8}, "driver")
                resource_id = _validate_id(str(_value(tokens, 1, "identifier", "resource identifier")), tokens[1])
                _keyword(tokens, 2, "path")
                path = _safe_relative_path(str(_value(tokens, 3, "string", "quoted driver path")), tokens[3], "driver path")
                _keyword(tokens, 4, "architecture")
                architecture = str(_value(tokens, 5, "identifier", "driver architecture"))
                if architecture not in _ALLOWED_ARCHITECTURES:
                    _fail("OPLAG-E0018", f"unsupported architecture {architecture!r}", tokens[5].line, tokens[5].column, tokens[5].start)
                if Path(path).suffix.lower() not in {".inf", ".sys", ".cat", ".udrv"}:
                    _fail("OPLAG-E0019", "driver path must end in .inf, .sys, .cat or .udrv", tokens[3].line, tokens[3].column, tokens[3].start)
                resource = {"id": resource_id, "kind": "driver", "path": path, "architecture": architecture}
                if len(tokens) == 8:
                    _keyword(tokens, 6, "hardware_id")
                    hardware_id = str(_value(tokens, 7, "string", "quoted hardware identifier"))
                    if not hardware_id or len(hardware_id) > 256 or any(ord(char) < 32 for char in hardware_id):
                        _fail("OPLAG-E0020", "hardware_id must be 1-256 printable characters", tokens[7].line, tokens[7].column, tokens[7].start)
                    resource["hardware_id"] = hardware_id
            else:
                _expect_count(tokens, {8, 10}, "library")
                resource_id = _validate_id(str(_value(tokens, 1, "identifier", "resource identifier")), tokens[1])
                _keyword(tokens, 2, "path")
                path = _safe_relative_path(str(_value(tokens, 3, "string", "quoted native library path")), tokens[3], "library path")
                _keyword(tokens, 4, "architecture")
                architecture = str(_value(tokens, 5, "identifier", "library architecture"))
                _keyword(tokens, 6, "abi")
                abi = str(_value(tokens, 7, "identifier", "native ABI"))
                if architecture not in _ALLOWED_ARCHITECTURES:
                    _fail("OPLAG-E0018", f"unsupported architecture {architecture!r}", tokens[5].line, tokens[5].column, tokens[5].start)
                if abi not in _ALLOWED_LIBRARY_ABIS:
                    _fail("OPLAG-E0021", f"unsupported ABI {abi!r}", tokens[7].line, tokens[7].column, tokens[7].start)
                if Path(path).suffix.lower() not in {".dll", ".so", ".dylib"}:
                    _fail("OPLAG-E0022", "library path must end in .dll, .so or .dylib", tokens[3].line, tokens[3].column, tokens[3].start)
                if abi == "stdcall" and architecture != "x86":
                    _fail("OPLAG-E0023", "stdcall is accepted only for x86 libraries", tokens[7].line, tokens[7].column, tokens[7].start)
                if abi == "win64" and architecture != "x64":
                    _fail("OPLAG-E0023", "win64 ABI requires x64 architecture", tokens[7].line, tokens[7].column, tokens[7].start)
                resource = {"id": resource_id, "kind": "library", "path": path, "architecture": architecture, "abi": abi}
                if len(tokens) == 10:
                    _keyword(tokens, 8, "version")
                    version = _value(tokens, 9, "integer", "positive ABI version")
                    if not isinstance(version, int) or version < 1 or version > 65535:
                        _fail("OPLAG-E0024", "ABI version must be between 1 and 65535", tokens[9].line, tokens[9].column, tokens[9].start)
                    resource["version"] = version

            if resource_id in resource_ids:
                _fail("OPLAG-E0025", f"duplicate resource identifier {resource_id!r}", tokens[1].line, tokens[1].column, tokens[1].start)
            folded_path = path.casefold()
            if folded_path in resource_paths:
                _fail("OPLAG-E0026", f"duplicate resource path {path!r}", tokens[3].line, tokens[3].column, tokens[3].start)
            resource_ids.add(resource_id)
            resource_paths.add(folded_path)
            if "schema" in resource and resource["schema"].casefold() in resource_paths:
                _fail("OPLAG-E0026", f"duplicate resource path {resource['schema']!r}", tokens[7].line, tokens[7].column, tokens[7].start)
            if "schema" in resource:
                resource_paths.add(resource["schema"].casefold())
            resource["_source"] = {"line": command_token.line, "column": command_token.column, "byte_offset": command_token.start}
            resources.append(resource)
            continue

        if command == "depends":
            _expect_count(tokens, {4}, "depends")
            resource_id = _validate_id(
                str(_value(tokens, 1, "identifier", "resource identifier")), tokens[1]
            )
            _keyword(tokens, 2, "on")
            dependency_id = _validate_id(
                str(_value(tokens, 3, "identifier", "dependency resource identifier")), tokens[3]
            )
            dependency_declarations.append((resource_id, dependency_id, tokens[1]))
            continue

        if command == "require":
            _expect_count(tokens, {2}, "require")
            resource_id = _validate_id(str(_value(tokens, 1, "identifier", "required resource identifier")), tokens[1])
            requirements.append(resource_id)
            continue

        if command == "policy":
            _expect_count(tokens, {3}, "policy")
            policy_name = _validate_id(str(_value(tokens, 1, "identifier", "policy name")), tokens[1])
            policy_defaults = (
                _POLICY_DEFAULTS
                if language_version == 1
                else {**_POLICY_DEFAULTS, **_CLOUD_POLICY_DEFAULTS}
            )
            if policy_name not in policy_defaults:
                _fail("OPLAG-E0027", f"unknown policy {policy_name!r}", tokens[1].line, tokens[1].column, tokens[1].start)
            if policy_name in policies:
                _fail("OPLAG-E0028", f"duplicate policy {policy_name!r}", tokens[1].line, tokens[1].column, tokens[1].start)
            if tokens[2].kind not in {"boolean", "integer"}:
                _fail("OPLAG-E0029", "policy values must be boolean or integer literals", tokens[2].line, tokens[2].column, tokens[2].start)
            value = tokens[2].value
            expected = policy_defaults[policy_name]
            if isinstance(expected, bool):
                if type(value) is not bool:
                    _fail("OPLAG-E0029", f"policy {policy_name!r} requires a boolean", tokens[2].line, tokens[2].column, tokens[2].start)
                if value != expected:
                    _fail("OPLAG-E0030", f"policy {policy_name!r} is fixed to {str(expected).lower()} in OPLAG {language_version}", tokens[2].line, tokens[2].column, tokens[2].start)
            else:
                if type(value) is not int or value < 1 or value > MAX_FILE_BYTES:
                    _fail("OPLAG-E0031", f"policy {policy_name!r} must be 1..{MAX_FILE_BYTES}", tokens[2].line, tokens[2].column, tokens[2].start)
            policies[policy_name] = value
            continue

        _fail("OPLAG-E0032", f"unknown declaration {command!r}", command_token.line, command_token.column, command_token.start)

    if not header_seen:
        _fail("OPLAG-E0008", "missing required OPLAG language-version header", 1, 1, 0)
    if project is None:
        _fail("OPLAG-E0012", "exactly one project declaration is required", 1, 1, 0)
    if len(requirements) != len(set(requirements)):
        repeated = next(item for index, item in enumerate(requirements) if item in requirements[:index])
        _fail("OPLAG-E0033", f"duplicate requirement {repeated!r}", 1, 1, 0)
    missing = sorted(set(requirements) - resource_ids)
    if missing:
        _fail("OPLAG-E0034", f"require references undeclared resource(s): {', '.join(missing)}", 1, 1, 0)

    policy_defaults = (
        _POLICY_DEFAULTS
        if language_version == 1
        else {**_POLICY_DEFAULTS, **_CLOUD_POLICY_DEFAULTS}
    )
    policy = dict(policy_defaults)
    policy.update(policies)
    dependency_order = _resolve_dependencies(resources, dependency_declarations)
    resources.sort(key=lambda item: item["id"])
    result = {
        "language_version": language_version,
        "project": project,
        "resources": resources,
        "surfaces": sorted(surfaces, key=lambda item: item["id"]),
        "requirements": sorted(requirements),
        "dependency_order": dependency_order,
        "policy": policy,
    }
    if language_version == 2:
        from .cloud import parse_cloud_source

        result["cloud"] = parse_cloud_source(source, resource_ids)
    return result


def parse_source(source: str) -> dict[str, Any]:
    """Parse OPLAG source while preserving the public v1 return shape."""
    program = _parse_source_versioned(source)
    return {key: value for key, value in program.items() if key != "language_version"}


def validate_references(program: dict[str, Any], root: str | os.PathLike[str]) -> None:
    """Check declared resource files without opening or executing their contents."""
    root_path = Path(root).resolve(strict=True)
    declarations: list[tuple[dict[str, Any], list[str]]] = []
    for resource in program["resources"]:
        paths = [resource["path"]]
        if "schema" in resource:
            paths.append(resource["schema"])
        declarations.append((resource, paths))
    for surface in program.get("surfaces", []):
        declarations.append((surface, [surface["source"]]))

    for declaration, paths in declarations:
        for relative in paths:
            current = root_path
            for part in relative.split("/"):
                current = current / part
                if current.is_symlink():
                    source = declaration["_source"]
                    _fail("OPLAG-E0040", f"symbolic links are not accepted for declared path {relative!r}", source["line"], source["column"], source["byte_offset"])
            try:
                resolved = current.resolve(strict=True)
            except FileNotFoundError:
                source = declaration["_source"]
                _fail("OPLAG-E0041", f"declared file does not exist: {relative!r}", source["line"], source["column"], source["byte_offset"])
            if root_path not in resolved.parents or not resolved.is_file():
                source = declaration["_source"]
                _fail("OPLAG-E0042", f"declared path is not a regular file inside the project root: {relative!r}", source["line"], source["column"], source["byte_offset"])


def build_manifest(source: str) -> dict[str, Any]:
    """Compile source into a deterministic, data-only OPLAG manifest."""
    program = _parse_source_versioned(source)
    clean_resources = [
        {key: value for key, value in resource.items() if not key.startswith("_")}
        for resource in program["resources"]
    ]
    clean_surfaces = [
        {key: value for key, value in surface.items() if not key.startswith("_")}
        for surface in program.get("surfaces", [])
    ]
    return {
        "schema": "oplag.manifest.v2",
        "language": {
            "id": "oplag",
            "version": "2.0.0",
            "source_sha256": hashlib.sha256(source.encode("utf-8")).hexdigest(),
            "extensions": ["oplag.cloud.v2"],
        },
        "project": program["project"],
        "resources": clean_resources,
        "surfaces": clean_surfaces,
        "requirements": program["requirements"],
        "dependency_order": program["dependency_order"],
        "policy": program["policy"],
        "execution": {
            "mode": "static_cloud_plan_only",
            "driver_install_attempted": False,
            "native_library_loaded": False,
            "payload_executed": False,
            "network_accessed": False,
            "cloud_api_calls": False,
            "cloud_resources_provisioned": False,
            "remote_workload_executed": False,
            "secrets_resolved": False,
        },
    }


def manifest_json(source: str) -> str:
    return json.dumps(
        build_manifest(source),
        ensure_ascii=False,
        sort_keys=True,
        indent=2,
        allow_nan=False,
    ) + "\n"


def _read_source(path: Path) -> str:
    if path.is_symlink() or not path.is_file():
        raise OSError("source must be a regular, non-symlink file")
    raw = path.read_bytes()
    if len(raw) > MAX_SOURCE_BYTES:
        raise OSError("source exceeds the 1 MiB limit")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError as error:
        raise OSError(f"source is not valid UTF-8: {error}") from error


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="oplag", description="Static OPLAG v1/v2 manifest compiler")
    commands = parser.add_subparsers(dest="command", required=True)

    check = commands.add_parser("check", help="parse and validate an OPLAG source file")
    check.add_argument("source", type=Path)
    check.add_argument("--root", type=Path, help="also verify declared files below this root")
    check.add_argument("--json", action="store_true", help="print the compiled manifest as JSON")

    build = commands.add_parser("build", help="emit a deterministic JSON manifest")
    build.add_argument("source", type=Path)
    build.add_argument("-o", "--output", type=Path, default=Path("-"))
    build.add_argument("--root", type=Path, help="also verify declared files below this root")

    args = parser.parse_args(argv)
    try:
        source = _read_source(args.source)
        program = parse_source(source)
        if args.root is not None:
            validate_references(program, args.root)
        result = build_manifest(source)
        if args.command == "check":
            if args.json:
                sys.stdout.write(json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2) + "\n")
            else:
                print(f"OPLAG-CHECK: PASS ({len(result['resources'])} resources, {len(result['requirements'])} requirements)")
            return 0

        output = args.output
        rendered = json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n"
        if str(output) == "-":
            sys.stdout.write(rendered)
        else:
            output.parent.mkdir(parents=True, exist_ok=True)
            temporary = output.with_name(output.name + ".tmp")
            temporary.write_text(rendered, encoding="utf-8", newline="\n")
            os.replace(temporary, output)
            print(f"OPLAG-BUILD: {output}")
        return 0
    except OplagError as error:
        print(str(error), file=sys.stderr)
        return 2
    except OSError as error:
        print(f"OPLAG-E0043: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
