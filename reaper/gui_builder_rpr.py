"""Import data-only Reaper .rpr interface declarations into RGUI projects.

The importer intentionally accepts immutable top-level declarations containing
only scalar literals and lists. It never evaluates calls, names, functions,
imports, host effects or arbitrary Reaper expressions.
"""
from __future__ import annotations

import argparse
import math
import unicodedata
import os
import tempfile
from pathlib import Path
from typing import Any

from .gui_builder_project import (
    GuiBuilderProjectError,
    resolve_project_layout,
    save_project,
    validate_project,
)
from .parser import parse

SOURCE_SCHEMA = "reaper.gui-builder.source.v1"
MAX_SOURCE_BYTES = 1_000_000
MAX_LITERAL_DEPTH = 24
MAX_LITERAL_ITEMS = 20_000
NODE_FIELDS = (
    "id", "parent_id", "component", "layout",
    "x", "y", "width", "height",
    "min_width", "min_height", "max_width", "max_height",
    "gap", "grid_columns", "dock_edge", "visible", "enabled",
    "text", "on_click", "event_message",
)
THEME_FIELDS = (
    "canvas", "surface", "text", "muted", "accent", "border", "button_text",
)


class GuiBuilderRprError(ValueError):
    """The Reaper source is not a safe RGUI interface document."""


def _literal_value(node: Any, *, depth: int = 0, budget: list[int] | None = None) -> Any:
    if budget is None:
        budget = [MAX_LITERAL_ITEMS]
    if depth > MAX_LITERAL_DEPTH:
        raise GuiBuilderRprError("literal nesting limit exceeded")
    budget[0] -= 1
    if budget[0] < 0:
        raise GuiBuilderRprError("literal item limit exceeded")

    if node.kind == "literal":
        value = node.value
        if value is None or isinstance(value, (str, bool, int)):
            return value
        if isinstance(value, float) and math.isfinite(value):
            return value
        raise GuiBuilderRprError("unsupported scalar literal")
    if node.kind == "list":
        return [
            _literal_value(child, depth=depth + 1, budget=budget)
            for child in (node.children or [])
        ]
    if node.kind == "unary":
        children = node.children or []
        if node.value not in {"-", "MINUS"} or len(children) != 1:
            raise GuiBuilderRprError("only unary minus over a numeric literal is supported")
        operand = _literal_value(children[0], depth=depth + 1, budget=budget)
        if isinstance(operand, bool) or not isinstance(operand, (int, float)):
            raise GuiBuilderRprError("negative literal values must be numeric")
        return -operand
    raise GuiBuilderRprError(
        f"executable or unresolved expression is not allowed: {node.kind}"
    )


def parse_rpr_declarations(source: str, filename: str = "<memory>") -> dict[str, Any]:
    """Parse immutable, data-only top-level Reaper declarations."""
    if not isinstance(source, str):
        raise GuiBuilderRprError("Reaper source must be text")
    try:
        encoded_size = len(source.encode("utf-8"))
    except UnicodeEncodeError as exc:
        raise GuiBuilderRprError("Reaper source is not valid UTF-8 text") from exc
    if encoded_size > MAX_SOURCE_BYTES:
        raise GuiBuilderRprError("Reaper source exceeds the 1 MB import limit")

    try:
        tree = parse(source, filename)
    except Exception as exc:
        raise GuiBuilderRprError(f"cannot parse Reaper source: {exc}") from exc

    declarations: dict[str, Any] = {}
    for statement in tree.children or []:
        if statement.kind != "declare":
            raise GuiBuilderRprError(
                f"only top-level make declarations are allowed; found {statement.kind}"
            )
        if not isinstance(statement.value, tuple) or len(statement.value) != 3:
            raise GuiBuilderRprError("malformed Reaper declaration")
        name, mutable, declared_type = statement.value
        if mutable:
            raise GuiBuilderRprError(f"declaration {name!r} must use immutable make")
        if declared_type is not None:
            raise GuiBuilderRprError(f"declaration {name!r} must not use a host-specific type")
        if not isinstance(name, str) or not name.isascii() or not name.isidentifier():
            raise GuiBuilderRprError("declaration names must be ASCII identifiers")
        if name in declarations:
            raise GuiBuilderRprError(f"duplicate declaration: {name}")
        if not statement.children or len(statement.children) != 1:
            raise GuiBuilderRprError(f"declaration {name!r} has no literal value")
        declarations[name] = _literal_value(statement.children[0])
    return declarations


def project_from_payload(payload: Any) -> dict[str, Any]:
    """Translate the versioned positional Reaper payload into canonical RGUI v1."""
    if not isinstance(payload, list) or len(payload) != 7:
        raise GuiBuilderRprError("RGUI payload must be a seven-item list")
    source_schema, document_id, root_id, viewport, rows, metadata, colors = payload
    if source_schema != SOURCE_SCHEMA:
        raise GuiBuilderRprError(f"unsupported Reaper interface schema: {source_schema!r}")
    if not isinstance(viewport, list) or len(viewport) != 2:
        raise GuiBuilderRprError("viewport must be [width, height]")
    if not isinstance(rows, list):
        raise GuiBuilderRprError("nodes must be a list of node rows")
    if not isinstance(metadata, list) or len(metadata) != 5:
        raise GuiBuilderRprError("metadata must contain title, description, locale, theme and version")
    if not isinstance(colors, list) or len(colors) != len(THEME_FIELDS):
        raise GuiBuilderRprError("theme must contain exactly seven semantic color values")

    nodes: list[dict[str, Any]] = []
    for index, row in enumerate(rows):
        if not isinstance(row, list) or len(row) != len(NODE_FIELDS):
            raise GuiBuilderRprError(
                f"node row {index} must contain exactly {len(NODE_FIELDS)} fields"
            )
        node = dict(zip(NODE_FIELDS, row))
        node["frame"] = {
            "x": node.pop("x"),
            "y": node.pop("y"),
            "width": node.pop("width"),
            "height": node.pop("height"),
        }
        nodes.append(node)

    project = {
        "schema": "reaper.gui-builder.v1",
        "document_id": document_id,
        "root_id": root_id,
        "viewport": {"width": viewport[0], "height": viewport[1]},
        "nodes": nodes,
        "metadata": dict(zip(
            ("title", "description", "locale", "theme", "version"), metadata
        )),
        "theme": dict(zip(THEME_FIELDS, colors)),
    }
    for index, node in enumerate(nodes):
        text_value = node.get("text", "")
        message_value = node.get("event_message", "")
        if not isinstance(text_value, str) or len(text_value.encode("utf-8")) > 127:
            raise GuiBuilderRprError(
                f"node {index} text exceeds the 127-byte native UTF-8 capacity"
            )
        if not isinstance(message_value, str) or len(message_value.encode("utf-8")) > 512:
            raise GuiBuilderRprError(
                f"node {index} event message exceeds the 512-byte native UTF-8 capacity"
            )

    try:
        validate_project(project)
        resolve_project_layout(project)
    except (GuiBuilderProjectError, TypeError, ValueError) as exc:
        raise GuiBuilderRprError(f"invalid RGUI project payload: {exc}") from exc
    return project


def project_from_rpr_source(
    source: str, declaration: str = "collage", filename: str = "<memory>"
) -> dict[str, Any]:
    """Import one named RGUI payload from a data-only Reaper source file."""
    declarations = parse_rpr_declarations(source, filename)
    if declaration not in declarations:
        available = ", ".join(sorted(declarations)) or "(none)"
        raise GuiBuilderRprError(
            f"declaration {declaration!r} was not found; available: {available}"
        )
    return project_from_payload(declarations[declaration])


def load_rpr_project(
    path: str | Path, declaration: str = "collage"
) -> dict[str, Any]:
    source_path = Path(path)
    try:
        source = source_path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise GuiBuilderRprError(f"cannot read {source_path}: {exc}") from exc
    return project_from_rpr_source(source, declaration, str(source_path))


def _format_reaper_literal(value: Any, depth: int = 0) -> str:
    """Format the bounded scalar/list subset accepted by the importer."""
    if depth > MAX_LITERAL_DEPTH + 4:
        raise GuiBuilderRprError("serialized RGUI value exceeds the nesting limit")
    if value is None:
        return "nothing"
    if value is True:
        return "true"
    if value is False:
        return "false"
    if isinstance(value, str):
        try:
            value.encode("utf-8")
        except UnicodeEncodeError as exc:
            raise GuiBuilderRprError("RGUI source strings must be valid UTF-8") from exc
        escaped: list[str] = ['"']
        for character in value:
            if character == '"':
                escaped.append('\\"')
            elif character == "\\\\":
                escaped.append("\\\\\\\\")
            elif character == "\\n":
                escaped.append("\\\\n")
            elif character == "\\r":
                escaped.append("\\\\r")
            elif character == "\\t":
                escaped.append("\\\\t")
            elif unicodedata.category(character) == "Cc":
                raise GuiBuilderRprError(
                    "RGUI source strings cannot contain unsupported control characters"
                )
            else:
                escaped.append(character)
        escaped.append('"')
        return "".join(escaped)
    if isinstance(value, int) and not isinstance(value, bool):
        return str(value)
    if isinstance(value, float):
        if not math.isfinite(value):
            raise GuiBuilderRprError("RGUI source numbers must be finite")
        return repr(value)
    if isinstance(value, (list, tuple)):
        if not value:
            return "[]"
        indentation = "    " * depth
        rows = [
            "    " * (depth + 1) + _format_reaper_literal(item, depth + 1)
            for item in value
        ]
        return "[\n" + ",\n".join(rows) + "\n" + indentation + "]"
    raise GuiBuilderRprError(
        f"unsupported RGUI source literal type: {type(value).__name__}"
    )


def project_to_payload(project: dict[str, Any]) -> list[Any]:
    """Convert a validated RGUI project into the stable v1 Reaper source envelope."""
    try:
        validate_project(project)
        resolve_project_layout(project)
    except (GuiBuilderProjectError, TypeError, ValueError) as exc:
        raise GuiBuilderRprError(f"invalid RGUI project: {exc}") from exc

    nodes: list[list[Any]] = []
    for index, node in enumerate(project["nodes"]):
        try:
            text_bytes = node.get("text", "").encode("utf-8")
            message_bytes = node.get("event_message", "").encode("utf-8")
        except UnicodeEncodeError as exc:
            raise GuiBuilderRprError(
                f"node {index} contains text that is not valid UTF-8"
            ) from exc
        if len(text_bytes) > 127:
            raise GuiBuilderRprError(
                f"node {index} text exceeds the 127-byte native UTF-8 capacity"
            )
        if len(message_bytes) > 512:
            raise GuiBuilderRprError(
                f"node {index} event message exceeds the 512-byte native UTF-8 capacity"
            )
        frame = node["frame"]
        row = [
            node["id"], node["parent_id"], node["component"], node["layout"],
            frame["x"], frame["y"], frame["width"], frame["height"],
            node["min_width"], node["min_height"],
            node["max_width"], node["max_height"],
            node.get("gap", 0), node.get("grid_columns", 0),
            node.get("dock_edge", "none"),
            node.get("visible", True), node.get("enabled", True),
            node.get("text", ""), node.get("on_click", ""),
            node.get("event_message", ""),
        ]
        nodes.append(row)

    metadata = project.get("metadata", {})
    theme = project.get("theme", {})
    return [
        SOURCE_SCHEMA,
        project["document_id"],
        project["root_id"],
        [project["viewport"]["width"], project["viewport"]["height"]],
        nodes,
        [
            metadata.get("title", ""),
            metadata.get("description", ""),
            metadata.get("locale", "en"),
            metadata.get("theme", "custom"),
            metadata.get("version", "1.0.0"),
        ],
        [theme[field] for field in THEME_FIELDS],
    ]


def serialize_rpr_project(
    project: dict[str, Any], declaration: str = "layout"
) -> str:
    """Serialize a project as one immutable, canonical .rpr make declaration."""
    if (
        not isinstance(declaration, str)
        or not declaration.isascii()
        or not declaration.isidentifier()
    ):
        raise GuiBuilderRprError("declaration name must be an ASCII Reaper identifier")
    payload = project_to_payload(project)
    literal = _format_reaper_literal(payload)
    return f"make {declaration} := {literal}\n"


def save_rpr_project(
    project: dict[str, Any],
    path: str | Path,
    declaration: str = "layout",
) -> Path:
    """Atomically save a project as an editable .rpr data declaration."""
    destination = Path(path)
    source = serialize_rpr_project(project, declaration)
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            "w", encoding="utf-8", newline="\n", dir=destination.parent,
            prefix=f".{destination.name}.", suffix=".tmp", delete=False,
        ) as stream:
            temporary_name = stream.name
            stream.write(source)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, destination)
    except OSError:
        if temporary_name:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
        raise
    return destination


def main(argv: list[str] | None = None) -> int:
    cli = argparse.ArgumentParser(
        description="Import a data-only Reaper .rpr interface into an RGUI project"
    )
    cli.add_argument("source", type=Path, help="Reaper .rpr source file")
    cli.add_argument(
        "--name", default="collage",
        help="top-level RGUI declaration name (default: collage)",
    )
    cli.add_argument(
        "--output", type=Path,
        help="destination .rgui.json path (default: beside the source file)",
    )
    args = cli.parse_args(argv)
    try:
        project = load_rpr_project(args.source, args.name)
        destination = args.output or args.source.with_name(
            f"{args.source.stem}.{args.name}.rgui.json"
        )
        save_project(project, destination)
    except (GuiBuilderRprError, GuiBuilderProjectError, OSError) as exc:
        cli.exit(2, f"reaper-gui-import: {exc}\n")
    print(f"Imported {args.name!r} -> {destination} ({len(project['nodes'])} nodes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
