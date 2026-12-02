"""Command line interface for Reaper."""

from __future__ import annotations

import argparse
import json
import sys
from dataclasses import asdict
from pathlib import Path

from .audit import AuditLog, AuditLogError, verify_audit_log
from .errors import ReaperError
from .diagnostic_catalog import diagnose_exception, explain_diagnostic
from .evolution import EvolutionEngine
from .runtime import Interpreter
from .modules import ModuleLoader
from .parser import parse
from .systems import format_tracks
from .impact import format_catalog as format_impact_catalog, find_profile as find_impact_profile


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper", description="Run and improve a Reaper language project.")
    parser.add_argument("source", nargs="?", help="path to a .rpr source file, or project directory with --evolve")
    parser.add_argument("--steps", type=int, default=1_000_000, help="maximum execution steps (default: 1000000)")
    parser.add_argument("--items", type=int, default=100_000, help="maximum items in any collection (default: 100000)")
    parser.add_argument("--text-length", type=int, default=1_000_000, help="maximum text length in characters (default: 1000000)")
    parser.add_argument("--version", action="version", version="Reaper 0.1.0")
    parser.add_argument("--check", action="store_true", help="tokenize and parse without running the program")
    parser.add_argument("--systems", action="store_true", help="list the 20 engineering system contracts")
    parser.add_argument("--impact-catalog", action="store_true", help="list the 20 semantic impact profiles")
    parser.add_argument("--impact-profile", metavar="ID_OR_TERM", help="show one semantic impact profile")
    parser.add_argument("--evolve", action="store_true", help="run bounded syntax, test and improvement-proposal cycles")
    parser.add_argument("--iterations", type=int, default=1, help="number of evolution quality cycles (1-20)")
    return parser


def main(argv: list[str] | None = None) -> int:
    arguments = sys.argv[1:] if argv is None else argv
    if arguments and arguments[0] == "--explain":
        if len(arguments) != 2:
            print("Usage: python -m reaper --explain RPR-E0013", file=sys.stderr)
            return 2
        definition = explain_diagnostic(arguments[1])
        if definition is None:
            print(f"reaper: unknown diagnostic code: {arguments[1]}", file=sys.stderr)
            return 2
        print(f"{definition['code']}  {definition['title']}")
        print(f"Severity: {definition['severity']}\n")
        print(f"What happened\n  {definition['summary']}\n")
        print(f"Typical causes\n  {definition['causes']}\n")
        print(f"How to fix it\n  {definition['help']}")
        return 0
    if arguments and arguments[0] == "jora":
        from .jora import main as jora_main
        return jora_main(arguments[1:])
    if arguments and arguments[0] == "lsp":
        from .lsp import serve as lsp_serve
        return lsp_serve()
    if arguments and arguments[0] == "dap":
        from .dap import serve as dap_serve
        return dap_serve()
    if arguments and arguments[0] == "typecheck":
        from .typecheck import main as typecheck_main
        return typecheck_main(arguments[1:])
    if arguments and arguments[0] == "embedded":
        from .embedded import main as embedded_main
        return embedded_main(arguments[1:])
    if arguments and arguments[0] == "polyglot":
        from .polyglot import main as polyglot_main
        return polyglot_main(arguments[1:])
    if arguments and arguments[0] == "budget":
        from .budget import main as budget_main
        return budget_main(arguments[1:])
    if arguments and arguments[0] == "polyglot-code":
        from .polyglot_code import main as polyglot_code_main
        return polyglot_code_main(arguments[1:])
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.systems:
        print(format_tracks())
        return 0
    if args.impact_catalog:
        print(format_impact_catalog())
        return 0
    if args.impact_profile:
        try:
            query = int(args.impact_profile) if args.impact_profile.isdigit() else args.impact_profile
            print(json.dumps(find_impact_profile(query), ensure_ascii=False, indent=2))
        except ValueError as error:
            parser.error(str(error))
        return 0
    if args.evolve:
        root = Path(args.source) if args.source else Path.cwd()
        if not root.is_dir():
            parser.error("--evolve expects a project directory, or no source argument")
        try:
            report = EvolutionEngine(root).run(args.iterations)
        except ValueError as error:
            parser.error(str(error))
        print(report.to_json())
        return 0 if report.passed else 1
    if not args.source:
        parser.print_help()
        return 2
    if args.steps < 1:
        parser.error("--steps must be a positive integer")
    if args.items < 1:
        parser.error("--items must be a positive integer")
    if args.text_length < 1:
        parser.error("--text-length must be a positive integer")
    if args.heap_bytes < 1:
        parser.error("--heap-bytes must be a positive integer")
    if args.open_resources < 1:
        parser.error("--open-resources must be a positive integer")
    path = Path(args.source)
    output_lines: list[str] = []
    profile_data: dict[str, float | int] | None = None
    try:
        if args.audit_log and Path(args.audit_log).resolve() == path.resolve():
            raise AuditLogError("--audit-log must not overwrite the source file")
        source = path.read_text(encoding="utf-8")
        audit = AuditLog(args.audit_log) if args.audit_log else None
        source_sha256 = hashlib.sha256(source.encode("utf-8")).hexdigest()
        if audit:
            audit.record("source_loaded", source_name=path.name, source_sha256=source_sha256)
        if args.check:
            try:
                tree = parse(source, str(path))
            except ReaperError as error:
                if audit:
                    audit.record("syntax_check_failed", error_type=type(error).__name__)
                raise

            diagnostics = []
            if not args.syntax_only:
                from .typecheck import TypeChecker

                checked = TypeChecker(str(path)).check(tree)
                diagnostics = [item.as_dict() for item in checked.diagnostics]

            errors = [item for item in diagnostics if item["severity"] == "error"]
            if audit:
                audit.record(
                    "static_check_completed",
                    syntax_only=args.syntax_only,
                    type_errors=len(errors),
                    type_diagnostics=len(diagnostics),
                )

            result = {
                "ok": not errors,
                "mode": "syntax-check" if args.syntax_only else "static-check",
                "file": str(path),
                "diagnostics": diagnostics,
                "summary": {
                    "errors": len(errors),
                    "warnings": sum(item["severity"] == "warning" for item in diagnostics),
                },
            }
            if args.json:
                print(json.dumps(result, ensure_ascii=False))
            else:
                for item in diagnostics:
                    print(
                        f"{path}:{item['line']}:{item['column']}: "
                        f"{item['severity']} {item['code']}: {item['message']}"
                    )
                if errors:
                    print(f"Reaper: {path} failed static checks ({len(errors)} error(s))")
                elif args.syntax_only:
                    print(f"Reaper: {path} syntax is valid")
                else:
                    print(f"Reaper: {path} syntax and supported types are valid")
            return 0 if not errors else 1

        def emit(line: str) -> None:
            output_lines.append(str(line))
            if not args.json:
                print(line)

        fallback_reason: str | None = None
        if args.backend in {"native", "auto"}:
            from .native_compiler import (
                NativeCompileError,
                NativeToolchainError,
                build_executable,
            )

            native_started = time.perf_counter()
            try:
                with tempfile.TemporaryDirectory(prefix="reaper-backend-") as folder:
                    executable = Path(folder) / ("program.exe" if sys.platform == "win32" else "program")
                    build_executable(
                        source,
                        executable,
                        filename=str(path),
                        compiler=args.cc,
                        optimization=args.optimization,
                    )
                    if audit:
                        audit.record("native_execution_started", backend=args.backend)
                    try:
                        native_result = subprocess.run(
                            [str(executable)],
                            capture_output=True,
                            text=True,
                            encoding="utf-8",
                            errors="replace",
                            timeout=60,
                            check=False,
                        )
                    except OSError as error:
                        message = f"native executable could not start: {error}"
                        if args.json:
                            print(json.dumps({"ok": False, "file": str(path), "backend": "native", "error": {"type": type(error).__name__, "message": message}}, ensure_ascii=False))
                        else:
                            print(f"reaper: {message}", file=sys.stderr)
                        return 1
                    except subprocess.TimeoutExpired:
                        message = "native program exceeded the 60-second execution limit"
                        if args.json:
                            print(json.dumps({
                                "ok": False, "file": str(path), "backend": "native",
                                "error": {"type": "TimeoutExpired", "message": message},
                            }, ensure_ascii=False))
                        else:
                            print(f"reaper: {message}", file=sys.stderr)
                        return 124
                    output_lines.extend(native_result.stdout.splitlines())
                    if audit:
                        audit.record(
                            "native_execution_completed" if native_result.returncode == 0 else "native_execution_failed",
                            backend=args.backend,
                            exit_code=native_result.returncode,
                            output_lines=len(output_lines),
                        )
                    elapsed = round(time.perf_counter() - native_started, 9)
                    if args.json:
                        print(json.dumps({
                            "ok": native_result.returncode == 0,
                            "file": str(path),
                            "backend": "native",
                            "requested_backend": args.backend,
                            "output": output_lines,
                            "stderr": native_result.stderr,
                            "exit_code": native_result.returncode,
                            "profile": {"elapsed_seconds": elapsed} if args.profile else None,
                        }, ensure_ascii=False))
                    else:
                        sys.stdout.write(native_result.stdout)
                        if native_result.stderr:
                            sys.stderr.write(native_result.stderr)
                        if args.profile:
                            print(f"Reaper profile: {elapsed:.9f}s; backend=native", file=sys.stderr)
                    return native_result.returncode
            except (NativeCompileError, NativeToolchainError) as error:
                fallback_safe = isinstance(error, NativeCompileError) or (
                    isinstance(error, NativeToolchainError)
                    and str(error).startswith("no GCC/Clang-compatible C compiler found")
                )
                if args.backend != "auto" or not args.allow_fallback or not fallback_safe:
                    message = str(error)
                    if args.backend == "auto":
                        message += "; pass --allow-fallback to permit Python tree-walk execution"
                    if args.json:
                        print(json.dumps({
                            "ok": False, "file": str(path), "backend": args.backend,
                            "error": {"type": type(error).__name__, "message": message},
                        }, ensure_ascii=False))
                    else:
                        print(f"reaper: native backend unavailable: {message}", file=sys.stderr)
                    return 1
                fallback_reason = str(error)
                if audit:
                    audit.record("backend_fallback", requested_backend="auto", selected_backend="py",
                                 reason=fallback_reason)
                if not args.json:
                    print(
                        "Reaper: --backend=auto is falling back to Python tree-walk "
                        f"because native compilation rejected this program: {fallback_reason}",
                        file=sys.stderr,
                    )

        if audit:
            audit.record("execution_started", steps_limit=args.steps,
                         collection_limit=args.items, text_length_limit=args.text_length)
        started = time.perf_counter()
        interpreter = Interpreter(
            output=emit,
            max_steps=args.steps,
            max_collection_items=args.items,
            max_text_length=args.text_length,
            allow_native_ffi=args.allow_native_ffi,
            max_heap_bytes=args.heap_bytes,
            max_open_resources=args.open_resources,
        )
        try:
            interpreter.run(source, str(path), engine=args.engine)
            profile_data = {
                "elapsed_seconds": round(time.perf_counter() - started, 9),
                "steps": interpreter.steps,
            }
        except ReaperError as error:
            if audit:
                audit.record("execution_failed", error_type=type(error).__name__,
                             output_lines=len(output_lines))
            raise
        if audit:
            audit.record("execution_completed", output_lines=len(output_lines))
        if args.json:
            result = {
                "ok": True,
                "file": str(path),
                "output": output_lines,
                "profile": profile_data if args.profile else None,
            }
            if args.backend is not None:
                result["backend"] = "py"
                result["requested_backend"] = args.backend
                result["fallback"] = (
                    {"from": "native", "to": "py", "reason": fallback_reason}
                    if fallback_reason is not None else None
                )
            print(json.dumps(result, ensure_ascii=False))
        elif args.profile and profile_data is not None:
            print(
                f"Reaper profile: {profile_data['elapsed_seconds']:.9f}s; "
                f"{profile_data['steps']} execution steps",
                file=sys.stderr,
            )
        return 0
    except AuditLogError as error:
        if args.json:
            print(json.dumps({"ok": False, "error": {"type": type(error).__name__, "message": str(error)}}))
        else:
            print(f"reaper: audit log failure: {error}", file=sys.stderr)
        return 2
    except (OSError, UnicodeError) as error:
        if args.json:
            print(json.dumps({"ok": False, "file": str(path), "error": {"type": type(error).__name__, "message": str(error)}}))
        else:
            print(f"reaper: cannot read {path}: {error}", file=sys.stderr)
        return 2
    except ReaperError as error:
        if args.json:
            print(json.dumps({
                "ok": False,
                "file": str(path),
                "output": output_lines,
                "error": {"type": type(error).__name__, "message": str(error)},
                "diagnostic": diagnose_exception(error, str(path)).to_dict(),
            }, ensure_ascii=False))
        else:
            print(f"reaper: {error}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("reaper: interrupted", file=sys.stderr)
        return 130



def _repl() -> int:
    """Run a persistent, line-oriented prompt over one complete statement at a time."""
    interpreter = Interpreter()
    print("Reaper REPL 0.1 — enter :quit to exit, :help for help")
    while True:
        try:
            line = input("rpr> ")
        except EOFError:
            print()
            return 0
        command = line.strip()
        if command in {":quit", ":q", ":exit"}:
            return 0
        if command == ":help":
            print("Enter one complete Reaper statement or expression. Commands: :help, :quit")
            continue
        if not command:
            continue
        try:
            interpreter.run(line, "<repl>")
        except ReaperError as error:
            print(f"reaper: {error}", file=sys.stderr)
        except KeyboardInterrupt:
            print()
            return 130
