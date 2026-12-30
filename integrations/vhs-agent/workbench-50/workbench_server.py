"""VHS Agent-facing MCP adapter for the Reaper Pro Workbench.

The Reaper source registry is canonical for tool identity. This Python reference
adapter supplies the current MCP transport and deterministic local handlers.
"""
from __future__ import annotations

import inspect
import json
import os
from pathlib import Path
from typing import Any

from mcp.server.fastmcp import FastMCP

from workbench_tools import WorkbenchInputError, run_tool

BASE_DIR = Path(__file__).resolve().parent
CATALOG_PATH = BASE_DIR / "workbench_catalog.v1.json"
CATALOG = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))

mcp = FastMCP(
    "Reaper Pro Workbench",
    host=os.environ.get("REAPER_MCP_HOST", "127.0.0.1"),
    port=int(os.environ.get("REAPER_MCP_PORT", "8765")),
    stateless_http=True,
    json_response=True,
)

_TYPE_MAP = {
    "string": str,
    "integer": int,
    "number": float,
    "boolean": bool,
    "array_string": list[str],
    "array_object": list[dict[str, Any]],
}


def _build_signature(plugin: dict[str, Any]) -> inspect.Signature:
    parameters = []
    schema = plugin["input_schema"]
    required = set(schema.get("required", []))
    for name, field in schema["properties"].items():
        field_type = field["type"]
        if field_type == "array":
            item_type = field.get("items", {}).get("type")
            python_type = list[str] if item_type == "string" else list[dict[str, Any]]
        else:
            python_type = _TYPE_MAP[field_type]
        default = inspect.Parameter.empty if name in required else field.get("default")
        parameters.append(inspect.Parameter(
            name,
            kind=inspect.Parameter.POSITIONAL_OR_KEYWORD,
            default=default,
            annotation=python_type,
        ))
    return inspect.Signature(parameters, return_annotation=dict[str, Any])


def _register(plugin: dict[str, Any]) -> None:
    tool_name = plugin["tool_name"]
    descriptions = "; ".join(
        f"{name}: {field['description']}"
        for name, field in plugin["input_schema"]["properties"].items()
    )
    description = f"{plugin['description']} Inputs: {descriptions}. Local-only operation; no file, network or subprocess access."

    def invoke(**arguments: Any) -> dict[str, Any]:
        try:
            return run_tool(tool_name, arguments)
        except WorkbenchInputError as error:
            return {"tool": tool_name, "ok": False,
                    "error": {"code": "INVALID_ARGUMENTS", "message": str(error)}}

    invoke.__name__ = tool_name
    invoke.__doc__ = description
    invoke.__signature__ = _build_signature(plugin)  # FastMCP uses this for JSON Schema generation.
    mcp.tool(name=tool_name, description=description)(invoke)


for _plugin in CATALOG["tools"]:
    _register(_plugin)

if len(CATALOG["tools"]) != 50:
    raise RuntimeError("Reaper Pro Workbench catalog must contain exactly 50 tools")


def main() -> None:
    """Run the VHS Agent-compatible Streamable HTTP MCP endpoint."""
    mcp.run(transport="streamable-http")


if __name__ == "__main__":
    main()
