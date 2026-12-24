"""Bounded, read-only OPL runtime and existing-inspector adapters."""
from __future__ import annotations

import configparser
import hashlib
import json
import os
import re
import stat
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

from .compiler import compile_program
from .diagnostics import OplDiagnostic
from .ir import IRExpression, InspectInstruction, ProgramIR, RequireInstruction
from .lexer import MAX_SOURCE_CHARS
from .parser import parse

MAX_TOTAL_INSPECTED_BYTES = 2 * 1024 * 1024 * 1024
MAX_CONFIG_BYTES = 1024 * 1024
READ_CHUNK_BYTES = 1024 * 1024
_WINDOWS_DRIVE = re.compile(r"^[A-Za-z]:")


def read_source_file(source_path: str | Path) -> tuple[Path, str]:
    """Read a bounded, regular UTF-8 OPL source file without following a symlink."""
    path = Path(source_path).expanduser()
    try:
        if path.is_symlink() or not path.is_file():
            raise OplDiagnostic("OPL-E301", "program source must be a regular, non-symlink file")
        flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
        descriptor = os.open(path, flags)
        with os.fdopen(descriptor, "rb") as stream:
            metadata = os.fstat(stream.fileno())
            if not stat.S_ISREG(metadata.st_mode):
                raise OplDiagnostic("OPL-E301", "program source must be a regular file")
            if metadata.st_size > MAX_SOURCE_CHARS:
                raise OplDiagnostic("OPL-E301", f"program source exceeds {MAX_SOURCE_CHARS} bytes")
            raw = stream.read(MAX_SOURCE_CHARS + 1)
        if len(raw) > MAX_SOURCE_CHARS:
            raise OplDiagnostic("OPL-E301", f"program source exceeds {MAX_SOURCE_CHARS} bytes")
        source = raw.decode("utf-8")
        return path.resolve(strict=True), source
    except OplDiagnostic:
        raise
    except (OSError, UnicodeError) as error:
        raise OplDiagnostic("OPL-E301", f"cannot read UTF-8 program source: {type(error).__name__}") from error


def resolve_workspace_root(program: ProgramIR, source_path: Path) -> Path:
    """Resolve a relative workspace root beneath the directory containing the source."""
    raw = program.workspace.root
    parsed = PurePosixPath(raw)
    if not raw or "\x00" in raw or "\\" in raw or parsed.is_absolute() or _WINDOWS_DRIVE.match(raw):
        raise OplDiagnostic("OPL-E302", "workspace root must be a relative POSIX path")
    if any(part in {"..", ""} for part in parsed.parts):
        raise OplDiagnostic("OPL-E302", "workspace root cannot contain parent traversal")
    base = source_path.resolve(strict=True).parent
    candidate = base.joinpath(*[part for part in parsed.parts if part != "."])
    current = base
    for part in parsed.parts:
        if part == ".":
            continue
        current = current / part
        if current.is_symlink():
            raise OplDiagnostic("OPL-E303", "workspace root cannot contain symbolic links")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise OplDiagnostic("OPL-E304", "workspace root does not exist") from error
    if not resolved.is_dir():
        raise OplDiagnostic("OPL-E304", "workspace root must be a directory")
    try:
        resolved.relative_to(base)
    except ValueError as error:
        raise OplDiagnostic("OPL-E303", "workspace root escapes the program directory") from error
    return resolved


def resolve_artifact_path(root: Path, value: str, kind: str) -> Path:
    """Resolve a POSIX artifact path without following any symbolic-link component."""
    parsed = PurePosixPath(value)
    if (
        not value
        or "\x00" in value
        or "\\" in value
        or parsed.is_absolute()
        or _WINDOWS_DRIVE.match(value)
        or any(part in {"", ".", ".."} for part in parsed.parts)
    ):
        raise OplDiagnostic("OPL-E305", "unsafe artifact path")
    candidate = root
    try:
        for part in parsed.parts:
            candidate = candidate / part
            metadata = candidate.lstat()
            if stat.S_ISLNK(metadata.st_mode):
                raise OplDiagnostic("OPL-E306", "symbolic links are not allowed in artifact paths")
        resolved = candidate.resolve(strict=True)
        resolved.relative_to(root)
        metadata = resolved.stat()
    except OplDiagnostic:
        raise
    except (OSError, ValueError) as error:
        raise OplDiagnostic("OPL-E307", "artifact path is missing or escapes the workspace") from error

    is_regular = stat.S_ISREG(metadata.st_mode)
    is_directory = stat.S_ISDIR(metadata.st_mode)
    if not is_regular and not (kind == "udrv" and is_directory):
        raise OplDiagnostic("OPL-E308", "artifact must be a regular file (UDRV may be a directory package)")
    return resolved


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while chunk := stream.read(READ_CHUNK_BYTES):
            digest.update(chunk)
    return digest.hexdigest()


def _unique_json_object(pairs: list[tuple[str, object]]) -> dict[str, object]:
    result: dict[str, object] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_json_constant(value: str) -> None:
    raise ValueError(f"non-finite JSON number is not allowed: {value}")


def _json_shape(value: object) -> tuple[list[str], int, int, dict[str, object]]:
    if not isinstance(value, dict):
        raise OplDiagnostic("OPL-E241", "JSON configuration root must be an object")
    keys: set[str] = set()
    scalar_values: dict[str, object] = {}
    stack: list[tuple[object, str, int, bool]] = [(value, "", 0, True)]
    value_count = 0
    section_count = 0
    visited = 0
    while stack:
        current, prefix, depth, scalar_accessible = stack.pop()
        visited += 1
        if visited > 100_000 or depth > 128:
            raise OplDiagnostic("OPL-E242", "configuration structure exceeds its node or nesting limit")
        if isinstance(current, dict):
            for key, child in current.items():
                name = str(key)
                if not name or "." in name or "\\" in name:
                    raise OplDiagnostic("OPL-E249", "JSON object keys used by OPL cannot be empty or contain dot/backslash separators")
                full_name = f"{prefix}.{name}" if prefix else name
                keys.add(full_name)
                if isinstance(child, dict):
                    section_count += 1
                child_is_scalar = scalar_accessible and not isinstance(child, list)
                stack.append((child, full_name, depth + 1, child_is_scalar))
        elif isinstance(current, list):
            stack.extend((child, prefix, depth + 1, False) for child in current)
        else:
            value_count += 1
            if prefix and scalar_accessible:
                scalar_values[prefix] = current
    return sorted(keys), section_count, value_count, scalar_values


def _inspect_config(path: Path) -> dict[str, Any]:
    size = path.stat().st_size
    if size > MAX_CONFIG_BYTES:
        raise OplDiagnostic("OPL-E243", "configuration file exceeds the 1 MiB limit")
    with path.open("rb") as stream:
        raw = stream.read(MAX_CONFIG_BYTES + 1)
    if len(raw) > MAX_CONFIG_BYTES:
        raise OplDiagnostic("OPL-E243", "configuration file exceeds the 1 MiB limit")
    try:
        source = raw.decode("utf-8-sig")
    except UnicodeDecodeError as error:
        raise OplDiagnostic("OPL-E244", "configuration file must be valid UTF-8") from error

    suffix = path.suffix.casefold()
    if suffix == ".json":
        try:
            value = json.loads(
                source,
                object_pairs_hook=_unique_json_object,
                parse_constant=_reject_json_constant,
            )
        except (json.JSONDecodeError, ValueError, RecursionError) as error:
            detail = str(error)
            code = "OPL-E245" if "duplicate JSON key" in detail else "OPL-E246"
            raise OplDiagnostic(code, f"invalid JSON configuration: {detail[:180]}") from error
        keys, sections, values, config_values = _json_shape(value)
        config_format = "json"
    elif suffix == ".ini":
        parser = configparser.ConfigParser(interpolation=None, strict=True)
        parser.optionxform = str
        try:
            parser.read_string(source)
        except configparser.Error as error:
            raise OplDiagnostic("OPL-E247", "invalid INI configuration") from error
        sections = parser.sections()
        # ConfigParser's section map contains explicit keys only; items(section) also includes inherited defaults.
        keys = sorted(
            [f"DEFAULT.{key}" for key in parser.defaults()]
            + [
                f"{section}.{key}"
                for section in sections
                for key in parser._sections[section]
            ]
        )
        values = len(keys)
        config_values = {
            f"DEFAULT.{key}": value for key, value in parser.defaults().items()
        }
        for section in sections:
            for key in parser._sections[section]:
                config_values[f"{section}.{key}"] = parser.get(section, key, raw=True)
        config_format = "ini"
    else:
        raise OplDiagnostic("OPL-E248", "configuration kind supports only .json and .ini in OPL v1")

    return {
        "format": config_format,
        "keys": keys,
        "section_count": len(sections) if isinstance(sections, list) else sections,
        "value_count": values,
        "_config_values": config_values,
        "size_bytes": size,
        "sha256": hashlib.sha256(raw).hexdigest(),
    }


def _inspect_binary(kind: str, path: Path) -> dict[str, Any]:
    expected = {"dll": {".dll"}, "driver": {".sys"}, "pe": {".dll", ".sys", ".exe"}}[kind]
    if path.suffix.casefold() not in expected:
        raise OplDiagnostic("OPL-E221", f"{kind} inspection requires one of: {', '.join(sorted(expected))}")
    try:
        from tools.pe_driver_probe import inspect_pe

        result = inspect_pe(path)
    except Exception as error:
        if isinstance(error, OplDiagnostic):
            raise
        raise OplDiagnostic("OPL-E222", f"cannot inspect {kind} PE metadata: {type(error).__name__}") from error
    try:
        from tools.pe_symbols import inspect_pe_symbols

        symbols = inspect_pe_symbols(path)
    except Exception as error:
        raise OplDiagnostic("OPL-E227", f"cannot inspect PE import/export tables: {type(error).__name__}") from error
    if kind == "dll" and not result.get("is_dll", False):
        raise OplDiagnostic("OPL-E223", "file has a .dll extension but is not marked as a PE DLL")
    machine = str(result.get("machine") or "unknown")
    return {
        "machine": machine,
        "architecture": machine,
        "subsystem": str(result.get("subsystem") or "unknown"),
        "pe_format": str(result.get("pe_format") or "unknown"),
        "section_count": int(result.get("section_count") or 0),
        "is_dll": bool(result.get("is_dll")),
        "is_executable_image": bool(result.get("is_executable_image")),
        "driver_candidate": bool(result.get("driver_candidate")),
        "warnings": list(result.get("warnings") or []),
        "import_libraries": list(symbols.get("import_libraries") or []),
        "imports": list(symbols.get("imports") or []),
        "exports": list(symbols.get("exports") or []),
        "authenticode_status": "not_checked",
        "size_bytes": int(result.get("size_bytes") or path.stat().st_size),
        "sha256": str(result.get("sha256") or _sha256_file(path)),
    }


def _inspect_inf(path: Path) -> dict[str, Any]:
    if path.suffix.casefold() != ".inf":
        raise OplDiagnostic("OPL-E224", "INF inspection requires a .inf file")
    try:
        from oplague.package_inspector import inspect_package

        result = inspect_package(path)
    except Exception as error:
        raise OplDiagnostic("OPL-E225", f"cannot inspect INF metadata: {type(error).__name__}") from error
    metadata = result.get("inf_metadata", {})
    compatibility = result.get("compatibility", {})
    if not isinstance(metadata, dict):
        metadata = {}
    if not isinstance(compatibility, dict):
        compatibility = {}
    return {
        "provider": str(metadata.get("provider") or ""),
        "class": str(metadata.get("class") or ""),
        "class_guid": str(metadata.get("classguid") or ""),
        "driver_version": str(metadata.get("driverver") or ""),
        "catalog_file": str(metadata.get("catalogfile") or ""),
        "hardware_ids": sorted(set(str(item) for item in compatibility.get("hardware_ids", []))),
        "architectures": sorted(set(str(item) for item in result.get("architecture_targets", []))),
        "target_verdict": str((result.get("target_analysis") or {}).get("verdict", "unknown")),
        "size_bytes": int(result.get("size_bytes") or path.stat().st_size),
        "sha256": str(result.get("sha256") or _sha256_file(path)),
    }


def _inspect_udrv(path: Path) -> dict[str, Any]:
    try:
        from dataclasses import asdict
        from tools.udrv_inspector import inspect_package

        result = asdict(inspect_package(path))
    except Exception as error:
        raise OplDiagnostic("OPL-E226", f"cannot inspect UDRV package: {type(error).__name__}") from error
    return {
        "package_id": str(result["package_id"]),
        "version": str(result["version"]),
        "files_verified": int(result["files_verified"]),
        "total_bytes": int(result["total_bytes"]),
        "container": str(result["container"]),
        "manifest_sha256": str(result["manifest_sha256"]),
        "size_bytes": int(result["total_bytes"]),
        "sha256": str(result["manifest_sha256"]),
    }


def _inspect_artifact(kind: str, path: Path) -> dict[str, Any]:
    if kind in {"pe", "driver", "dll"}:
        return _inspect_binary(kind, path)
    if kind == "inf":
        return _inspect_inf(path)
    if kind == "udrv":
        return _inspect_udrv(path)
    if kind == "config":
        return _inspect_config(path)
    raise OplDiagnostic("OPL-E220", f"unsupported artifact kind {kind!r}")


def _canonical_architecture(value: str) -> str:
    normalized = value.strip().casefold()
    # INF target decorations commonly include NT prefixes and optional OS-version suffixes.
    for prefix, architecture in (
        ("ntamd64", "amd64"),
        ("ntarm64", "arm64"),
        ("ntx86", "x86"),
        ("ntia64", "ia64"),
    ):
        if normalized == prefix or normalized.startswith(prefix + "."):
            return architecture
    aliases = {
        "x86_64": "amd64",
        "x64": "amd64",
        "amd64": "amd64",
        "aarch64": "arm64",
        "arm64": "arm64",
        "x86": "x86",
        "i386": "x86",
        "arm": "arm",
        "ia64": "ia64",
    }
    return aliases.get(normalized, normalized)


def _enforce_policy(program: ProgramIR, records: dict[str, dict[str, Any]], paths: dict[str, Path]) -> None:
    allowed = {_canonical_architecture(item) for item in program.policy.allowed_architectures}
    for alias, record in records.items():
        kind = str(record["kind"])
        if allowed and kind in {"pe", "driver", "dll", "inf"}:
            values = record.get("architectures") if kind == "inf" else [record.get("architecture", "")]
            normalized = {_canonical_architecture(str(value)) for value in values or [] if value}
            if not normalized.intersection(allowed):
                raise OplDiagnostic("OPL-E251", f"architecture policy does not match evidence for {alias!r}")
        if program.policy.require_signature and kind in {"pe", "driver", "dll"}:
            try:
                from tools.authenticode_inspector import inspect_signatures

                signature = inspect_signatures([paths[alias]])
            except NotImplementedError as error:
                raise OplDiagnostic("OPL-E252", "required Authenticode inspection is unavailable on this platform") from error
            except Exception as error:
                raise OplDiagnostic("OPL-E252", f"required Authenticode inspection failed: {type(error).__name__}") from error
            signature_results = signature.get("results", [])
            if not signature_results or not isinstance(signature_results[0], dict):
                raise OplDiagnostic("OPL-E252", "required Authenticode inspection returned no file result")
            status = str(signature_results[0].get("status") or "Unknown")
            record["authenticode_status"] = status
            if status != "Valid":
                raise OplDiagnostic("OPL-E253", f"required Authenticode status is not Valid for {alias!r}")


def _evaluate(expression: IRExpression, records: dict[str, dict[str, Any]]) -> object:
    if expression.op == "literal":
        return expression.value
    if expression.op == "field":
        try:
            return records[str(expression.alias)][str(expression.field)]
        except KeyError as error:
            raise OplDiagnostic("OPL-E261", "typed artifact field is unavailable at runtime", expression.span) from error
    if expression.op == "config_value":
        record = records.get(str(expression.alias), {})
        values = record.get("_config_values", {})
        key = str(expression.value)
        if key not in values:
            raise OplDiagnostic("OPL-E264", f"configuration key {key!r} is missing", expression.span)
        value = values[key]
        accessor = str(expression.field)
        config_format = record.get("format")
        if accessor == "string":
            valid = isinstance(value, str)
        elif accessor == "integer":
            valid = type(value) is int and -(1 << 63) <= value <= (1 << 63) - 1
            if not valid and config_format == "ini" and isinstance(value, str) and re.fullmatch(r"[+-]?(?:0|[1-9][0-9]*)", value):
                value = int(value)
                valid = -(1 << 63) <= value <= (1 << 63) - 1
        elif accessor == "boolean":
            valid = type(value) is bool
            if not valid and config_format == "ini" and isinstance(value, str) and value.casefold() in {"true", "false"}:
                value = value.casefold() == "true"
                valid = True
        else:
            valid = False
        if not valid:
            expected = {"string": "string", "integer": "integer", "boolean": "boolean"}.get(accessor, "known")
            raise OplDiagnostic("OPL-E265", f"configuration key {key!r} is not a {expected}", expression.span)
        return value
    if expression.op == "array":
        return [_evaluate(item, records) for item in expression.items]
    if expression.op == "unary":
        value = _evaluate(expression.left, records)  # type: ignore[arg-type]
        if expression.operator == "not":
            return not bool(value)
        raise OplDiagnostic("OPL-E262", "unknown unary operator", expression.span)
    if expression.op == "binary":
        operator = expression.operator
        left = _evaluate(expression.left, records)  # type: ignore[arg-type]
        if operator == "and":
            return bool(left) and bool(_evaluate(expression.right, records))  # type: ignore[arg-type]
        if operator == "or":
            return bool(left) or bool(_evaluate(expression.right, records))  # type: ignore[arg-type]
        right = _evaluate(expression.right, records)  # type: ignore[arg-type]
        if operator == "==":
            return left == right
        if operator == "!=":
            return left != right
        if operator == "<":
            return left < right
        if operator == "<=":
            return left <= right
        if operator == ">":
            return left > right
        if operator == ">=":
            return left >= right
        if operator == "in":
            return left in right
    raise OplDiagnostic("OPL-E262", "invalid typed IR expression", expression.span)


def execute(program: ProgramIR, source_path: Path) -> dict[str, object]:
    """Run a typed OPL program using only the fixed read-only inspector capabilities."""
    root = resolve_workspace_root(program, source_path)
    inspections = [item for item in program.instructions if isinstance(item, InspectInstruction)]
    requirements = [item for item in program.instructions if isinstance(item, RequireInstruction)]
    if len(inspections) > program.workspace.max_files:
        raise OplDiagnostic("OPL-E310", f"program exceeds max_files={program.workspace.max_files}")

    records: dict[str, dict[str, Any]] = {}
    paths: dict[str, Path] = {}
    bytes_inspected = 0
    artifacts = []
    for instruction in inspections:
        path = resolve_artifact_path(root, instruction.path, instruction.kind)
        metadata = path.stat()
        if stat.S_ISREG(metadata.st_mode):
            physical_size = metadata.st_size
            if physical_size > program.workspace.max_file_bytes:
                raise OplDiagnostic("OPL-E311", f"artifact {instruction.alias!r} exceeds max_file_bytes")
            bytes_inspected += physical_size
        if bytes_inspected > MAX_TOTAL_INSPECTED_BYTES:
            raise OplDiagnostic("OPL-E312", "program exceeds the 2 GiB aggregate inspection limit")

        details = _inspect_artifact(instruction.kind, path)
        if instruction.kind == "udrv":
            bytes_inspected += int(details.get("total_bytes", 0))
        if bytes_inspected > MAX_TOTAL_INSPECTED_BYTES:
            raise OplDiagnostic("OPL-E312", "program exceeds the 2 GiB aggregate inspection limit")

        relative = path.relative_to(root).as_posix()
        config_values = details.pop("_config_values", {})
        record: dict[str, Any] = {
            "alias": instruction.alias,
            "kind": instruction.kind,
            "path": relative,
            "size_bytes": int(details.pop("size_bytes", metadata.st_size if stat.S_ISREG(metadata.st_mode) else 0)),
            "sha256": str(details.pop("sha256", "")),
            **details,
        }
        if instruction.kind == "config":
            record["_config_values"] = config_values
        records[instruction.alias] = record
        paths[instruction.alias] = path
        artifacts.append({key: value for key, value in record.items() if key != "_config_values"})

    _enforce_policy(program, records, paths)
    artifacts = [
        {key: value for key, value in record.items() if key != "_config_values"}
        for record in records.values()
    ]
    checks = []
    for requirement in requirements:
        passed = bool(_evaluate(requirement.expression, records))
        check = {
            "passed": passed,
            "message": requirement.message or "requirement satisfied",
        }
        checks.append(check)
        if not passed:
            raise OplDiagnostic("OPL-E263", f"requirement failed: {check['message']}", requirement.span)

    return {
        "schema": "oplague.opl-report.v1",
        "language": {"name": "OPL", "version": program.version, "ir": program.ir_schema},
        "program": source_path.name,
        "workspace": program.workspace.name,
        "mode": "read_only",
        "policy": {
            "name": program.policy.name,
            "allowed_architectures": list(program.policy.allowed_architectures),
            "require_signature": program.policy.require_signature,
        },
        "summary": {
            "artifacts_inspected": len(artifacts),
            "checks_total": len(checks),
            "checks_passed": sum(1 for item in checks if item["passed"]),
            "bytes_inspected": bytes_inspected,
        },
        "artifacts": artifacts,
        "checks": checks,
        "result": "passed",
        "trust_boundary": {
            "device_mutation": "not_performed",
            "driver_installation": "not_performed",
            "binary_loading": "not_performed",
            "payload_execution": "not_performed",
            "compatibility_certification": "not_performed",
        },
    }


def run_file(source_path: str | Path) -> dict[str, object]:
    """Read, compile and execute one OPL source file."""
    path, source = read_source_file(source_path)
    return execute(compile_program(parse(source)), path)


def write_report_file(
    output_path: str | Path,
    report: dict[str, object],
    source_path: Path,
    program: ProgramIR,
) -> Path:
    """Atomically write only the report, never overwriting the program or an inspected input."""
    output = Path(output_path).expanduser()
    if output.is_symlink():
        raise OplDiagnostic("OPL-E320", "report output cannot be a symbolic link")
    try:
        parent = output.parent.resolve(strict=True)
        destination = parent / output.name
        if destination.exists() and not destination.is_file():
            raise OplDiagnostic("OPL-E320", "report output must be a regular file")
        resolved_output = destination.resolve(strict=False)
        protected = {source_path.resolve(strict=True)}
        protected_directories: list[Path] = []
        root = resolve_workspace_root(program, source_path)
        for instruction in program.instructions:
            if isinstance(instruction, InspectInstruction):
                inspected = resolve_artifact_path(root, instruction.path, instruction.kind)
                protected.add(inspected)
                if inspected.is_dir():
                    protected_directories.append(inspected)
        inside_inspected_directory = any(
            resolved_output == directory or resolved_output.is_relative_to(directory)
            for directory in protected_directories
        )
        same_file_as_input = destination.exists() and any(
            protected_path.exists() and os.path.samefile(destination, protected_path)
            for protected_path in protected
        )
        if resolved_output in protected or inside_inspected_directory or same_file_as_input:
            raise OplDiagnostic("OPL-E321", "report output cannot overwrite or modify the program or an inspected artifact")
        serialized = json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
        handle = tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", newline="\n", prefix=".opl-report-", suffix=".tmp",
            dir=parent, delete=False,
        )
        temporary = Path(handle.name)
        try:
            with handle:
                handle.write(serialized)
            os.replace(temporary, destination)
        finally:
            if temporary.exists():
                temporary.unlink()
        return destination
    except OplDiagnostic:
        raise
    except OSError as error:
        raise OplDiagnostic("OPL-E322", f"cannot write report: {type(error).__name__}") from error


def compile_file(source_path: str | Path) -> tuple[Path, ProgramIR]:
    path, source = read_source_file(source_path)
    return path, compile_program(parse(source))
