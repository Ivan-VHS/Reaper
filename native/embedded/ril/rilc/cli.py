from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

from .codegen import emit_llvm
from .errors import RILError
from .parser import parse_file
from .validate import validate_module


def _load_and_check(source: str):
    module = parse_file(source)
    validate_module(module)
    return module


def _clang_path(explicit: str | None) -> str:
    candidate = explicit or shutil.which("clang")
    if not candidate:
        raise RILError("Clang was not found. Install LLVM/Clang or pass --clang /path/to/clang.")
    return candidate


def _run_clang(clang: str, llvm_file: Path, output: Path, emit: str, target: str | None, cpu: str | None) -> None:
    command = [clang, "-Wno-override-module"]
    if target:
        command.extend([f"--target={target}"])
    if cpu:
        triple_hint = target or ""
        if "x86" in triple_hint or "i386" in triple_hint or "amd64" in triple_hint or (not target and __import__("platform").machine().lower() in {"x86_64", "amd64", "i386", "i686"}):
            command.extend([f"-march={cpu}"])
        else:
            command.extend([f"-mcpu={cpu}"])
    if emit == "obj":
        command.extend(["-c", str(llvm_file), "-o", str(output)])
    elif emit == "exe":
        command.extend([str(llvm_file), "-o", str(output)])
    else:
        raise RILError(f"unsupported native output kind '{emit}'")
    try:
        result = subprocess.run(command, capture_output=True, text=True, check=False)
    except OSError as exc:
        raise RILError(f"could not start Clang: {exc}") from exc
    if result.returncode != 0:
        details = (result.stderr or result.stdout).strip()
        raise RILError(f"Clang failed (exit {result.returncode}):\n{details}")


def build(args: argparse.Namespace) -> int:
    module = _load_and_check(args.source)
    llvm = emit_llvm(module, args.target)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    if args.emit == "llvm":
        output.write_text(llvm, encoding="utf-8")
        print(f"RIL: emitted LLVM IR -> {output}")
        return 0
    clang = _clang_path(args.clang)
    temporary = output.with_name(output.name + ".tmp.ll")
    try:
        temporary.write_text(llvm, encoding="utf-8")
        _run_clang(clang, temporary, output, args.emit, args.target, args.cpu)
    finally:
        temporary.unlink(missing_ok=True)
    print(f"RIL: built {args.emit} -> {output}")
    return 0


def check(args: argparse.Namespace) -> int:
    module = _load_and_check(args.source)
    print(f"RIL: OK — {module.name} ({len(module.functions)} functions)")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="rilc", description="Reaper Instruction Language compiler")
    sub = parser.add_subparsers(dest="command", required=True)

    check_parser = sub.add_parser("check", help="parse and type-check a .ril source file")
    check_parser.add_argument("source")
    check_parser.set_defaults(func=check)

    build_parser = sub.add_parser("build", help="compile a .ril source file")
    build_parser.add_argument("source")
    build_parser.add_argument("-o", "--output", required=True)
    build_parser.add_argument("--emit", choices=("llvm", "obj", "exe"), default="exe")
    build_parser.add_argument("--target", help="LLVM target triple; defaults to the host")
    build_parser.add_argument("--cpu", help="CPU tuning passed to Clang")
    build_parser.add_argument("--clang", help="explicit path to clang")
    build_parser.set_defaults(func=build)

    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except (RILError, OSError) as exc:
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
