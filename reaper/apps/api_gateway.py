"""Route request envelopes to registered Reaper app handlers with idempotency."""
from __future__ import annotations

import hashlib
import json
from typing import Any

from .common import ApplicationInputError, require_object, require_text


def _fingerprint(method: str, path: str, body: Any) -> str:
    canonical = json.dumps(
        {"method": method, "path": path, "body": body},
        ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False,
    )
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def run(payload: dict[str, Any]) -> dict[str, Any]:
    request = require_object(payload.get("request"), "request")
    request_id = require_text(request.get("request_id"), "request.request_id")
    method = require_text(request.get("method"), "request.method").upper()
    path = require_text(request.get("path"), "request.path")
    if not path.startswith("/"):
        raise ApplicationInputError("request.path must start with '/'")
    fingerprint = _fingerprint(method, path, request.get("body"))
    cache = require_object(payload.get("cache", {}), "cache")
    routes_raw = payload.get("routes", [])
    if not isinstance(routes_raw, list):
        raise ApplicationInputError("'routes' must be an array")

    execute = payload.get("execute", False)
    if not isinstance(execute, bool):
        raise ApplicationInputError("execute must be a boolean")

    cached = cache.get(request_id)
    if cached is not None:
        entry = require_object(cached, f"cache[{request_id}]")
        if entry.get("fingerprint") != fingerprint:
            raise ApplicationInputError("idempotency_key_reused_with_different_request")
        if "response" not in entry:
            raise ApplicationInputError("cached idempotency entry has no response")
        return {
            "decision": "replay",
            "request_id": request_id,
            "response": entry["response"],
            "fingerprint": fingerprint,
            "cache_hit": True,
            "dispatch_performed": False,
        }

    route_id = None
    handler_id = None
    for index, candidate in enumerate(routes_raw):
        route = require_object(candidate, f"routes[{index}]")
        route_method = require_text(route.get("method"), f"routes[{index}].method").upper()
        route_path = require_text(route.get("path"), f"routes[{index}].path")
        if route_method == method and route_path == path:
            route_id = route.get("id", f"route-{index + 1}")
            handler_id = require_text(route.get("handler"), f"routes[{index}].handler")
            break

    dispatch_performed = False
    if route_id is None:
        response = {"status": 404, "body": {"error": "route_not_found"}}
        decision = "not_found"
    elif not execute:
        response = {
            "status": 202,
            "body": {"request_id": request_id, "handler": handler_id, "payload": request.get("body")},
        }
        decision = "dispatch_plan"
    else:
        if handler_id in {"api_gateway", "dag_runner"}:
            raise ApplicationInputError(f"recursive gateway or DAG dispatch is not supported: {handler_id}")
        body = require_object(request.get("body", {}), "request.body")
        # Import lazily because the registry imports this module at package startup.
        from . import run_app

        dispatched = run_app(handler_id, body)
        response = {"status": 200, "body": dispatched}
        decision = "dispatched"
        dispatch_performed = True

    return {
        "decision": decision,
        "request_id": request_id,
        "route_id": route_id,
        "response": response,
        "fingerprint": fingerprint,
        "cache_hit": False,
        "dispatch_performed": dispatch_performed,
        "next_cache_entry": {"fingerprint": fingerprint, "response": response},
    }
