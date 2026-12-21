"""Evidence-driven product portfolio backend.

Reaper owns the canonical assessment and pricing rules in
backend/product_portfolio.v1.rpr. This module is a bounded host adapter:
it reads local manifests, normalizes them, exposes a loopback-only HTTP API,
and never executes code from inspected repositories.
"""
from __future__ import annotations

import argparse
import ipaddress
import json
import math
import socket
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import unquote, urlsplit

from .runtime import Interpreter


SCHEMA = "reaper.product-portfolio-report/v1"
ENGINE_PATH = Path(__file__).resolve().parent.parent / "backend" / "product_portfolio.v1.rpr"
MAX_MANIFEST_BYTES = 2 * 1024 * 1024
MAX_HTTP_BODY_BYTES = 16 * 1024
MAX_CANDIDATES = 256
GATE_IDS = (
    "market_validation",
    "pricing",
    "unit_economics",
    "licensing",
    "support",
    "distribution",
)
IGNORED_DIRS = {
    ".git", ".venv", "__pycache__", "node_modules", "build", "dist",
    "target", "vendor", "third_party", "cmake-build-debug",
    "cmake-build-release", "CMakeFiles",
}


class PortfolioError(ValueError):
    """Invalid portfolio input or unsupported backend operation."""


def _is_finite_number(value: Any) -> bool:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return False
    try:
        return math.isfinite(value)
    except OverflowError:
        return False


def _read_json(path: Path, root: Path) -> dict[str, Any] | None:
    if path.is_symlink() or not path.is_file():
        return None
    resolved_root = root.resolve()
    resolved_path = path.resolve()
    if resolved_root not in resolved_path.parents:
        raise PortfolioError(f"manifest escapes project root: {path.name}")
    size = resolved_path.stat().st_size
    if size > MAX_MANIFEST_BYTES:
        raise PortfolioError(f"manifest exceeds {MAX_MANIFEST_BYTES} bytes: {path.name}")
    try:
        value = json.loads(resolved_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise PortfolioError(f"cannot read {path.name}: {error}") from error
    if not isinstance(value, dict):
        raise PortfolioError(f"manifest root must be an object: {path.name}")
    return value


def _candidate_roots(workspace: Path) -> list[Path]:
    root = workspace.resolve(strict=True)
    if not root.is_dir():
        raise PortfolioError(f"workspace is not a directory: {root}")

    found: dict[str, Path] = {str(root): root}

    def add_children(parent: Path) -> None:
        if not parent.is_dir() or parent.is_symlink():
            return
        try:
            children = sorted(parent.iterdir(), key=lambda item: item.name.casefold())
        except OSError as error:
            raise PortfolioError(f"cannot inspect workspace directory {parent}: {error}") from error
        for child in children:
            if child.name in IGNORED_DIRS or child.is_symlink() or not child.is_dir():
                continue
            resolved = child.resolve()
            found[str(resolved)] = resolved
            if len(found) > MAX_CANDIDATES:
                raise PortfolioError(f"workspace candidate limit ({MAX_CANDIDATES}) exceeded")

    add_children(root)
    for name in ("projects", "ecosystem", "federation", "repositories"):
        add_children(root / name)

    candidates: list[Path] = []
    for candidate in found.values():
        if candidate.is_symlink() or not candidate.is_dir():
            continue
        markers = (
            "quality-commercial.v1.json",
            "market-development.v1.json",
            "project-hierarchy.v1.json",
            "project-contract.json",
        )
        has_profile = any((candidate / name).is_file() for name in markers)
        is_federation_root = (
            (candidate / "federation" / "repositories.v1.json").is_file()
            or (candidate / "ecosystem" / "registry.v1.json").is_file()
        )
        if has_profile or is_federation_root:
            candidates.append(candidate)

    return sorted(candidates, key=lambda item: str(item).casefold())


def _text(*values: Any, default: str = "") -> str:
    for value in values:
        if isinstance(value, str) and value.strip():
            return value.strip()
    return default


def _status(control: Any) -> str:
    if not isinstance(control, dict):
        return "not_assessed"
    value = control.get("status")
    return value if isinstance(value, str) and value else "not_assessed"


def _project_row(root: Path) -> list[Any]:
    quality = _read_json(root / "quality-commercial.v1.json", root)
    market = _read_json(root / "market-development.v1.json", root)
    hierarchy = _read_json(root / "project-hierarchy.v1.json", root)
    contract = _read_json(root / "project-contract.json", root)

    quality_project = quality.get("project", {}) if quality else {}
    market_project = market.get("project", {}) if market else {}
    product = market.get("product", {}) if market else {}
    contract_project = contract.get("project", {}) if contract else {}
    hierarchy_project = hierarchy.get("project", {}) if hierarchy else {}

    project_id = _text(
        quality_project.get("id"),
        market_project.get("id"),
        hierarchy_project.get("id"),
        contract_project.get("id"),
        default=root.name.casefold().replace("_", "-"),
    )
    name = _text(
        quality_project.get("name"),
        market_project.get("name"),
        contract_project.get("name"),
        hierarchy_project.get("name"),
        default=root.name,
    )
    repository = _text(
        market_project.get("repository"),
        contract_project.get("repository"),
        hierarchy_project.get("repository"),
        default=f"local/{root.name}",
    )
    category = _text(product.get("category"), default="Unclassified project")
    domain = _text(
        contract_project.get("domain"),
        quality_project.get("scope"),
        default=category,
    )
    summary = _text(
        product.get("summary"),
        quality_project.get("scope"),
        contract_project.get("summary"),
        contract_project.get("purpose"),
        default=f"Local project profile for {name}.",
    )

    criteria: list[list[str]] = []
    raw_criteria = quality.get("criteria", []) if quality else []
    if isinstance(raw_criteria, list):
        for item in raw_criteria:
            if not isinstance(item, dict):
                continue
            controls = item.get("controls", {})
            if not isinstance(controls, dict):
                controls = {}
            criteria.append([
                _text(item.get("id"), default="unnamed-criterion"),
                _text(item.get("intent"), default="No intent supplied."),
                _status(controls.get("quality")),
                _status(controls.get("execution")),
                _status(controls.get("commercial")),
            ])

    commercial_gates = market.get("commercial_gates", {}) if market else {}
    if not isinstance(commercial_gates, dict):
        commercial_gates = {}
    gates: list[list[str]] = []
    for gate_id in GATE_IDS:
        gate = commercial_gates.get(gate_id, {})
        if not isinstance(gate, dict):
            gate = {}
        gates.append([
            gate_id,
            _status(gate),
            _text(gate.get("notes"), default="No evidence note supplied."),
        ])

    sections: list[list[str]] = []
    roots = []
    if hierarchy:
        roots = hierarchy.get("directoryRoots", hierarchy.get("directory_roots", []))
    if isinstance(roots, list):
        for index, item in enumerate(roots, start=1):
            if not isinstance(item, dict):
                continue
            sections.append([
                f"{index:02d}",
                _text(item.get("path"), default=f"section-{index:02d}"),
                _text(item.get("purpose"), default="Project area; purpose not documented."),
            ])
    if not sections:
        sections = [["01", ".", "Repository root; decompose using the project-specific architecture."]]

    audiences: list[list[str]] = []
    raw_audiences = market.get("audiences", []) if market else []
    if isinstance(raw_audiences, list):
        for item in raw_audiences:
            if not isinstance(item, dict):
                continue
            audiences.append([
                _text(item.get("id"), default="general"),
                _text(item.get("audience"), default="Unspecified audience"),
                _text(item.get("need"), default="Need not yet evidenced."),
                _text(item.get("value"), default="Value proposition not yet evidenced."),
            ])

    proof_points = product.get("proof_points", []) if isinstance(product, dict) else []
    non_claims = product.get("non_claims", []) if isinstance(product, dict) else []
    proof_points = [value for value in proof_points if isinstance(value, str)] if isinstance(proof_points, list) else []
    non_claims = [value for value in non_claims if isinstance(value, str)] if isinstance(non_claims, list) else []

    return [
        project_id,
        name,
        repository,
        domain,
        category,
        summary,
        criteria,
        gates,
        sections,
        audiences,
        proof_points,
        non_claims,
        market is not None,
        quality is not None,
        str(root),
    ]


def discover_projects(workspace: str | Path) -> list[list[Any]]:
    root = Path(workspace).expanduser()
    if not root.exists():
        raise PortfolioError(f"workspace does not exist: {root}")
    rows = [_project_row(candidate) for candidate in _candidate_roots(root)]
    rows.sort(key=lambda row: (row[1].casefold(), row[0]))
    if not rows:
        raise PortfolioError(
            "no project profiles found; expected quality-commercial.v1.json, "
            "market-development.v1.json, project-hierarchy.v1.json or project-contract.json"
        )
    return rows


def _run_engine(rows: list[list[Any]], extra_source: str = "") -> Any:
    if not ENGINE_PATH.is_file():
        raise PortfolioError(f"Reaper portfolio engine is missing: {ENGINE_PATH}")
    source = ENGINE_PATH.read_text(encoding="utf-8")
    source += "\nmake portfolio_output := portfolio_assess(portfolio_input)\n"
    if extra_source:
        source += "\n" + extra_source + "\n"

    interpreter = Interpreter(
        output=lambda _line: None,
        max_steps=1_000_000,
        max_call_depth=128,
        max_collection_items=100_000,
        max_text_length=2_000_000,
    )
    interpreter.globals.define("portfolio_input", rows)
    interpreter.run(source, str(ENGINE_PATH), engine="treewalk")
    return interpreter.globals.get("portfolio_output")


def _assessment_dict(row: list[Any]) -> dict[str, Any]:
    return {
        "id": row[0],
        "name": row[1],
        "repository": row[2],
        "domain": row[3],
        "category": row[4],
        "summary": row[5],
        "scores": {
            "quality": row[6],
            "execution": row[7],
            "commercial_controls": row[8],
            "overall_maturity": row[9],
            "market_readiness": row[10],
        },
        "stage": row[11],
        "gaps": [
            {
                "kind": gap[0],
                "id": gap[1],
                "dimension_or_status": gap[2],
                "status": gap[3],
                "action": gap[4],
            }
            for gap in row[12]
        ],
        "sections": [
            {"number": section[0], "path": section[1], "purpose": section[2]}
            for section in row[13]
        ],
        "segments": [
            {"id": audience[0], "audience": audience[1], "need": audience[2], "value": audience[3]}
            for audience in row[14]
        ],
        "proof_points": row[15],
        "non_claims": row[16],
        "proposed_offers": [
            {"tier": tier[0], "eligibility": tier[1], "status": tier[2], "scope": tier[3]}
            for tier in row[17]
        ],
        "profiles": {
            "market_development": row[18],
            "quality_commercial": row[19],
        },
        "local_path": row[20],
    }


def build_report(workspace: str | Path) -> dict[str, Any]:
    inputs = discover_projects(workspace)
    results = _run_engine(inputs)
    if not isinstance(results, list) or len(results) != len(inputs):
        raise PortfolioError(
            "Reaper rejected the normalized project catalogue; check unique project IDs, "
            "repository identities and manifest shapes"
        )
    projects = [_assessment_dict(row) for row in results]
    count = len(projects)
    maturity = sum(float(item["scores"]["overall_maturity"]) for item in projects) / count
    market = sum(float(item["scores"]["market_readiness"]) for item in projects) / count
    stages: dict[str, int] = {}
    for item in projects:
        stages[item["stage"]] = stages.get(item["stage"], 0) + 1

    return {
        "schema": SCHEMA,
        "version": 1,
        "workspace": str(Path(workspace).expanduser().resolve()),
        "summary": {
            "project_count": count,
            "average_maturity_score": maturity,
            "average_market_readiness": market,
            "stage_counts": dict(sorted(stages.items())),
            "projects_with_quality_profiles": sum(1 for item in projects if item["profiles"]["quality_commercial"]),
            "projects_with_market_profiles": sum(1 for item in projects if item["profiles"]["market_development"]),
            "open_gap_count": sum(len(item["gaps"]) for item in projects),
        },
        "projects": projects,
        "financial_assumptions": {
            "prices_published": False,
            "revenue_claimed": False,
            "market_demand_claimed": False,
            "valuation_calculated": False,
            "note": "Readiness scores describe supplied evidence; they are not revenue, valuation or demand estimates.",
        },
    }


def get_project(workspace: str | Path, project_id: str) -> dict[str, Any]:
    report = build_report(workspace)
    for project in report["projects"]:
        if project["id"] == project_id:
            return project
    raise PortfolioError(f"project not found in workspace: {project_id}")


def calculate_target_price(unit_cost: float, target_gross_margin: float) -> dict[str, Any]:
    if not _is_finite_number(unit_cost):
        raise PortfolioError("unit_cost must be a finite number")
    if not _is_finite_number(target_gross_margin):
        raise PortfolioError("target_gross_margin must be a finite number")
    if unit_cost < 0:
        raise PortfolioError("unit_cost cannot be negative")
    if target_gross_margin < 0 or target_gross_margin >= 0.95:
        raise PortfolioError("target_gross_margin must be in [0, 0.95)")

    interpreter = Interpreter(output=lambda _line: None, max_steps=100_000)
    interpreter.globals.define("portfolio_input", [])
    interpreter.globals.define("unit_cost", unit_cost)
    interpreter.globals.define("target_gross_margin", target_gross_margin)
    source = ENGINE_PATH.read_text(encoding="utf-8")
    source += "\nmake portfolio_output := portfolio_assess(portfolio_input)\n"
    source += "make portfolio_price_output := portfolio_target_price(unit_cost, target_gross_margin)\n"
    interpreter.run(source, str(ENGINE_PATH), engine="treewalk")
    price = interpreter.globals.get("portfolio_price_output")
    if price is None or not _is_finite_number(price):
        raise PortfolioError("Reaper pricing engine rejected the supplied economics or exceeded finite numeric range")
    return {
        "basis": "unit-cost plus target gross margin",
        "unit_cost": unit_cost,
        "target_gross_margin": target_gross_margin,
        "cost_floor_price": price,
        "unit_contribution_before_fixed_costs": price - unit_cost,
        "market_price_recommendation": False,
        "note": "This is a cost-derived floor only; validate willingness to pay, taxes, fees and channel costs separately.",
    }


def calculate_unit_economics(
    unit_cost: float,
    fixed_costs: float,
    quantity: int,
    selling_price: float,
    channel_fee_rate: float = 0.0,
) -> dict[str, Any]:
    values = {
        "unit_cost": unit_cost,
        "fixed_costs": fixed_costs,
        "selling_price": selling_price,
        "channel_fee_rate": channel_fee_rate,
    }
    for name, value in values.items():
        if not _is_finite_number(value):
            raise PortfolioError(f"{name} must be a finite number")
    if isinstance(quantity, bool) or not isinstance(quantity, int):
        raise PortfolioError("quantity must be a positive integer")
    if unit_cost < 0 or fixed_costs < 0:
        raise PortfolioError("unit_cost and fixed_costs cannot be negative")
    if quantity < 1:
        raise PortfolioError("quantity must be at least one")
    if selling_price <= 0:
        raise PortfolioError("selling_price must be greater than zero")
    if channel_fee_rate < 0 or channel_fee_rate >= 0.95:
        raise PortfolioError("channel_fee_rate must be in [0, 0.95)")

    interpreter = Interpreter(output=lambda _line: None, max_steps=100_000)
    source = ENGINE_PATH.read_text(encoding="utf-8")
    source += (
        "\nmake portfolio_economics_output := portfolio_unit_economics("
        "unit_cost, fixed_costs, quantity, selling_price, channel_fee_rate)\n"
    )
    for name, value in values.items():
        interpreter.globals.define(name, value)
    interpreter.globals.define("quantity", quantity)
    interpreter.run(source, str(ENGINE_PATH), engine="treewalk")
    result = interpreter.globals.get("portfolio_economics_output")
    if not isinstance(result, list) or len(result) != 16:
        raise PortfolioError("Reaper economics engine rejected the supplied scenario")
    if any(
        not _is_finite_number(value)
        for value in result
        if isinstance(value, (int, float)) and not isinstance(value, bool)
    ):
        raise PortfolioError("economics scenario exceeds finite numeric range")

    return {
        "basis": "single-period contribution model before tax and financing",
        "unit_cost": result[1],
        "fixed_costs": result[7],
        "planned_quantity": result[8],
        "selling_price": result[0],
        "channel_fee_rate": result[2],
        "channel_fee_per_unit": result[3],
        "contribution_per_unit_before_fixed_costs": result[4],
        "contribution_margin_after_channel_fee": result[5],
        "gross_margin_before_channel_fee": result[6],
        "projected_revenue": result[9],
        "projected_variable_cost": result[10],
        "projected_channel_fees": result[11],
        "projected_contribution_before_fixed_costs": result[12],
        "projected_operating_result_before_tax": result[13],
        "break_even_possible": result[14],
        "break_even_units_exact": result[15],
        "market_demand_validated": False,
        "taxes_included": False,
        "note": "Scenario arithmetic only; excludes taxes, financing, refunds, inventory loss and unmodeled channel/support costs.",
    }


def _loopback_host(host: str) -> bool:
    try:
        return ipaddress.ip_address(host).is_loopback
    except ValueError:
        return False


def _make_handler(workspace: Path):
    class Handler(BaseHTTPRequestHandler):
        server_version = "ReaperPortfolioBackend/1"

        def _send(self, status: int, payload: dict[str, Any]) -> None:
            body = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def _error(self, status: int, message: str) -> None:
            self._send(status, {"error": {"message": message}})

        def do_GET(self) -> None:
            path = urlsplit(self.path).path.rstrip("/") or "/"
            try:
                if path in {"/health", "/v1/health"}:
                    self._send(200, {"ok": True, "service": "reaper-product-portfolio", "version": 1})
                    return
                if path == "/v1/portfolio" or path == "/v1/projects":
                    report = build_report(workspace)
                    self._send(200, report if path == "/v1/portfolio" else {
                        "schema": SCHEMA,
                        "projects": report["projects"],
                        "summary": report["summary"],
                    })
                    return
                prefix = "/v1/projects/"
                if path.startswith(prefix):
                    project_id = unquote(path[len(prefix):]).split("/", 1)[0]
                    self._send(200, get_project(workspace, project_id))
                    return
                self._error(404, "route not found")
            except PortfolioError as error:
                self._error(422, str(error))
            except (OSError, RuntimeError, TypeError, IndexError) as error:
                self._error(500, f"portfolio backend failure: {error}")

        def do_POST(self) -> None:
            path = urlsplit(self.path).path.rstrip("/")
            allowed = {
                "/v1/economics/target-price",
                "/v1/economics/unit-economics",
            }
            if path not in allowed:
                self._error(404, "route not found")
                return
            try:
                length = int(self.headers.get("Content-Length", "0"))
                if length < 1 or length > MAX_HTTP_BODY_BYTES:
                    self._error(413, f"request body must be between 1 and {MAX_HTTP_BODY_BYTES} bytes")
                    return
                raw = self.rfile.read(length)
                payload = json.loads(raw.decode("utf-8"))
                if not isinstance(payload, dict):
                    raise PortfolioError("request body must be a JSON object")
                if path == "/v1/economics/target-price":
                    result = calculate_target_price(
                        payload.get("unit_cost"),
                        payload.get("target_gross_margin"),
                    )
                else:
                    result = calculate_unit_economics(
                        payload.get("unit_cost"),
                        payload.get("fixed_costs"),
                        payload.get("quantity"),
                        payload.get("selling_price"),
                        payload.get("channel_fee_rate", 0.0),
                    )
                self._send(200, result)
            except (UnicodeError, json.JSONDecodeError) as error:
                self._error(400, f"invalid JSON request: {error}")
            except PortfolioError as error:
                self._error(422, str(error))
            except ValueError as error:
                self._error(400, f"invalid request metadata: {error}")
            except (OSError, RuntimeError) as error:
                self._error(500, f"economics backend failure: {error}")

        def log_message(self, _format: str, *_args: Any) -> None:
            return

    return Handler


def serve(workspace: str | Path, host: str = "127.0.0.1", port: int = 8765) -> None:
    if not _loopback_host(host):
        raise PortfolioError("the portfolio API may bind only to a loopback address")
    if not 0 <= port <= 65535:
        raise PortfolioError("port must be between 0 and 65535")
    root = Path(workspace).expanduser().resolve(strict=True)
    server_type = ThreadingHTTPServer
    if ipaddress.ip_address(host).version == 6:
        class IPv6ThreadingHTTPServer(ThreadingHTTPServer):
            address_family = socket.AF_INET6

        server_type = IPv6ThreadingHTTPServer
    server = server_type((host, port), _make_handler(root))
    print(f"Reaper Product Portfolio API: http://{host}:{server.server_address[1]}/v1/portfolio")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper portfolio")
    subparsers = parser.add_subparsers(dest="command", required=True)

    report_parser = subparsers.add_parser("report", help="audit project profiles and build a portfolio report")
    report_parser.add_argument("--workspace", default=".", help="workspace containing project checkouts")

    project_parser = subparsers.add_parser("project", help="inspect one project by stable ID")
    project_parser.add_argument("project_id")
    project_parser.add_argument("--workspace", default=".")

    serve_parser = subparsers.add_parser("serve", help="start the local portfolio HTTP API")
    serve_parser.add_argument("--workspace", default=".")
    serve_parser.add_argument("--host", default="127.0.0.1")
    serve_parser.add_argument("--port", type=int, default=8765)

    price_parser = subparsers.add_parser("target-price", help="calculate a cost floor from measured unit cost and target margin")
    price_parser.add_argument("--unit-cost", type=float, required=True)
    price_parser.add_argument("--gross-margin", type=float, required=True)

    economics_parser = subparsers.add_parser("unit-economics", help="calculate contribution, operating result and break-even for an explicit scenario")
    economics_parser.add_argument("--unit-cost", type=float, required=True)
    economics_parser.add_argument("--fixed-costs", type=float, required=True)
    economics_parser.add_argument("--quantity", type=int, required=True)
    economics_parser.add_argument("--selling-price", type=float, required=True)
    economics_parser.add_argument("--channel-fee-rate", type=float, default=0.0)

    args = parser.parse_args(argv)
    try:
        if args.command == "report":
            result = build_report(args.workspace)
        elif args.command == "project":
            result = get_project(args.workspace, args.project_id)
        elif args.command == "serve":
            serve(args.workspace, args.host, args.port)
            return 0
        elif args.command == "target-price":
            result = calculate_target_price(args.unit_cost, args.gross_margin)
        elif args.command == "unit-economics":
            result = calculate_unit_economics(
                args.unit_cost,
                args.fixed_costs,
                args.quantity,
                args.selling_price,
                args.channel_fee_rate,
            )
        else:
            parser.error("unsupported command")
            return 2
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    except (PortfolioError, OSError, UnicodeError, RuntimeError, ValueError) as error:
        print(f"reaper portfolio: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
