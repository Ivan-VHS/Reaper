"""Drive the Reaper-authored CFG compiler from the host CLI.

The source compiler lives in selfhost/*.rpr. This module only provides bounded
file/process orchestration; it does not reimplement language parsing or lowering.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import sysconfig
import tempfile
from pathlib import Path
from typing import Any

from .runtime import Interpreter


class SelfHostedCompilerError(RuntimeError):
    """A source, bootstrap compiler, runtime or native toolchain failure."""


_COMPILER_MODULES = (
    "compiler.rpr",
    "lexer_core.rpr",
    "program_parser_core.rpr",
    "typed_ast_core.rpr",
    "ir_core.rpr",
    "optimizer_core.rpr",
)


def _installed_data_root() -> Path:
    return Path(sysconfig.get_path("data")) / "share" / "reaper"


def _project_roots() -> tuple[Path, ...]:
    return (Path(__file__).resolve().parent.parent, _installed_data_root())


def _find_compiler_sources(explicit: Path | None) -> Path:
    candidates = (explicit.resolve(),) if explicit is not None else tuple(
        root / "selfhost" for root in _project_roots()
    )
    for candidate in candidates:
        if all((candidate / name).is_file() for name in _COMPILER_MODULES):
            return candidate
    searched = ", ".join(str(path) for path in candidates)
    raise SelfHostedCompilerError(
        "Reaper-authored compiler sources were not found; expected compiler.rpr "
        f"and its stage modules in: {searched}"
    )


def _find_runtime_root() -> Path:
    for root in _project_roots():
        if (
            (root / "src" / "compiler_runtime.c").is_file()
            and (root / "include" / "reaper" / "compiler_runtime.h").is_file()
        ):
            return root
    raise SelfHostedCompilerError(
        "the C17 compiler runtime is not installed; reinstall Reaper with its "
        "native runtime files or use a source checkout"
    )


def _quote_reaper_string(value: str) -> str:
    escapes = {"\\": "\\\\", '"': '\\"', "\n": "\\n", "\r": "\\r", "\t": "\\t"}
    encoded: list[str] = ['"']
    for character in value:
        if ord(character) < 0x20 and character not in {"\n", "\r", "\t"}:
            raise SelfHostedCompilerError(
                "compiler input contains a control character that the bootstrap string grammar cannot represent"
            )
        encoded.append(escapes.get(character, character))
    encoded.append('"')
    return "".join(encoded)


def compile_with_reaper(
    source: str,
    source_name: str,
    compiler_sources: Path | None = None,
) -> tuple[str, list[Any]]:
    """Run compile_c17 from compiler.rpr and return its C17 text and stage record."""
    if not isinstance(source, str) or not isinstance(source_name, str) or not source_name:
        raise SelfHostedCompilerError("source text and a non-empty source identity are required")
    try:
        source.encode("utf-8", errors="strict")
    except UnicodeEncodeError as error:
        raise SelfHostedCompilerError("source contains an invalid Unicode scalar value") from error

    compiler_dir = _find_compiler_sources(compiler_sources)
    driver_path = compiler_dir / ".reaper_cli_driver.rpr"
    driver_source = (
        'import "compiler.rpr" as compiler\n'
        "make artifact := compiler[\"compile_c17\"]("
        + _quote_reaper_string(source)
        + ", "
        + _quote_reaper_string(source_name)
        + ")\nartifact\n"
    )
    try:
        interpreter = Interpreter(
            output=lambda _line: None,
            max_steps=10_000_000,
            max_call_depth=512,
            max_collection_items=500_000,
            max_text_length=8_000_000,
            max_heap_bytes=256 * 1024 * 1024,
            max_open_resources=32,
        )
        result = interpreter.run(driver_source, str(driver_path))
    except Exception as error:
        raise SelfHostedCompilerError(
            f"{source_name}: Reaper-authored compiler execution failed: {error}"
        ) from error

    if not isinstance(result, list) or not result:
        raise SelfHostedCompilerError(f"{source_name}: compiler returned an invalid result envelope")
    if result[0] != "OK":
        if len(result) >= 5:
            _, code, message, line, column = result[:5]
            raise SelfHostedCompilerError(
                f"{source_name}:{line}:{column}: [{code}] {message}"
            )
        raise SelfHostedCompilerError(f"{source_name}: compiler rejected source: {result!r}")

    artifact = result[1] if len(result) > 1 else None
    if (
        not isinstance(artifact, list)
        or len(artifact) < 4
        or artifact[0] != "reaper.c17-artifact.v1"
        or not isinstance(artifact[3], str)
    ):
        raise SelfHostedCompilerError(f"{source_name}: compiler returned an invalid C17 artifact")
    return artifact[3], artifact


def _write_text_atomically(destination: Path, content: str) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{destination.name}.", suffix=".tmp", dir=destination.parent
    )
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(content)
        os.replace(temporary_name, destination)
    except Exception:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise


def _native_compiler(explicit: str | None) -> str:
    if explicit:
        return explicit
    for candidate in ("cc", "clang", "gcc"):
        selected = shutil.which(candidate)
        if selected:
            return selected
    raise SelfHostedCompilerError("no GCC-compatible C compiler found; install cc/clang/gcc or pass --cc")


def build_native_executable(
    generated_c: str,
    destination: Path,
    *,
    compiler: str | None = None,
    optimization: str = "2",
    timeout_seconds: int = 120,
) -> Path:
    """Compile generated C17 and the shared checked runtime into a host executable."""
    if optimization not in {"0", "1", "2", "3", "s"}:
        raise SelfHostedCompilerError("optimization must be one of 0, 1, 2, 3 or s")
    runtime_root = _find_runtime_root()
    selected_compiler = _native_compiler(compiler)
    destination = destination.expanduser().resolve()
    destination.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix=".reaper-selfhost-", dir=destination.parent) as folder:
        temporary = Path(folder)
        generated_path = temporary / "program.c"
        executable_path = temporary / ("program.exe" if os.name == "nt" else "program")
        generated_path.write_text(generated_c, encoding="utf-8", newline="\n")
        command = [
            selected_compiler,
            "-std=c17",
            f"-O{optimization}",
            "-fstack-protector-strong",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-pedantic",
            "-I",
            str(runtime_root / "include"),
            str(generated_path),
            str(runtime_root / "src" / "compiler_runtime.c"),
            "-o",
            str(executable_path),
        ]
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
            raise SelfHostedCompilerError(
                f"native C17 build exceeded the {timeout_seconds}-second deadline"
            ) from error
        except OSError as error:
            raise SelfHostedCompilerError(
                f"could not start the C17 compiler {selected_compiler!r}: {error}"
            ) from error
        if completed.returncode != 0:
            detail = (completed.stderr or completed.stdout).strip()
            raise SelfHostedCompilerError(
                f"native C17 compiler exited with status {completed.returncode}: {detail}"
            )
        if not executable_path.is_file():
            raise SelfHostedCompilerError("C compiler reported success without producing an executable")
        os.replace(executable_path, destination)
    return destination


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper compile",
        description="Compile a Reaper source file with the Reaper-authored self-host compiler.",
    )
    parser.add_argument("source", type=Path, help="input .rpr source file")
    outputs = parser.add_mutually_exclusive_group(required=True)
    outputs.add_argument("--emit-c", metavar="PATH", help="write generated C17 source; use '-' for stdout")
    outputs.add_argument("--native", metavar="PATH", help="build a host executable using the checked C17 runtime")
    parser.add_argument(
        "--compiler-sources", type=Path, metavar="DIR",
        help="directory containing compiler.rpr and its Reaper-authored stage modules",
    )
    parser.add_argument("--cc", metavar="COMPILER", help="GCC/Clang-compatible host C compiler")
    parser.add_argument(
        "--optimization", choices=("0", "1", "2", "3", "s"), default="2",
        help="host C optimization level (default: 2)",
    )
    parser.add_argument("--json", action="store_true", help="print a machine-readable result")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.cc and args.native is None:
        parser.error("--cc requires --native")
    if args.optimization != "2" and args.native is None:
        parser.error("--optimization requires --native")
    if args.json and args.emit_c == "-":
        parser.error("--json cannot be combined with --emit-c -")
    try:
        source_path = args.source.expanduser().resolve()
        source = source_path.read_text(encoding="utf-8")
        generated_c, artifact = compile_with_reaper(source, str(source_path), args.compiler_sources)
        source_digest = hashlib.sha256(source.encode("utf-8")).hexdigest()
        generated_digest = hashlib.sha256(generated_c.encode("utf-8")).hexdigest()
        if args.emit_c is not None:
            if args.emit_c == "-":
                sys.stdout.write(generated_c)
                return 0
            destination = Path(args.emit_c).expanduser().resolve()
            if destination == source_path:
                raise SelfHostedCompilerError("C output must not overwrite the Reaper source file")
            _write_text_atomically(destination, generated_c)
            mode = "emit-c"
        else:
            destination = Path(args.native).expanduser().resolve()
            if destination == source_path:
                raise SelfHostedCompilerError("native output must not overwrite the Reaper source file")
            build_native_executable(
                generated_c, destination, compiler=args.cc, optimization=args.optimization
            )
            mode = "native"
        report = {
            "ok": True,
            "compiler": "reaper-selfhost-v1",
            "mode": mode,
            "file": str(source_path),
            "output": str(destination),
            "source_sha256": source_digest,
            "generated_c_sha256": generated_digest,
            "artifact_schema": artifact[0],
            "supported_backend": "host-c17-scalar-cfg-v1",
        }
        if args.json:
            print(json.dumps(report, ensure_ascii=False, sort_keys=True))
        else:
            print(f"Reaper self-host compiler: {mode} artifact written to {destination}")
        return 0
    except (OSError, UnicodeError, SelfHostedCompilerError, ValueError) as error:
        if args.json:
            print(json.dumps({
                "ok": False,
                "file": str(args.source),
                "error": {"type": type(error).__name__, "message": str(error)},
            }, ensure_ascii=False, sort_keys=True))
        else:
            print(f"reaper compile: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
