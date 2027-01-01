"""Command line interface for Reaper."""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
import tempfile
import time
from dataclasses import asdict
from pathlib import Path

from .audit import AuditLog, AuditLogError, verify_audit_log
from . import __version__
from .errors import ReaperError
from .diagnostic_catalog import diagnose_exception, explain_diagnostic, diagnostic_definitions
from .evolution import EvolutionEngine
from .runtime import Interpreter
from .modules import ModuleLoader
from .parser import parse
from .systems import format_tracks
from .systems_languages import main as systems_languages_main
from .operator_registry import operator_catalog
from .systems_architectures import main as systems_architectures_main
from .systems_ecosystems import CATEGORIES as ECOSYSTEM_CATEGORIES, PROJECT_PROFILES as ECOSYSTEM_PROFILES
from .systems_ecosystems import main as systems_ecosystems_main
from .token_catalog import CATALOG_GROUPS, catalog_summary, token_catalog, token_info
from .products import ProductError, get_product, list_products
from .syntax_profiles import available_syntax_profiles
from .targets import detect_target


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper", description="Run and improve a Reaper language project.")
    parser.add_argument("source", nargs="?", help="path to a Reaper source file, or project directory with --evolve")
    parser.add_argument("--steps", type=int, default=1_000_000, help="maximum execution steps (default: 1000000)")
    parser.add_argument("--items", type=int, default=100_000, help="maximum items in any collection (default: 100000)")
    parser.add_argument("--text-length", type=int, default=1_000_000, help="maximum text length in characters (default: 1000000)")
    parser.add_argument("--version", action="version", version="Reaper 0.2.0")
    parser.add_argument(
        "--syntax", choices=tuple(item.profile_id for item in available_syntax_profiles()),
        help="explicit source syntax profile; by default the file extension selects it",
    )
    parser.add_argument("--audit-log", metavar="PATH", help="append a hash-chained local execution journal")
    parser.add_argument("--verify-audit-log", metavar="PATH", help="verify a journal and exit")
    parser.add_argument("--check", "--lint", dest="check", action="store_true", help="parse and run static type analysis without executing the program")
    parser.add_argument("--syntax-only", action="store_true", help="limit --check to lexer/parser validation and skip static type analysis")
    parser.add_argument("--repl", action="store_true", help="start the interactive Reaper prompt")
    parser.add_argument("--json", action="store_true", help="emit the run result and diagnostics as JSON")
    parser.add_argument("--program-args-json", default="[]", metavar="JSON", help="JSON array of text arguments exposed to the running .rpr program via program_args()")
    parser.add_argument("--profile", action="store_true", help="report elapsed time and interpreter step count")
    parser.add_argument("--engine", choices=("treewalk", "vm"), default="treewalk", help="execution engine (default: treewalk)")
    parser.add_argument("--allow-native-ffi", action="store_true", help="allow loading native C ABI libraries")
    native_group = parser.add_mutually_exclusive_group()
    native_group.add_argument("--emit-c", metavar="PATH", help="emit the checked native C17 subset from a Reaper source file to PATH; use '-' for stdout")
    native_group.add_argument("--native", metavar="PATH", help="compile the checked native C17 subset from a Reaper source file to a host executable")
    parser.add_argument("--target", choices=("host", "windows-x64"), default="host", help="native executable target; windows-x64 requires a MinGW-w64 toolchain and a .exe output")
    parser.add_argument("--cc", metavar="COMPILER", help="GCC/Clang-compatible compiler for --native; use MinGW-w64 for windows-x64")
    parser.add_argument("--optimization", choices=("0", "1", "2", "3", "s"), default="2", help="native build optimization level (default: 2)")
    parser.add_argument("--cache-dir", type=Path, metavar="PATH", help="opt in to a verified content-addressed native build cache")
    parser.add_argument("--include-dir", action="append", default=[], metavar="PATH", help="add a C header search directory for --native")
    parser.add_argument("--library-dir", action="append", default=[], metavar="PATH", help="add a native library search directory for --native")
    parser.add_argument("--link-library", action="append", default=[], metavar="NAME", help="link a native library by name (for example sqlite3)")

    parser.add_argument("--module-graph", action="store_true", help="print the transitive Reaper module graph as JSON without executing code")
    parser.add_argument("--heap-bytes", type=int, default=64 * 1024 * 1024, help="managed heap ceiling in bytes")
    parser.add_argument("--open-resources", type=int, default=64, help="maximum simultaneously open managed files")
    parser.add_argument("--capsule-root", metavar="PATH", help="enable explicit local snapshot storage for capsule_* builtins")
    parser.add_argument("--capsule-max-bytes", type=int, default=8 * 1024 * 1024, help="maximum bytes per capsule snapshot (default: 8388608)")
    parser.add_argument("--capsule-snapshots", type=int, default=16, help="maximum retained snapshots per capsule (default: 16)")
    parser.add_argument("--operators", action="store_true", help="list registered Reaper operators")
    parser.add_argument("--operators-json", action="store_true", help="emit the registered Reaper operator catalogue as JSON")
    parser.add_argument("--systems", action="store_true", help="list the 20 engineering system contracts")
    parser.add_argument("--operators", action="store_true", help="list the canonical operator registry")
    parser.add_argument("--operators-json", action="store_true", help="emit the operator registry as JSON")
    parser.add_argument("--systems-ecosystems", action="store_true", help="list the 20 systems ecosystem profiles")
    parser.add_argument("--ecosystem-profile", choices=("pytyliki", "reaper", "oplague"), help="rank ecosystems for a project profile")
    parser.add_argument("--ecosystem-category", metavar="CATEGORY", help="filter the ecosystem catalogue by category")
    parser.add_argument("--ecosystem", metavar="TARGET", help="inspect or rank one ecosystem target")
    parser.add_argument("--available-ecosystems", action="store_true", help="show only ecosystem toolchains found on PATH")
    parser.add_argument("--ecosystems-json", action="store_true", help="emit the systems ecosystem matrix as JSON")
    parser.add_argument("--embedded-targets", action="store_true", help="print Embedded C target profiles as JSON")
    parser.add_argument("--systems-languages", action="store_true", help="list the 66 systems-language capability profiles")
    parser.add_argument("--language-profile", choices=("pytyliki", "reaper", "oplague"), help="rank systems languages for a project profile")
    parser.add_argument("--available-languages", action="store_true", help="show only candidate toolchains found on PATH")
    parser.add_argument("--systems-ecosystems", action="store_true", help="list or inspect the ISA, HDL and VM ecosystem matrix")
    parser.add_argument("--ecosystem-profile", choices=ECOSYSTEM_PROFILES, help="rank ecosystems for a project profile")
    parser.add_argument("--ecosystem-category", choices=ECOSYSTEM_CATEGORIES, help="filter by ecosystem category")
    parser.add_argument("--ecosystem", metavar="NAME_OR_ID", help="select one ecosystem by name or canonical ID")
    parser.add_argument("--available-ecosystems", action="store_true", help="show only PATH-visible ecosystem toolchains")
    parser.add_argument("--ecosystems-json", action="store_true", help="emit the ecosystem matrix as JSON")
    parser.add_argument("--systems-json", action="store_true", help="emit the systems-language matrix as JSON")

    parser.add_argument("--systems-ecosystems", action="store_true", help="list the systems ecosystem catalogue")
    parser.add_argument("--ecosystem-profile", choices=ECOSYSTEM_PROFILES, help="rank ecosystems for a project profile")
    parser.add_argument("--ecosystem-category", choices=ECOSYSTEM_CATEGORIES, help="filter by ecosystem category")
    parser.add_argument("--ecosystem", metavar="TARGET", help="select one exact systems ecosystem target")
    parser.add_argument("--available-ecosystems", action="store_true", help="show only ecosystems with available local toolchains")
    parser.add_argument("--ecosystems-json", action="store_true", help="emit the systems ecosystem matrix as JSON")
    parser.add_argument("--systems-architectures", action="store_true", help="list the 14 CPU, MCU and virtual-ISA architecture profiles")
    parser.add_argument("--systems-ecosystems", action="store_true", help="list the 40 low-level ecosystem profiles")
    parser.add_argument("--ecosystem-profile", choices=ECOSYSTEM_PROFILES, help="rank ecosystem entries for a project profile")
    parser.add_argument("--ecosystem-category", choices=ECOSYSTEM_CATEGORIES, help="filter ecosystem entries by category")
    parser.add_argument("--ecosystem", metavar="ID_OR_NAME", help="show a single ecosystem entry")
    parser.add_argument("--available-ecosystems", action="store_true", help="show only ecosystem toolchains found on PATH")
    parser.add_argument("--ecosystems-json", action="store_true", help="emit ecosystem matrix as JSON")
    parser.add_argument("--architecture-profile", choices=("pytyliki", "reaper", "oplague"), help="rank target architectures for a project profile")
    parser.add_argument("--available-architectures", action="store_true", help="show only architecture toolchain candidates found on PATH")
    parser.add_argument("--architectures-json", action="store_true", help="emit the architecture matrix as JSON")
    parser.add_argument("--systems-ecosystems", action="store_true", help="показати каталог екосистем та інструментальних ланцюжків")
    parser.add_argument("--ecosystem-profile", choices=ECOSYSTEM_PROFILES, help="профіль проєкту для фільтрації екосистем")
    parser.add_argument("--ecosystem-category", choices=ECOSYSTEM_CATEGORIES, help="категорія екосистеми")
    parser.add_argument("--ecosystem", metavar="TARGET", help="точна назва або ідентифікатор екосистеми")
    parser.add_argument("--available-ecosystems", action="store_true", help="показати лише екосистеми з доступними інструментами")
    parser.add_argument("--ecosystems-json", action="store_true", help="вивести каталог екосистем у форматі JSON")

    parser.add_argument("--operators", action="store_true", help="показати каталог операторів Reaper")
    parser.add_argument("--operators-json", action="store_true", help="вивести каталог операторів у форматі JSON")

    parser.add_argument("--catalog", action="store_true", help="print the reserved symbolic-token catalogue as JSON")
    parser.add_argument("--catalog-group", choices=CATALOG_GROUPS, help="filter --catalog by domain")
    parser.add_argument("--catalog-token", metavar="LEXEME", help="show metadata for one token lexeme")
    parser.add_argument("--language-capabilities", action="store_true", help="show the evidence-backed language capability profile as JSON")
    parser.add_argument("--language-capability", metavar="QUERY", help="search capability IDs, mechanisms and trait labels")
    parser.add_argument("--frameworks", action="store_true", help="list the unified Reaper framework portfolio")
    parser.add_argument("--framework-info", metavar="NAME_OR_ID", help="show one framework module or integration-surface entry")
    parser.add_argument("--framework-search", metavar="QUERY", help="search framework names, IDs, responsibilities and integration surfaces")
    parser.add_argument("--products", action="store_true", help="list integrated internal Reaper products")
    parser.add_argument("--product-info", metavar="NAME", help="show one integrated internal product contract")
    parser.add_argument("--plugins", action="store_true", help="list built-in Reaper plugins")
    parser.add_argument("--plugin-info", metavar="NAME", help="show one built-in plugin contract")
    parser.add_argument("--run-plugin", metavar="NAME", help="run the primary operation of an enabled built-in plugin")
    parser.add_argument("--plugin-args", default="{}", metavar="JSON", help="object of plugin arguments for --run-plugin")
    parser.add_argument("--plugin-dir", action="append", default=[], metavar="PATH", help="discover plugin.json manifests in a local directory (metadata only)")
    parser.add_argument("--trust-plugin", action="store_true", help="explicitly trust and execute the selected local Python extension")
    parser.add_argument("--evolve", action="store_true", help="run bounded syntax, test and improvement-proposal cycles")
    parser.add_argument("--iterations", type=int, default=1, help="number of evolution quality cycles (1-20)")
    return parser


def main(argv: list[str] | None = None) -> int:
    arguments = sys.argv[1:] if argv is None else argv
    if arguments and arguments[0] == "extensions":
        from .extension_cli import main as extensions_main
        return extensions_main(arguments[1:])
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
    if arguments and arguments[0] == "diagnostics":
        registry_parser = argparse.ArgumentParser(
            prog="reaper diagnostics",
            description="List the stable Reaper diagnostic registry for IDE and CI integrations.",
        )
        registry_parser.add_argument("--locale", choices=("en", "uk"), default="en")
        registry_parser.add_argument("--severity", choices=("error", "warning"))
        registry_parser.add_argument("--json", action="store_true",
                                     help="emit a machine-readable JSON registry")
        options = registry_parser.parse_args(arguments[1:])
        definitions = list(diagnostic_definitions(options.locale))
        if options.severity is not None:
            definitions = [item for item in definitions if item["severity"] == options.severity]
        if options.json:
            print(json.dumps({
                "schema": "reaper.diagnostic-registry.v1",
                "locale": options.locale,
                "count": len(definitions),
                "diagnostics": definitions,
            }, ensure_ascii=False, sort_keys=True, indent=2))
        else:
            for item in definitions:
                print(f"{item['code']} [{item['severity']}] {item['title']}")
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
    if arguments and arguments[0] == "apps":
        from .apps_cli import main as apps_main
        return apps_main(arguments[1:])
    if arguments and arguments[0] == "typecheck":
        from .typecheck import main as typecheck_main
        return typecheck_main(arguments[1:])
    if arguments and arguments[0] == "embedded":
        from .embedded import main as embedded_main
        return embedded_main(arguments[1:])
    if arguments and arguments[0] == "ecosystem":
        from .ecosystem import main as ecosystem_main
        return ecosystem_main(arguments[1:])
    if arguments and arguments[0] == "interop":
        from .interop import main as interop_main
        return interop_main(arguments[1:])
    if arguments and arguments[0] == "copyright-scan":
        from .copyright import main as copyright_main
        return copyright_main(arguments[1:])
    if arguments and arguments[0] == "polyglot":
        from .polyglot import main as polyglot_main
        return polyglot_main(arguments[1:])
    if arguments and arguments[0] == "code-wellbeing":
        from .code_wellbeing import main as code_wellbeing_main
        return code_wellbeing_main(arguments[1:])
    if arguments and arguments[0] == "budget":
        from .budget import main as budget_main
        return budget_main(arguments[1:])
    if arguments and arguments[0] == "polyglot-code":
        from .polyglot_code import main as polyglot_code_main
        return polyglot_code_main(arguments[1:])
    if arguments and arguments[0] == "compile":
        from .selfhost_compiler import main as selfhost_compile_main
        return selfhost_compile_main(arguments[1:])
    if arguments and arguments[0] == "build":
        from .build_cli import main as build_main
        return build_main(arguments[1:])
    if arguments and arguments[0] in {"syntax", "multisyntax"}:
        from .multisyntax import main as multisyntax_main
        return multisyntax_main(arguments[1:])
    parser = build_parser()
    args = parser.parse_args(arguments)
    try:
        program_arguments = json.loads(args.program_args_json)
        if not isinstance(program_arguments, list) or any(not isinstance(item, str) for item in program_arguments):
            raise ValueError("expected a JSON array containing only text values")
    except (json.JSONDecodeError, ValueError) as error:
        parser.error(f"--program-args-json: {error}")
    if program_arguments and not args.source:
        parser.error("--program-args-json requires a Reaper source file")
    if args.allow_fallback and args.backend != "auto":
        parser.error("--allow-fallback requires --backend=auto")
    if args.language_capabilities or args.language_capability is not None:
        if args.language_capabilities and args.language_capability is not None:
            parser.error("--language-capabilities and --language-capability are mutually exclusive")
        if any((
            args.source, args.audit_log, args.verify_audit_log, args.repl, args.check,
            args.evolve, args.module_graph, args.native, args.emit_c, args.backend,
        )):
            parser.error("language capability inspection cannot be combined with source execution, compilation or audit options")
        try:
            from .language_profile import (
                LanguageProfileError, capability_catalog, search_capabilities,
            )
            if args.language_capabilities:
                result = capability_catalog()
            else:
                matches = search_capabilities(args.language_capability)
                result = {
                    "query": args.language_capability,
                    "count": len(matches),
                    "results": matches,
                }
                if not matches:
                    print(f"reaper: no language capability matches {args.language_capability!r}", file=sys.stderr)
                    return 1
                if len(matches) == 1:
                    result["result"] = matches[0]
            print(json.dumps(result, ensure_ascii=False, indent=2))
            return 0
        except (LanguageProfileError, ValueError) as error:
            print(f"reaper: language capability profile unavailable: {error}", file=sys.stderr)
            return 2
    if args.target_info:
        if args.source or args.check or args.backend or args.native or args.emit_c:
            parser.error("--target-info cannot be combined with source execution or compilation")
        print(json.dumps(asdict(detect_target()), ensure_ascii=False, sort_keys=True, indent=2))
        return 0
    if args.syntax_only and not args.check:
        parser.error("--syntax-only requires --check")
    native_requested = args.emit_c is not None or args.native is not None
    if args.target != "host" and args.native is None:
        parser.error("--target requires --native")
    if args.cc is not None and args.native is None:
        parser.error("--cc requires --native")
    if args.optimization != "2" and args.native is None:
        parser.error("--optimization requires --native")
    if args.cache_dir is not None and args.native is None:
        parser.error("--cache-dir requires --native")
    if (args.include_dir or args.library_dir or args.link_library) and args.native is None:
        parser.error("--include-dir, --library-dir and --link-library require --native")
    if native_requested:
        conflicting_mode = any((
            args.check, args.repl, args.evolve, args.audit_log, args.verify_audit_log,
            args.module_graph, args.catalog, args.catalog_group is not None,
            args.catalog_token is not None, args.frameworks, args.framework_info is not None,
            args.framework_search is not None, args.products, args.product_info is not None,
            args.plugins, args.plugin_info is not None, args.run_plugin is not None,
            args.operators, args.operators_json,
            args.systems, args.systems_languages, args.language_profile is not None,
            args.available_languages, args.systems_json, args.systems_architectures,
            args.architecture_profile is not None, args.available_architectures,
            args.architectures_json, args.systems_ecosystems, args.ecosystem_profile is not None,
            args.ecosystem_category is not None, args.ecosystem is not None, args.available_ecosystems,
            args.ecosystems_json, args.target_info, args.backend is not None, args.allow_fallback,
            args.profile, args.engine != "treewalk",
            args.allow_native_ffi,
        ))
        if conflicting_mode:
            parser.error("native compilation cannot be combined with other execution, inspection, audit, or FFI modes")
        if not args.source:
            parser.error("--emit-c and --native require a Reaper source file")
        if args.json and args.emit_c == "-":
            parser.error("--json cannot be combined with --emit-c -")
        try:
            from .native_compiler import build_executable, compile_source

            source_path = Path(args.source)
            source_text = source_path.read_text(encoding="utf-8")
            if args.emit_c is not None:
                generated = compile_source(source_text, str(source_path), syntax=args.syntax)
                if args.emit_c == "-":
                    sys.stdout.write(generated)
                else:
                    destination = Path(args.emit_c).expanduser().resolve()
                    if destination == source_path.resolve():
                        raise ValueError("C output must not overwrite its Reaper source file")
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    destination.write_text(generated, encoding="utf-8", newline="\n")
                    if args.json:
                        print(json.dumps({
                            "ok": True, "mode": "emit-c",
                            "file": str(source_path), "output": str(destination),
                        }, ensure_ascii=False))
                    else:
                        print(f"Reaper: native C17 source written to {destination}")
            else:
                executable = build_executable(
                    source_text,
                    args.native,
                    filename=str(source_path),
                    compiler=args.cc,
                    optimization=args.optimization,
                    cache_dir=args.cache_dir,
                    include_dirs=tuple(args.include_dir),
                    library_dirs=tuple(args.library_dir),
                    link_libraries=tuple(args.link_library),
                )
                artifact_format = "PE32+" if args.target == "windows-x64" else "host"
                if args.json:
                    print(json.dumps({
                        "ok": True, "mode": "native", "target": args.target,
                        "format": artifact_format,
                        "file": str(source_path), "executable": str(executable),
                    }, ensure_ascii=False))
                else:
                    if args.target == "windows-x64":
                        print(f"Reaper: Windows x64 PE32+ executable created at {executable}")
                    else:
                        print(f"Reaper: native host executable created at {executable}")
            return 0
        except (ReaperError, OSError, UnicodeError, ValueError, RuntimeError) as error:
            if args.json:
                print(json.dumps({
                    "ok": False,
                    "file": args.source,
                    "error": {"type": type(error).__name__, "message": str(error)},
                }, ensure_ascii=False))
            else:
                print(f"reaper: native compilation failed: {error}", file=sys.stderr)
            return 1
    if args.frameworks or args.framework_info or args.framework_search:
        if args.source or args.audit_log or args.verify_audit_log or args.repl or args.check or args.evolve or args.module_graph:
            parser.error("framework portfolio inspection cannot be combined with source execution or audit options")
        selected_modes = sum(bool(value) for value in (
            args.frameworks, args.framework_info, args.framework_search,
        ))
        if selected_modes != 1:
            parser.error("--frameworks, --framework-info and --framework-search are mutually exclusive")
        portfolio_path = Path(__file__).resolve().parent.parent / "frameworks" / "portfolio.v1.json"
        try:
            portfolio = json.loads(portfolio_path.read_text(encoding="utf-8"))
            if portfolio.get("schema") != "reaper.framework-portfolio.v1":
                raise ValueError("unsupported framework portfolio schema")
            module_records = []
            for group in portfolio.get("groups", []):
                for item in group.get("items", []):
                    module_records.append({
                        "record_type": "framework",
                        "group_id": group.get("id"),
                        "group_name": group.get("name"),
                        **item,
                    })
            integration_records = [
                {"record_type": "integration_surface", **item}
                for item in portfolio.get("integration_surfaces", [])
            ]
            external_framework_records = []
            for surface in portfolio.get("integration_surfaces", []):
                for member in surface.get("members", []):
                    external_framework_records.append({
                        "record_type": "adjacent_framework",
                        "collection_id": surface.get("id"),
                        "collection_name": surface.get("name"),
                        "collection_status": surface.get("status"),
                        "collection_branch": surface.get("branch"),
                        **member,
                    })
            records = module_records + external_framework_records + integration_records
            if args.framework_info is not None:
                query = args.framework_info.casefold()
                matches = [
                    item for item in records
                    if item.get("id", "").casefold() == query
                    or item.get("name", "").casefold() == query
                ]
                if not matches:
                    print(f"reaper: framework not found: {args.framework_info}", file=sys.stderr)
                    return 1
                result = matches[0] if len(matches) == 1 else {"matches": matches}
            elif args.framework_search is not None:
                query = args.framework_search.casefold().strip()
                if not query:
                    parser.error("--framework-search requires a non-empty query")
                matches = [
                    item for item in records
                    if query in json.dumps(item, ensure_ascii=False).casefold()
                ]
                result = {
                    "query": args.framework_search,
                    "count": len(matches),
                    "results": matches,
                }
            else:
                result = {
                    "schema": portfolio["schema"],
                    "version": portfolio["version"],
                    "language": portfolio["language"],
                    "canonical_runtime": portfolio["canonical_runtime"],
                    "scale_policy": portfolio["scale_policy"],
                    "module_count": len(module_records),
                    "integration_surface_count": len(integration_records),
                    "external_framework_count": len(external_framework_records),
                    "total_discoverable_entries": len(records),
                    "groups": portfolio["groups"],
                    "integration_surfaces": integration_records,
                }
        except (OSError, UnicodeError, json.JSONDecodeError, ValueError, KeyError) as error:
            print(f"reaper: framework portfolio unavailable: {error}", file=sys.stderr)
            return 2
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    if args.plugins or args.plugin_info or args.run_plugin:
        from .plugins import PluginError, PluginManager
        if args.source or args.audit_log or args.verify_audit_log:
            parser.error("plugin host commands cannot be combined with a source or audit-log option")
        if sum(bool(value) for value in (args.plugins, args.plugin_info, args.run_plugin)) != 1:
            parser.error("--plugins, --plugin-info and --run-plugin are mutually exclusive")
        manager = PluginManager(plugin_dirs=args.plugin_dir)
        try:
            if args.trust_plugin and not args.run_plugin:
                raise PluginError("--trust-plugin is only valid with --run-plugin")
            if args.plugin_info:
                selected = manager.get_plugin(args.plugin_info)
                from dataclasses import asdict
                result = asdict(selected)
                result["enabled"] = manager.is_enabled(selected.plugin_id)
                result["host"] = "reaper-python"
                result["status"] = "enabled" if result["enabled"] else "disabled"
            elif args.run_plugin:
                plugin_arguments = json.loads(args.plugin_args)
                if not isinstance(plugin_arguments, dict):
                    raise PluginError("--plugin-args must decode to a JSON object")
                selected = manager.get_plugin(args.run_plugin)
                if selected.source == "external":
                    if args.trust_plugin:
                        manager.set_enabled(selected.plugin_id, True)
                    manager.load(selected.plugin_id, trusted=args.trust_plugin)
                result = {"plugin": selected.plugin_id,
                          "result": manager.run(args.run_plugin, **plugin_arguments)}
            else:
                result = {"count": len(manager.list_plugins()), "plugins": manager.list_plugins(),
                          "discovery_errors": manager.discovery_errors}
        except (PluginError, ProductError, json.JSONDecodeError, TypeError) as error:
            print(f"reaper: plugin host failed: {error}", file=sys.stderr)
            return 2
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    if args.products or args.product_info:
        if args.source or args.audit_log or args.verify_audit_log:
            parser.error("product registry inspection cannot be combined with a source or audit-log option")
        if args.products and args.product_info:
            parser.error("--products and --product-info are mutually exclusive")
        if args.product_info:
            try:
                from dataclasses import asdict
                result = asdict(get_product(args.product_info))
            except ProductError as error:
                print(f"reaper: {error}", file=sys.stderr)
                return 2
        else:
            result = {"count": len(list_products()), "products": list_products()}
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    if args.module_graph:
        if not args.source:
            parser.error("--module-graph requires a .rpr entry file")
        try:
            graph = ModuleLoader(Interpreter()).scan(str(Path(args.source)), syntax=args.syntax)
        except (OSError, UnicodeError, ReaperError, ValueError) as error:
            print(f"reaper: module graph failed: {error}", file=sys.stderr)
            return 1
        print(json.dumps(graph, ensure_ascii=False, indent=2))
        return 0
    if args.catalog or args.catalog_group is not None or args.catalog_token is not None:
        if args.source or args.audit_log or args.verify_audit_log:
            parser.error("catalogue inspection cannot be combined with a source or audit-log option")
        if args.catalog_token is not None:
            if args.catalog or args.catalog_group is not None:
                parser.error("--catalog-token cannot be combined with --catalog or --catalog-group")
            entry = token_info(args.catalog_token)
            if entry is None:
                print(f"reaper: unknown catalogue token {args.catalog_token!r}", file=sys.stderr)
                return 1
            print(json.dumps(entry, ensure_ascii=False, indent=2))
            return 0
        if not args.catalog:
            parser.error("--catalog-group requires --catalog")
        print(json.dumps({"summary": catalog_summary(), "tokens": token_catalog(args.catalog_group)}, ensure_ascii=False, indent=2))
        return 0
    if args.repl:
        if args.source or args.check or args.evolve:
            parser.error("--repl cannot be combined with a source, --check or --evolve")
        if args.json:
            parser.error("--repl does not support --json")
        return _repl(
            capsule_root=args.capsule_root,
            max_capsule_bytes=args.capsule_max_bytes,
            max_capsule_snapshots=args.capsule_snapshots,
            program_arguments=program_arguments,
        )
    if args.verify_audit_log:
        if args.source or args.audit_log:
            parser.error("--verify-audit-log cannot be combined with a source or --audit-log")
        try:
            summary = verify_audit_log(args.verify_audit_log)
        except AuditLogError as error:
            print(f"reaper: audit verification failed: {error}", file=sys.stderr)
            return 1
        print(f"Audit log valid: {summary.records} record(s); head={summary.last_hash}")
        return 0
    if args.operators or args.operators_json:
        entries = operator_catalog()
        if args.operators_json:
            print(json.dumps([entry.to_dict() for entry in entries], ensure_ascii=False, indent=2))
        else:
            print("ID    GLYPH   FAMILY       STATUS       NAME")
            for entry in entries:
                print(f"{entry.id:03d}   {entry.glyph:<5}   {entry.family:<12} {entry.status:<12} {entry.name}")
        return 0
    if args.systems:
        print(format_tracks())
        return 0
    if args.systems_languages or args.language_profile or args.available_languages or args.systems_json:
        matrix_args = ["--profile", args.language_profile or "reaper"]
        if args.available_languages:
            matrix_args.append("--available-only")
        if args.systems_json:
            matrix_args.append("--json")
        return systems_languages_main(matrix_args)
    if args.systems_architectures or args.architecture_profile or args.available_architectures or args.architectures_json:
        matrix_args = []
        if args.architecture_profile:
            matrix_args.extend(["--profile", args.architecture_profile])
        if args.available_architectures:
            matrix_args.append("--available-only")
        if args.architectures_json:
            matrix_args.append("--json")
        return systems_architectures_main(matrix_args)
    if (args.systems_ecosystems or args.ecosystem_profile or args.ecosystem_category
            or args.ecosystem or args.available_ecosystems or args.ecosystems_json):
        matrix_args = []
        if args.ecosystem_profile:
            matrix_args.extend(["--profile", args.ecosystem_profile])
        if args.ecosystem_category:
            matrix_args.extend(["--category", args.ecosystem_category])
        if args.ecosystem:
            matrix_args.extend(["--target", args.ecosystem])
        if args.available_ecosystems:
            matrix_args.append("--available-only")
        if args.ecosystems_json:
            matrix_args.append("--json")
        return systems_ecosystems_main(matrix_args)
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
    if args.capsule_max_bytes < 256:
        parser.error("--capsule-max-bytes must be at least 256")
    if args.capsule_snapshots < 2:
        parser.error("--capsule-snapshots must be at least 2")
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
                if args.syntax_only:
                    parse(source, str(path), syntax=args.syntax)
                    checked = None
                else:
                    from .typecheck import check_source

                    checked = check_source(source, str(path), syntax=args.syntax)
            except ReaperError as error:
                if audit:
                    audit.record("syntax_check_failed", error_type=type(error).__name__)
                raise

            diagnostics = (
                [] if checked is None
                else [item.as_dict() for item in checked.diagnostics]
            )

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

        backend_fallback: dict[str, str] | None = None
        if args.backend in {"native", "auto"}:
            from .native_compiler import (
                NativeCompileError, NativeToolchainError, build_executable, compile_source,
            )

            try:
                # Separate subset rejection from a real C toolchain failure. Only
                # subset rejection may use the explicitly authorized Python fallback.
                compile_source(source, str(path), syntax=args.syntax)
            except NativeCompileError as error:
                if args.backend != "auto" or not args.allow_fallback:
                    if args.json:
                        print(json.dumps({
                            "ok": False, "requested_backend": args.backend,
                            "error": {"type": type(error).__name__, "message": str(error)},
                        }, ensure_ascii=False))
                    else:
                        suffix = "; pass --allow-fallback to opt into Python execution" if args.backend == "auto" else ""
                        print(f"reaper: native backend does not support this source: {error}{suffix}", file=sys.stderr)
                    return 1
                backend_fallback = {
                    "from": "native", "to": "py",
                    "reason": str(error),
                }
            else:
                try:
                    with tempfile.TemporaryDirectory(prefix="reaper-auto-native-") as folder:
                        executable_path = Path(folder) / ("program.exe" if sys.platform == "win32" else "program")
                        executable = build_executable(
                            source, executable_path, filename=str(path),
                            compiler=args.cc, optimization=args.optimization,
                            syntax=args.syntax,
                        )
                        completed = subprocess.run(
                            [str(executable)], capture_output=True, text=True,
                            encoding="utf-8", errors="replace", timeout=120,
                            check=False,
                        )
                except (NativeToolchainError, OSError, subprocess.TimeoutExpired, ValueError) as error:
                    message = f"C compiler failed or native build could not complete: {error}"
                    if args.json:
                        print(json.dumps({
                            "ok": False, "requested_backend": args.backend,
                            "error": {"type": type(error).__name__, "message": message},
                        }, ensure_ascii=False))
                    else:
                        print(f"reaper: {message}", file=sys.stderr)
                    return 1
                if completed.returncode != 0:
                    if completed.stderr:
                        sys.stderr.write(completed.stderr)
                    if args.json:
                        print(json.dumps({
                            "ok": False, "requested_backend": args.backend,
                            "backend": "native", "exit_code": completed.returncode,
                            "output": completed.stdout.splitlines(),
                            "error": {"type": "NativeRuntimeError", "message": "native program exited unsuccessfully"},
                        }, ensure_ascii=False))
                    return completed.returncode or 1
                if args.json:
                    print(json.dumps({
                        "ok": True, "requested_backend": args.backend,
                        "backend": "native", "output": completed.stdout.splitlines(),
                        "fallback": None,
                    }, ensure_ascii=False))
                else:
                    sys.stdout.write(completed.stdout)
                return 0

        def emit(line: str) -> None:
            output_lines.append(str(line))
            if not args.json:
                print(line)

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
            capsule_root=args.capsule_root,
            max_capsule_bytes=args.capsule_max_bytes,
            max_capsule_snapshots=args.capsule_snapshots,
        )
        try:
            program_result = interpreter.run(source, str(path), engine=args.engine, syntax=args.syntax)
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
            report = {
                "ok": True,
                "file": str(path),
                "output": output_lines,
                "profile": profile_data if args.profile else None,
            }
            if args.backend is not None:
                report["requested_backend"] = args.backend
                report["backend"] = "py"
            if backend_fallback is not None:
                report["fallback"] = backend_fallback
            print(json.dumps(report, ensure_ascii=False))
        elif args.profile and profile_data is not None:
            print(
                f"Reaper profile: {profile_data['elapsed_seconds']:.9f}s; "
                f"{profile_data['steps']} execution steps",
                file=sys.stderr,
            )
        if type(program_result) is int and 0 <= program_result <= 255:
            return program_result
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



def _repl(
    *,
    capsule_root: str | None = None,
    max_capsule_bytes: int = 8 * 1024 * 1024,
    max_capsule_snapshots: int = 16,
) -> int:
    """Run a persistent, line-oriented prompt over one complete statement at a time."""
    interpreter = Interpreter(
        capsule_root=capsule_root,
        max_capsule_bytes=max_capsule_bytes,
        max_capsule_snapshots=max_capsule_snapshots,
    )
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
