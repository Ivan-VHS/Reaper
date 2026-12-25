"""Registry and bounded local services for Reaper's integrated product ecosystem.

All products are in-process capabilities of Reaper, not separate applications.
Registered services are invoked explicitly; workflow side effects require their
own approval contract and never execute arbitrary project code or shell commands.
"""
from __future__ import annotations

import argparse
import ast
from collections import defaultdict, deque
import hashlib
import json
import math
import re
from collections import defaultdict, deque
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any


@dataclass(frozen=True)
class ProductSpec:
    name: str
    domain: str
    purpose: str
    capabilities: tuple[str, ...]
    primary_service: str


PRODUCTS: tuple[ProductSpec, ...] = (
    ProductSpec("Operandu", "Data & logic", "Typed values, expressions and transformations.", ("value validation", "schema inspection", "expression metadata"), "inspect_value"),
    ProductSpec("Dropaul", "Actions & workflows", "Approved deterministic orchestration of registered Reaper product operations.", ("workflow graph validation", "dependency ordering", "registered-operation execution", "failure and skip reporting"), "plan_workflow"),
    ProductSpec("Zdoro", "Integrity & diagnostics", "Workspace health, consistency and diagnostic reporting.", ("workspace inspection", "missing-file detection", "integrity summary"), "inspect_workspace"),
    ProductSpec("Pyemont", "Development", "Project structure, source inventory and module construction support.", ("source inventory", "module discovery", "project manifest"), "inspect_project"),
    ProductSpec("Dilly", "Interface & experience", "UI token and interface-contract consistency.", ("design token lint", "label inventory", "theme contract checks"), "lint_design_tokens"),
    ProductSpec("Baplap", "Data infrastructure", "Local metadata indexing and deterministic data catalogs.", ("file catalog", "content fingerprints", "metadata index"), "index_files"),
    ProductSpec("Sretuo", "Quality engineering", "Test discovery and verification planning.", ("test discovery", "coverage target inventory", "test plan"), "plan_tests"),
    ProductSpec("Kali", "Security", "Unified Java/Reaper BAV source and repository security scan.", ("66-rule Beelzebul policy scan", "Java-specific SAST", "credential redaction", "unified verdict report"), "scan_security"),
    ProductSpec("Zalam", "Connectivity", "Versioned internal API and integration contract inspection.", ("contract validation", "integration inventory", "schema checks"), "inspect_contracts"),
    ProductSpec("Liur", "Runtime resources", "Bounded source and process resource observations.", ("source size metrics", "resource budget report", "runtime metadata"), "measure_resources"),
    ProductSpec("Keel Koh", "Knowledge", "Searchable documentation index and cross-reference inventory.", ("documentation index", "heading extraction", "link inventory"), "index_knowledge"),
    ProductSpec("Vorof", "Reverse engineering", "Static reconstruction of source structure without execution.", ("AST inventory", "symbol discovery", "dependency outline"), "inspect_structure"),
    ProductSpec("Vprof", "Profiling & metrics", "Static complexity and code-shape metrics.", ("AST metrics", "complexity estimates", "module comparison"), "profile_source"),
    ProductSpec("Profe", "Engineering standards", "Repository conventions and baseline engineering lint.", ("source convention checks", "documentation checks", "policy inventory"), "check_standards"),
    ProductSpec("Prossee", "Project planning", "Milestones, task dependencies and release planning.", ("task graph validation", "milestone planning", "critical path estimate"), "plan_project"),
    ProductSpec("Vprossee", "Verification & validation", "Traceable requirements and evidence completeness.", ("evidence matrix", "acceptance checks", "verification report"), "verify_evidence"),
    ProductSpec("Professiya", "Learning", "Structured learning paths grounded in repository documentation.", ("learning paths", "topic map", "progress checklist"), "learning_paths"),
    ProductSpec("Profevo", "Evolution", "Migration and deprecation planning with compatibility awareness.", ("deprecation inventory", "migration plan", "change impact outline"), "plan_evolution"),
)

_BY_NAME = {item.name.casefold(): item for item in PRODUCTS}
MAX_INDEX_FILES = 20_000
MAX_FILE_BYTES = 2 * 1024 * 1024
MAX_TOTAL_BYTES = 50 * 1024 * 1024


class ProductError(ValueError):
    """Invalid product request or unsafe input."""


def list_products() -> list[dict[str, Any]]:
    return [asdict(item) for item in PRODUCTS]


def get_product(name: str) -> ProductSpec:
    try:
        return _BY_NAME[name.strip().casefold()]
    except (AttributeError, KeyError) as error:
        raise ProductError(f"unknown Reaper internal product: {name!r}") from error


def _root(path: str | Path) -> Path:
    root = Path(path).expanduser().resolve()
    if not root.is_dir():
        raise ProductError(f"project directory does not exist: {root}")
    return root


def _files(root: Path, suffixes: tuple[str, ...] | None = None) -> list[Path]:
    ignored = {".git", ".venv", "venv", "__pycache__", "build", "dist", ".tox"}
    result = []
    for path in root.rglob("*"):
        if any(part in ignored for part in path.parts):
            continue
        if not path.is_symlink() and path.is_file() and (suffixes is None or path.suffix.lower() in suffixes):
            result.append(path)
            if len(result) > MAX_INDEX_FILES:
                raise ProductError(f"workspace exceeds {MAX_INDEX_FILES} indexed files")
    return sorted(result)


def inspect_value(value: Any, *, max_depth: int = 32, max_items: int = 100_000) -> dict[str, Any]:
    """Describe JSON-like data without evaluating expressions or invoking repr hooks."""
    count = 0
    def walk(item: Any, depth: int) -> dict[str, Any]:
        nonlocal count
        count += 1
        if count > max_items:
            raise ProductError(f"value exceeds {max_items} inspected items")
        if depth > max_depth:
            raise ProductError(f"value exceeds maximum nesting depth {max_depth}")
        if item is None or isinstance(item, (bool, int, float, str)):
            if isinstance(item, str) and len(item) > 1_000_000:
                raise ProductError("string exceeds 1000000 characters")
            if isinstance(item, float) and not math.isfinite(item):
                raise ProductError("non-finite numbers are not supported")
            return {"type": type(item).__name__, "value": item if isinstance(item, (str, bool, int, float)) or item is None else None}
        if isinstance(item, list):
            return {"type": "list", "length": len(item), "items": [walk(child, depth + 1) for child in item]}
        if isinstance(item, tuple):
            return {"type": "tuple", "length": len(item), "items": [walk(child, depth + 1) for child in item]}
        if isinstance(item, dict):
            if not all(isinstance(key, str) for key in item):
                raise ProductError("mapping keys must be strings")
            return {"type": "mapping", "length": len(item), "items": {key: walk(child, depth + 1) for key, child in item.items()}}
        raise ProductError(f"unsupported value type: {type(item).__name__}")
    return walk(value, 0)


def plan_workflow(
    steps: list[dict[str, Any]],
    *,
    execute: bool = False,
    approval: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """Plan a workflow or execute its registered Reaper product operations.

    Execution is opt-in, serial and limited to run_product's first-party
    operation registry. No arbitrary callbacks, imports or shell commands run.
    """
    if not isinstance(steps, list) or len(steps) > 10_000:
        raise ProductError("workflow must be a list of at most 10000 steps")
    if not isinstance(execute, bool):
        raise ProductError("execute must be a boolean")
    by_id: dict[str, dict[str, Any]] = {}
    for step in steps:
        if not isinstance(step, dict):
            raise ProductError("each workflow step must be an object")
        step_id = step.get("id")
        deps = step.get("depends_on", [])
        if not isinstance(step_id, str) or not re.fullmatch(r"[A-Za-z0-9_.-]{1,100}", step_id):
            raise ProductError(f"invalid workflow step id: {step_id!r}")
        if step_id in by_id:
            raise ProductError(f"duplicate workflow step id: {step_id}")
        if not isinstance(deps, list) or not all(isinstance(dep, str) for dep in deps):
            raise ProductError(f"depends_on for {step_id} must be a string list")
        if len(set(deps)) != len(deps):
            raise ProductError(f"depends_on for {step_id} contains duplicates")
        by_id[step_id] = step
    incoming = {key: set(step.get("depends_on", [])) for key, step in by_id.items()}
    for key, deps in incoming.items():
        missing = deps - by_id.keys()
        if missing:
            raise ProductError(f"{key} depends on unknown step(s): {', '.join(sorted(missing))}")
        if key in deps:
            raise ProductError(f"{key} cannot depend on itself")
    ready = deque(sorted(key for key, deps in incoming.items() if not deps))
    order: list[str] = []
    while ready:
        current = ready.popleft()
        order.append(current)
        for candidate in sorted(incoming):
            if current in incoming[candidate]:
                incoming[candidate].remove(current)
                if not incoming[candidate] and candidate not in order and candidate not in ready:
                    ready.append(candidate)
    if len(order) != len(by_id):
        cyclic = sorted(key for key, deps in incoming.items() if deps)
        raise ProductError(f"workflow contains a dependency cycle: {', '.join(cyclic)}")

    result: dict[str, Any] = {
        "valid": True,
        "dry_run": not execute,
        "step_count": len(order),
        "execution_order": order,
        "execution_performed": False,
    }
    if not execute:
        return result
    if len(order) > 256:
        raise ProductError("executable workflows are limited to 256 steps")
    if not isinstance(approval, dict) or set(approval) != {"approved", "scope", "acknowledged_risks"}:
        raise ProductError("execution requires an exact approval object")
    if approval.get("approved") is not True or approval.get("acknowledged_risks") is not True:
        raise ProductError("explicit workflow approval and risk acknowledgement are required")
    if approval.get("scope") != "registered-product-operations":
        raise ProductError("approval.scope must be registered-product-operations")

    outputs: dict[str, Any] = {}
    execution: list[dict[str, Any]] = []
    for position, step_id in enumerate(order):
        step = by_id[step_id]
        product = step.get("product")
        operation = step.get("operation")
        payload = step.get("payload", {})
        if not isinstance(product, str) or not product.strip():
            raise ProductError(f"workflow step {step_id} requires a product name")
        if product.casefold() == "dropaul":
            raise ProductError("Dropaul cannot recursively execute itself")
        if not isinstance(operation, str) or not operation.strip():
            raise ProductError(f"workflow step {step_id} requires an operation")
        if not isinstance(payload, dict):
            raise ProductError(f"workflow step {step_id} payload must be an object")
        try:
            output = run_product(product, operation, **payload)
        except Exception as error:
            execution.append({
                "step_id": step_id,
                "product": product,
                "operation": operation,
                "status": "failed",
                "error_type": type(error).__name__,
                "error": str(error)[:1024],
            })
            execution.extend(
                {"step_id": pending, "status": "skipped", "reason": "prior_step_failed"}
                for pending in order[position + 1:]
            )
            result.update({
                "status": "failed",
                "execution_performed": True,
                "completed_count": len(outputs),
                "execution": execution,
                "results": outputs,
            })
            return result
        outputs[step_id] = output
        execution.append({
            "step_id": step_id,
            "product": product,
            "operation": operation,
            "status": "passed",
            "result": output,
        })
    result.update({
        "status": "passed",
        "execution_performed": True,
        "completed_count": len(outputs),
        "execution": execution,
        "results": outputs,
        "execution_policy": {
            "dispatch": "registered-Reaper-product-operations-only",
            "arbitrary_callbacks": False,
            "shell_commands": False,
            "recursive_dropaul": False,
        },
    })
    return result


def inspect_workspace(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    required = ("README.md", "pyproject.toml", "tests")
    missing = [name for name in required if not (root / name).exists()]
    return {"root": str(root), "python_files": len(_files(root, (".py",))), "test_files": len(_files(root / "tests", (".py",))) if (root / "tests").is_dir() else 0, "missing_baseline": missing, "healthy_baseline": not missing}


def inspect_project(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    files = _files(root, (".py", ".c", ".h", ".rpr", ".json", ".toml"))
    return {"root": str(root), "file_count": len(files), "by_extension": {ext or "[no extension]": sum(p.suffix.lower() == ext for p in files) for ext in sorted({p.suffix.lower() for p in files})}, "top_level": sorted(p.name for p in root.iterdir())}


def lint_design_tokens(tokens: dict[str, str]) -> dict[str, Any]:
    if not isinstance(tokens, dict) or not all(isinstance(k, str) and isinstance(v, str) for k, v in tokens.items()):
        raise ProductError("design tokens must be a string-to-string mapping")
    duplicates: dict[str, list[str]] = defaultdict(list)
    for name, value in tokens.items():
        duplicates[value.casefold()].append(name)
    return {"token_count": len(tokens), "empty_tokens": sorted(k for k, v in tokens.items() if not v.strip()), "duplicate_values": [names for names in duplicates.values() if len(names) > 1]}


def _read_bounded(file: Path) -> bytes:
    size = file.stat().st_size
    if size > MAX_FILE_BYTES:
        raise ProductError(f"file exceeds {MAX_FILE_BYTES} byte inspection limit: {file.name}")
    return file.read_bytes()


def index_files(path: str | Path, *, suffixes: tuple[str, ...] = (".py", ".md", ".json", ".toml", ".rpr")) -> dict[str, Any]:
    root = _root(path)
    entries = []
    total_bytes = 0
    for file in _files(root, suffixes):
        content = _read_bounded(file)
        total_bytes += len(content)
        if total_bytes > MAX_TOTAL_BYTES:
            raise ProductError(f"index exceeds {MAX_TOTAL_BYTES} total bytes")
        digest = hashlib.sha256(content).hexdigest()
        entries.append({"path": file.relative_to(root).as_posix(), "size_bytes": len(content), "sha256": digest})
    return {"root": str(root), "count": len(entries), "entries": entries}


def plan_tests(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    tests = _files(root / "tests", (".py",)) if (root / "tests").is_dir() else []
    names = [p.relative_to(root).as_posix() for p in tests if p.name.startswith("test_")]
    return {"discovered": len(names), "tests": names, "recommendation": "Add focused regression tests for every changed public behavior."}


_SECRET_PATTERNS = (
    ("private-key", re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----")),
    ("token-assignment", re.compile(r"(?i)\b(?:api[_-]?key|access[_-]?token|client[_-]?secret)\s*[:=]\s*['\"][^'\"]{12,}")),
)


def scan_security(path: str | Path) -> dict[str, Any]:
    """Run the unified Java/Reaper BAV pipeline for the Kali security product."""
    root = _root(path)
    from .bav import scan as scan_bav

    return scan_bav(root)

def inspect_contracts(contracts: list[dict[str, Any]]) -> dict[str, Any]:
    if not isinstance(contracts, list):
        raise ProductError("contracts must be a list")
    seen: set[str] = set()
    issues = []
    for index, item in enumerate(contracts):
        if not isinstance(item, dict):
            issues.append({"index": index, "issue": "contract is not an object"})
            continue
        name, version = item.get("name"), item.get("version")
        if not isinstance(name, str) or not name.strip():
            issues.append({"index": index, "issue": "missing contract name"})
        elif name in seen:
            issues.append({"index": index, "issue": f"duplicate contract name: {name}"})
        else:
            seen.add(name)
        if not isinstance(version, str) or not re.fullmatch(r"\d+\.\d+(?:\.\d+)?", version):
            issues.append({"index": index, "issue": "version must be semantic numeric form"})
    return {"contract_count": len(contracts), "valid": not issues, "issues": issues}


def measure_resources(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    files = _files(root)
    return {"file_count": len(files), "total_bytes": sum(p.stat().st_size for p in files), "largest_files": [{"path": p.relative_to(root).as_posix(), "bytes": p.stat().st_size} for p in sorted(files, key=lambda p: (-p.stat().st_size, p.as_posix()))[:10]], "note": "Repository snapshot metrics; not live process telemetry."}


def index_knowledge(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    docs = _files(root, (".md",))
    entries = []
    for file in docs:
        text = _read_bounded(file).decode("utf-8", errors="replace")
        entries.append({"path": file.relative_to(root).as_posix(), "title": next((line.lstrip("# ").strip() for line in text.splitlines() if line.startswith("#")), file.stem), "headings": [line.strip("# ").strip() for line in text.splitlines() if line.startswith("#")], "links": len(re.findall(r"\[[^\]]+\]\([^)]+\)", text))})
    return {"document_count": len(entries), "documents": entries}


def inspect_structure(source: str) -> dict[str, Any]:
    try:
        tree = ast.parse(source)
    except SyntaxError as error:
        raise ProductError(f"source parse failed: {error}") from error
    symbols = []
    imports = []
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
            symbols.append({"kind": type(node).__name__, "name": node.name, "line": node.lineno})
        elif isinstance(node, ast.Import):
            imports.extend(alias.name for alias in node.names)
        elif isinstance(node, ast.ImportFrom) and node.module:
            imports.append(node.module)
    return {"symbols": sorted(symbols, key=lambda item: (item["line"], item["name"])), "imports": sorted(set(imports)), "node_count": sum(1 for _ in ast.walk(tree))}


def profile_source(source: str) -> dict[str, Any]:
    report = inspect_structure(source)
    tree = ast.parse(source)
    report.update({"lines": len(source.splitlines()), "functions": sum(isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef)) for n in ast.walk(tree)), "classes": sum(isinstance(n, ast.ClassDef) for n in ast.walk(tree)), "branches": sum(isinstance(n, (ast.If, ast.For, ast.AsyncFor, ast.While, ast.Try, ast.Match)) for n in ast.walk(tree))})
    return report


def check_standards(path: str | Path) -> dict[str, Any]:
    root = _root(path)
    findings = []
    for file in _files(root, (".py",)):
        try:
            source = _read_bounded(file).decode("utf-8")
            ast.parse(source)
        except (OSError, UnicodeError, SyntaxError) as error:
            findings.append({"path": file.relative_to(root).as_posix(), "issue": f"Python source is not parseable: {error}"})
    return {"python_files_checked": len(_files(root, (".py",))), "findings": findings, "passed": not findings}


def plan_project(tasks: list[dict[str, Any]]) -> dict[str, Any]:
    plan = plan_workflow(tasks)
    return {"task_count": plan["step_count"], "ordered_tasks": plan["execution_order"], "valid": plan["valid"], "dry_run": True}


def verify_evidence(requirements: list[dict[str, Any]]) -> dict[str, Any]:
    if not isinstance(requirements, list):
        raise ProductError("requirements must be a list")
    rows = []
    for item in requirements:
        if not isinstance(item, dict) or not isinstance(item.get("id"), str):
            raise ProductError("each requirement needs a string id")
        evidence = item.get("evidence", [])
        if not isinstance(evidence, list) or not all(isinstance(value, str) and value.strip() for value in evidence):
            raise ProductError(f"evidence for {item['id']} must be a list of non-empty strings")
        rows.append({"id": item["id"], "verified": bool(evidence), "evidence_count": len(evidence)})
    return {"requirements": rows, "total": len(rows), "verified": sum(row["verified"] for row in rows), "complete": all(row["verified"] for row in rows)}


def learning_paths() -> dict[str, Any]:
    return {"paths": [{"name": "Language user", "topics": ["syntax", "values", "flow composition", "modules", "CLI"]}, {"name": "Runtime engineer", "topics": ["lexer", "parser", "interpreter", "Canonical IR", "VM", "quotas"]}, {"name": "Native contributor", "topics": ["C17 core", "AST ownership", "IR verification", "lowering", "CTest"]}, {"name": "Studio contributor", "topics": ["Tkinter workbench", "debugger", "themes", "accessibility", "UI tests"]}]}


def plan_evolution(changes: list[dict[str, Any]]) -> dict[str, Any]:
    if not isinstance(changes, list):
        raise ProductError("changes must be a list")
    normalized = []
    for item in changes:
        if not isinstance(item, dict) or not isinstance(item.get("component"), str):
            raise ProductError("each change needs a component")
        normalized.append({"component": item["component"], "breaking": bool(item.get("breaking", False)), "migration_required": bool(item.get("breaking", False)), "status": "proposal"})
    return {"changes": normalized, "requires_compatibility_review": any(item["breaking"] for item in normalized), "automatic_mutation": False}


def run_product(name: str, operation: str, **kwargs: Any) -> Any:
    """Dispatch a named, explicitly supported local operation."""
    get_product(name)
    handlers: dict[tuple[str, str], Any] = {
        ("Operandu", "inspect_value"): inspect_value,
        ("Dropaul", "plan_workflow"): plan_workflow,
        ("Zdoro", "inspect_workspace"): inspect_workspace,
        ("Pyemont", "inspect_project"): inspect_project,
        ("Dilly", "lint_design_tokens"): lint_design_tokens,
        ("Baplap", "index_files"): index_files,
        ("Sretuo", "plan_tests"): plan_tests,
        ("Kali", "scan_security"): scan_security,
        ("Zalam", "inspect_contracts"): inspect_contracts,
        ("Liur", "measure_resources"): measure_resources,
        ("Keel Koh", "index_knowledge"): index_knowledge,
        ("Vorof", "inspect_structure"): inspect_structure,
        ("Vprof", "profile_source"): profile_source,
        ("Profe", "check_standards"): check_standards,
        ("Prossee", "plan_project"): plan_project,
        ("Vprossee", "verify_evidence"): verify_evidence,
        ("Professiya", "learning_paths"): learning_paths,
        ("Profevo", "plan_evolution"): plan_evolution,
    }
    handler = handlers.get((get_product(name).name, operation))
    if handler is None:
        raise ProductError(f"unsupported operation {operation!r} for {name}")
    return handler(**kwargs)


def main(argv: list[str] | None = None) -> int:
    """Inspect the ecosystem or run one explicitly supported, read-only service."""
    parser = argparse.ArgumentParser(description="Reaper internal product ecosystem")
    commands = parser.add_mutually_exclusive_group(required=True)
    commands.add_argument("--list", action="store_true", help="list all 18 products")
    commands.add_argument("--describe", metavar="PRODUCT", help="show one product contract")
    commands.add_argument("--run", nargs=2, metavar=("PRODUCT", "OPERATION"), help="run a supported local service")
    parser.add_argument("--input", default="{}", help="JSON object passed to the selected service")
    args = parser.parse_args(argv)
    try:
        if args.list:
            output = list_products()
        elif args.describe:
            output = asdict(get_product(args.describe))
        else:
            payload = json.loads(args.input)
            if not isinstance(payload, dict):
                raise ProductError("--input must decode to a JSON object")
            output = run_product(args.run[0], args.run[1], **payload)
        print(json.dumps(output, ensure_ascii=False, indent=2, sort_keys=True, default=str))
        return 0
    except (ProductError, TypeError, ValueError, OSError) as error:
        print(json.dumps({"error": str(error)}, ensure_ascii=False), file=__import__("sys").stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
