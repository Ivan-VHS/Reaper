"""Build Reaper programs through the Reaper-authored x86-64 native backend.

The frontend, semantic checks, canonical IR and assembly emission live in
selfhost/*.rpr. This module is deliberately limited to bounded host-process
orchestration: locate the Reaper sources, invoke the Reaper runtime, and pass
verified GNU assembly to the system assembler/linker.
"""
from __future__ import annotations

import argparse
import json
import os
import platform
import shutil
import subprocess
import sys
import sysconfig
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Sequence

from .runtime import Interpreter


class NativeSystemsError(RuntimeError):
    """A compiler, source, runtime, or native toolchain error."""


_SOURCE_MODULES = (
    "native_systems_toolchain.rpr",
    "execution_kernel.rpr",
    "compiler.rpr",
    "lexer_core.rpr",
    "program_parser_core.rpr",
    "typed_ast_core.rpr",
    "ir_core.rpr",
    "optimizer_core.rpr",
    "vm_core.rpr",
    "runtime_core.rpr",
    "native_backend_core.rpr",
)
_MAX_SOURCE_BYTES = 8 * 1024 * 1024
_MAX_ASSEMBLY_BYTES = 4 * 1024 * 1024


@dataclass(frozen=True, slots=True)
class NativeArtifact:
    source_id: str
    target: str
    assembly: str
    frame_size: int
    value_slots: tuple[str, ...]


def _project_roots() -> tuple[Path, ...]:
    return (
        Path(__file__).resolve().parent.parent,
        Path(sysconfig.get_path("data")) / "share" / "reaper",
    )


def _find_sources(explicit: Path | None = None) -> Path:
    if explicit is not None:
        candidates = (explicit.expanduser().resolve(),)
    else:
        candidates = tuple(root / "selfhost" for root in _project_roots())
    for directory in candidates:
        if all((directory / module).is_file() for module in _SOURCE_MODULES):
            return directory
    required = ", ".join(_SOURCE_MODULES)
    searched = ", ".join(str(path) for path in candidates)
    raise NativeSystemsError(
        "Reaper native compiler sources are incomplete. Install the Reaper source "
        f"package or provide --compiler-sources. Required: {required}. Searched: {searched}"
    )


def _quote_reaper_string(value: str) -> str:
    escapes = {"\\": "\\\\", '"': '\\"', "\n": "\\n", "\r": "\\r", "\t": "\\t"}
    result = ['"']
    for character in value:
        if ord(character) < 0x20 and character not in {"\n", "\r", "\t"}:
            raise NativeSystemsError(
                "source identity contains a control character unsupported by the bootstrap string grammar"
            )
        result.append(escapes.get(character, character))
    result.append('"')
    return "".join(result)


def emit_native_assembly(
    source: str,
    source_id: str = "<memory>",
    *,
    compiler_sources: Path | None = None,
) -> NativeArtifact:
    """Compile source with the Reaper-authored pipeline and return verified GAS.

    This deliberately does not translate source to C. The Reaper execution
    kernel verifies canonical IR before its native backend emits assembly.
    """
    if not isinstance(source, str):
        raise NativeSystemsError("source must be text")
    if not isinstance(source_id, str) or not source_id.strip():
        raise NativeSystemsError("source identity must be non-empty text")
    try:
        encoded = source.encode("utf-8", errors="strict")
        source_id.encode("utf-8", errors="strict")
    except UnicodeEncodeError as error:
        raise NativeSystemsError("source or source identity contains invalid Unicode") from error
    if len(encoded) > _MAX_SOURCE_BYTES:
        raise NativeSystemsError(f"source exceeds the {_MAX_SOURCE_BYTES}-byte limit")

    source_dir = _find_sources(compiler_sources)
    driver_path = source_dir / ".reaper_native_systems_driver.rpr"
    driver = (
        'import "native_systems_toolchain.rpr" as system_compiler\n'
        "system_compiler[\"systems_native_compile\"]("
        + _quote_reaper_string(source)
        + ", "
        + _quote_reaper_string(source_id)
        + ")\n"
    )
    try:
        interpreter = Interpreter(
            output=lambda _line: None,
            max_steps=20_000_000,
            max_call_depth=512,
            max_collection_items=500_000,
            max_text_length=8_000_000,
            max_heap_bytes=256 * 1024 * 1024,
            max_open_resources=32,
        )
        result = interpreter.run(driver, str(driver_path))
    except Exception as error:
        raise NativeSystemsError(
            f"{source_id}: Reaper-authored native compiler execution failed: {error}"
        ) from error

    if not isinstance(result, list) or not result:
        raise NativeSystemsError(f"{source_id}: compiler returned an invalid result envelope")
    if result[0] != "OK":
        if len(result) >= 3:
            code = str(result[1])
            detail = str(result[2])
            location = ""
            if len(result) >= 5 and isinstance(result[3], int) and isinstance(result[4], int):
                location = f":{result[3]}:{result[4]}"
            raise NativeSystemsError(f"{source_id}{location}: [{code}] {detail}")
        raise NativeSystemsError(f"{source_id}: compiler rejected source: {result!r}")

    artifact: Any = result[1] if len(result) > 1 else None
    if (
        not isinstance(artifact, list)
        or len(artifact) < 4
        or artifact[0] != "reaper.native-artifact.v2"
        or not isinstance(artifact[3], list)
    ):
        raise NativeSystemsError(f"{source_id}: invalid native artifact envelope")
    assembly_record = artifact[3]
    if (
        len(assembly_record) < 5
        or assembly_record[0] != "reaper.native-assembly.v2"
        or assembly_record[1] != "x86_64-sysv-elf"
        or not isinstance(assembly_record[2], str)
        or not isinstance(assembly_record[3], list)
        or type(assembly_record[4]) is not int
    ):
        raise NativeSystemsError(f"{source_id}: invalid x86-64 native assembly record")
    assembly = assembly_record[2]
    if not assembly or len(assembly.encode("utf-8")) > _MAX_ASSEMBLY_BYTES:
        raise NativeSystemsError("native assembly is empty or exceeds the 4 MiB artifact limit")
    if ".globl main" not in assembly or ".section .text" not in assembly:
        raise NativeSystemsError("native backend did not produce a valid System V entry point")
    return NativeArtifact(
        source_id=source_id,
        target=assembly_record[1],
        assembly=assembly,
        value_slots=tuple(str(value) for value in assembly_record[3]),
        frame_size=assembly_record[4],
    )


def _write_text_atomically(destination: Path, content: str) -> None:
    destination = destination.expanduser().resolve()
    destination.parent.mkdir(parents=True, exist_ok=True)
    fd, temporary_name = tempfile.mkstemp(
        prefix=f".{destination.name}.", suffix=".tmp", dir=destination.parent
    )
    try:
        with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
        os.replace(temporary_name, destination)
    except Exception:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise


def _find_assembler(explicit: str | None) -> str:
    if explicit:
        return explicit
    for candidate in ("cc", "clang", "gcc"):
        selected = shutil.which(candidate)
        if selected:
            return selected
    raise NativeSystemsError("no host assembler/linker driver found; install cc, clang or gcc, or pass --cc")


def _require_host_target() -> None:
    if platform.system() != "Linux" or platform.machine().lower() not in {"x86_64", "amd64"}:
        raise NativeSystemsError(
            "executable linking is currently qualified only for Linux x86-64 System V ELF; "
            "use 'emit-asm' to inspect the target assembly on another host"
        )


def build_native_executable(
    artifact: NativeArtifact,
    destination: Path,
    *,
    assembler: str | None = None,
    timeout_seconds: int = 120,
) -> Path:
    """Assemble and link the Reaper-emitted GNU assembly into an ELF executable."""
    _require_host_target()
    selected = _find_assembler(assembler)
    destination = destination.expanduser().resolve()
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".reaper-native-build-", dir=destination.parent) as folder:
        temporary = Path(folder)
        assembly_path = temporary / "program.s"
        binary_path = temporary / "program"
        assembly_path.write_text(artifact.assembly, encoding="utf-8", newline="\n")
        command = [selected, str(assembly_path), "-o", str(binary_path)]
        try:
            completed = subprocess.run(
                command,
                cwd=temporary,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=timeout_seconds,
                check=False,
            )
        except subprocess.TimeoutExpired as error:
            raise NativeSystemsError(
                f"native assembler/linker exceeded the {timeout_seconds}-second deadline"
            ) from error
        except OSError as error:
            raise NativeSystemsError(f"could not start native toolchain {selected!r}: {error}") from error
        if completed.returncode != 0:
            detail = (completed.stderr or completed.stdout).strip()
            raise NativeSystemsError(
                f"native assembler/linker exited with status {completed.returncode}: {detail}"
            )
        if not binary_path.is_file():
            raise NativeSystemsError("assembler/linker reported success without producing an executable")
        os.replace(binary_path, destination)
    return destination


def build_from_source(
    source_path: Path,
    output_path: Path | None = None,
    *,
    assembler: str | None = None,
    compiler_sources: Path | None = None,
) -> tuple[NativeArtifact, Path]:
    source_path = source_path.expanduser().resolve()
    try:
        source = source_path.read_text(encoding="utf-8")
    except OSError as error:
        raise NativeSystemsError(f"cannot read source file {source_path}: {error}") from error
    except UnicodeError as error:
        raise NativeSystemsError(f"source file is not valid UTF-8: {error}") from error
    artifact = emit_native_assembly(source, str(source_path), compiler_sources=compiler_sources)
    destination = output_path or source_path.with_suffix("")
    built = build_native_executable(artifact, destination, assembler=assembler)
    return artifact, built


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper native",
        description="Compile Reaper source directly to x86-64 System V GNU assembly and ELF executables.",
    )
    subparsers = parser.add_subparsers(dest="command", required=True)

    build = subparsers.add_parser("build", help="build a native ELF executable from .rpr source")
    build.add_argument("source", type=Path, help="Reaper source file (.rpr)")
    build.add_argument("-o", "--output", type=Path, help="output executable path")
    build.add_argument("--cc", metavar="TOOLCHAIN", help="GCC/Clang-compatible assembler/linker driver")
    build.add_argument("--compiler-sources", type=Path, metavar="DIR", help="directory containing selfhost/*.rpr")
    build.add_argument("--json", action="store_true", help="print a machine-readable build result")

    emit = subparsers.add_parser("emit-asm", help="emit native GNU assembly without linking")
    emit.add_argument("source", type=Path, help="Reaper source file (.rpr)")
    emit.add_argument("-o", "--output", type=str, default=None, help="assembly path; use '-' for stdout")
    emit.add_argument("--compiler-sources", type=Path, metavar="DIR", help="directory containing selfhost/*.rpr")
    emit.add_argument("--json", action="store_true", help="print a machine-readable artifact summary")
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(list(argv) if argv is not None else None)
    try:
        source_path = args.source.expanduser().resolve()
        try:
            source = source_path.read_text(encoding="utf-8")
        except OSError as error:
            raise NativeSystemsError(f"cannot read source file {source_path}: {error}") from error
        except UnicodeError as error:
            raise NativeSystemsError(f"source file is not valid UTF-8: {source_path}") from error
        artifact = emit_native_assembly(
            source,
            str(source_path),
            compiler_sources=args.compiler_sources,
        )
        if args.command == "emit-asm":
            if args.output == "-":
                sys.stdout.write(artifact.assembly)
            else:
                destination = Path(args.output).expanduser() if args.output else source_path.with_suffix(".s")
                _write_text_atomically(destination, artifact.assembly)
                if args.json:
                    print(json.dumps({
                        "ok": True,
                        "target": artifact.target,
                        "output": str(destination.resolve()),
                        "assembly_bytes": len(artifact.assembly.encode("utf-8")),
                        "frame_size": artifact.frame_size,
                    }, ensure_ascii=False, sort_keys=True))
                else:
                    print(f"Reaper native assembly written: {destination}")
            return 0

        destination = args.output or source_path.with_suffix("")
        binary = build_native_executable(artifact, destination, assembler=args.cc)
        if args.json:
            print(json.dumps({
                "ok": True,
                "target": artifact.target,
                "output": str(binary),
                "assembly_bytes": len(artifact.assembly.encode("utf-8")),
                "frame_size": artifact.frame_size,
            }, ensure_ascii=False, sort_keys=True))
        else:
            print(f"Reaper native executable built: {binary}")
        return 0
    except NativeSystemsError as error:
        print(f"reaper native: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
