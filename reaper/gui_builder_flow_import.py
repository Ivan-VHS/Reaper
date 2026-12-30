"""Import the retired standalone UI-Builder Flow dialect into Reaper RGUI.

This is a bounded compatibility bridge, not a second Reaper parser/compiler.
It accepts data-only ``flow <name> -> Window { ... }`` documents and converts
those documents into the existing ``reaper.gui-builder.v1`` project model.
The canonical Reaper language, RGUI schema, Studio and native C17 host remain
owned by their existing implementations.
"""
from __future__ import annotations

import argparse
import json
import math
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .gui_builder_project import (
    DEFAULT_THEME,
    GuiBuilderProjectError,
    new_project,
    resolve_project_layout,
    save_project,
    validate_project,
)

MAX_SOURCE_BYTES = 1_000_000
MAX_TOKENS = 100_000
MAX_NODES = 128
MAX_DEPTH = 24
MAX_STATES = 64
_MAX_COORDINATE = 1_000_000
_ID_RE = re.compile(r"^[A-Za-z][A-Za-z0-9_-]{0,47}$")
_COLOR_RE = re.compile(r"^#[0-9A-Fa-f]{6}$")
_NUMBER_RE = re.compile(r"-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?")
_IDENTIFIER_RE = re.compile(r"(?:[A-Za-z_][A-Za-z0-9_]*|[0-9]+_[A-Za-z0-9_]+)")


class FlowImportError(ValueError):
    """A legacy Flow UI source is malformed, unsafe or unsupported."""


@dataclass(frozen=True, slots=True)
class Token:
    kind: str
    value: Any
    line: int
    column: int

    def describe(self) -> str:
        return f"{self.line}:{self.column}"


@dataclass(frozen=True, slots=True)
class LegacyNode:
    kind: str
    props: dict[str, Any]
    children: tuple["LegacyNode", ...]


@dataclass(frozen=True, slots=True)
class LegacyDocument:
    flow_name: str
    props: dict[str, Any]
    states: dict[str, Any]


def _tokenize(source: str, filename: str) -> list[Token]:
    if not isinstance(source, str):
        raise FlowImportError("source must be UTF-8 text")
    try:
        encoded_size = len(source.encode("utf-8", errors="strict"))
    except UnicodeEncodeError as exc:
        raise FlowImportError("source contains invalid Unicode") from exc
    if encoded_size > MAX_SOURCE_BYTES:
        raise FlowImportError(f"source exceeds the {MAX_SOURCE_BYTES}-byte limit")
    if "\x00" in source:
        raise FlowImportError("NUL bytes are not allowed")

    tokens: list[Token] = []
    index = 0
    line = 1
    column = 1
    length = len(source)

    def advance(fragment: str) -> None:
        nonlocal line, column
        newlines = fragment.count("\n")
        if newlines:
            line += newlines
            column = len(fragment.rsplit("\n", 1)[-1]) + 1
        else:
            column += len(fragment)

    while index < length:
        char = source[index]
        if char.isspace():
            start = index
            while index < length and source[index].isspace():
                index += 1
            advance(source[start:index])
            continue
        if source.startswith("//", index):
            start = index
            end = source.find("\n", index)
            index = length if end < 0 else end
            advance(source[start:index])
            continue

        start_line, start_column = line, column
        if char == '"':
            start = index
            index += 1
            escaped = False
            while index < length:
                current = source[index]
                if escaped:
                    escaped = False
                elif current == "\\":
                    escaped = True
                elif current == '"':
                    index += 1
                    break
                elif current in "\r\n":
                    raise FlowImportError(
                        f"{filename}:{start_line}:{start_column}: newline in string literal"
                    )
                index += 1
            else:
                raise FlowImportError(
                    f"{filename}:{start_line}:{start_column}: unterminated string literal"
                )
            raw = source[start:index]
            try:
                value = json.loads(raw)
            except json.JSONDecodeError as exc:
                raise FlowImportError(
                    f"{filename}:{start_line}:{start_column}: invalid string escape: {exc.msg}"
                ) from exc
            tokens.append(Token("STRING", value, start_line, start_column))
            advance(raw)
        elif source.startswith("->", index):
            tokens.append(Token("ARROW", "->", start_line, start_column))
            index += 2
            advance("->")
        else:
            identifier = _IDENTIFIER_RE.match(source, index)
            number = _NUMBER_RE.match(source, index)
            if identifier is not None and (
                number is None or identifier.end() >= number.end()
            ):
                raw = identifier.group(0)
                index = identifier.end()
                tokens.append(Token("IDENT", raw, start_line, start_column))
                advance(raw)
            elif number is not None:
                raw = number.group(0)
                index = number.end()
                value: int | float
                value = float(raw) if any(c in raw for c in ".eE") else int(raw)
                if isinstance(value, float) and not math.isfinite(value):
                    raise FlowImportError(
                        f"{filename}:{start_line}:{start_column}: non-finite number"
                    )
                tokens.append(Token("NUMBER", value, start_line, start_column))
                advance(raw)
            elif char in "{}[]:,=":
                tokens.append(Token(char, char, start_line, start_column))
                index += 1
                advance(char)
            else:
                raise FlowImportError(
                    f"{filename}:{start_line}:{start_column}: unsupported character {char!r}"
                )
        if len(tokens) > MAX_TOKENS:
            raise FlowImportError(f"source exceeds the {MAX_TOKENS}-token limit")

    tokens.append(Token("EOF", None, line, column))
    return tokens


class _FlowParser:
    def __init__(self, source: str, filename: str) -> None:
        self.filename = filename
        self.tokens = _tokenize(source, filename)
        self.index = 0
        self.state_count = 0

    def _peek(self, offset: int = 0) -> Token:
        return self.tokens[min(self.index + offset, len(self.tokens) - 1)]

    def _take(self, kind: str, expected: str | None = None) -> Token:
        token = self._peek()
        if token.kind != kind:
            detail = expected or kind
            raise FlowImportError(
                f"{self.filename}:{token.describe()}: expected {detail}, found {token.kind}"
            )
        self.index += 1
        return token

    def _accept(self, kind: str) -> Token | None:
        if self._peek().kind == kind:
            return self._take(kind)
        return None

    def _word(self, expected: str | None = None) -> str:
        token = self._take("IDENT", expected or "identifier")
        return str(token.value)

    def _literal(self, *, allow_symbol: bool = False) -> Any:
        token = self._peek()
        if token.kind in {"STRING", "NUMBER"}:
            self.index += 1
            return token.value
        if token.kind == "IDENT" and token.value in {"true", "false"}:
            self.index += 1
            return token.value == "true"
        if allow_symbol and token.kind == "IDENT":
            self.index += 1
            return str(token.value)
        raise FlowImportError(
            f"{self.filename}:{token.describe()}: expected a scalar literal"
        )

    def parse(self) -> LegacyDocument:
        imports: set[str] = set()
        flows: dict[str, tuple[str | None, Any]] = {}
        while self._peek().kind != "EOF":
            keyword = self._word("import or flow")
            if keyword == "import":
                module = self._word("module name")
                if module not in {"ui_schema", "theme_tokens"}:
                    raise FlowImportError(f"unsupported legacy import: {module}")
                if module in imports:
                    raise FlowImportError(f"duplicate import: {module}")
                imports.add(module)
                continue
            if keyword != "flow":
                token = self._peek()
                raise FlowImportError(
                    f"{self.filename}:{token.describe()}: only import and data-only flow declarations are allowed"
                )

            name = self._word("flow name")
            if name in flows:
                raise FlowImportError(f"duplicate flow declaration: {name}")
            target = None
            if self._accept("ARROW"):
                target = self._word("Window root kind")
                if target != "Window":
                    raise FlowImportError(f"unsupported legacy root kind: {target}")
                body = self._parse_object("root")
            else:
                body = self._parse_state_block()
            flows[name] = (target, body)

        roots = [(name, body) for name, (target, body) in flows.items() if target == "Window"]
        state_flows = [(name, body) for name, (target, body) in flows.items() if target is None]
        if len(roots) != 1:
            raise FlowImportError("source must contain exactly one 'flow <name> -> Window' declaration")
        if len(state_flows) > 1:
            raise FlowImportError("source may contain at most one data-only state flow")
        flow_name, props = roots[0]
        states = state_flows[0][1] if state_flows else {}
        return LegacyDocument(flow_name, props, states)

    def _parse_state_block(self) -> dict[str, Any]:
        self._take("{", "'{' after state flow")
        states: dict[str, Any] = {}
        while self._peek().kind != "}":
            self._word("state")
            # The keyword is an identifier in the retired dialect.
            if self.tokens[self.index - 1].value != "state":
                raise FlowImportError("state flow may contain only state declarations")
            name = self._word("state name")
            self._take(":", "':' after state name")
            value_type = self._word("state type")
            if value_type not in {"str", "i32", "f32", "bool"}:
                raise FlowImportError(f"unsupported state type: {value_type}")
            self._take("=", "'=' before state literal")
            value = self._literal()
            valid = (
                (value_type == "str" and isinstance(value, str))
                or (value_type == "bool" and type(value) is bool)
                or (value_type == "i32" and type(value) is int and -(2**31) <= value < 2**31)
                or (value_type == "f32" and type(value) in {int, float} and math.isfinite(float(value)))
            )
            if not valid:
                raise FlowImportError(f"state {name!r} does not match its declared type {value_type}")
            if name in states:
                raise FlowImportError(f"duplicate state name: {name}")
            states[name] = value
            self.state_count += 1
            if self.state_count > MAX_STATES:
                raise FlowImportError(f"state flow exceeds {MAX_STATES} declarations")
            self._accept(",")
        self._take("}")
        return states

    def _parse_object(self, context: str, depth: int = 0) -> dict[str, Any]:
        if depth > MAX_DEPTH:
            raise FlowImportError(f"node nesting exceeds {MAX_DEPTH} levels")
        self._take("{", "'{' to begin object")
        props: dict[str, Any] = {}
        while self._peek().kind != "}":
            key = self._word(f"{context} property")
            self._take(":", "':' after property name")
            if key == "children":
                value = self._parse_children(depth + 1)
            else:
                value = self._literal(allow_symbol=key in {"on_click", "on_change"})
            if key in props:
                raise FlowImportError(f"duplicate {context} property: {key}")
            props[key] = value
            self._accept(",")
        self._take("}")
        return props

    def _parse_children(self, depth: int) -> tuple[LegacyNode, ...]:
        if depth > MAX_DEPTH:
            raise FlowImportError(f"node nesting exceeds {MAX_DEPTH} levels")
        self._take("[", "'[' before child list")
        children: list[LegacyNode] = []
        while self._peek().kind != "]":
            kind = self._word("component kind")
            props = self._parse_object(kind, depth)
            nested = props.pop("children", ())
            if not isinstance(nested, tuple):
                raise FlowImportError(f"{kind}.children must be a node list")
            children.append(LegacyNode(kind, props, nested))
            if len(children) > MAX_NODES:
                raise FlowImportError(f"one container exceeds the {MAX_NODES}-node limit")
            self._accept(",")
        self._take("]")
        return tuple(children)


def _number(value: Any, field: str, default: int | float, *, minimum: float, maximum: float) -> int | float:
    if value is None:
        return default
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise FlowImportError(f"{field} must be numeric")
    number = float(value)
    if not math.isfinite(number) or not minimum <= number <= maximum:
        raise FlowImportError(f"{field} must be between {minimum:g} and {maximum:g}")
    return value



def _read_theme(theme_tokens: dict[str, Any] | None, theme_name: str) -> tuple[dict[str, str], dict[str, str]]:
    if theme_tokens is None:
        return dict(DEFAULT_THEME), {}
    if not isinstance(theme_tokens, dict):
        raise FlowImportError("theme tokens must be a JSON object")
    if theme_tokens.get("name") != theme_name:
        raise FlowImportError(
            f"theme token name {theme_tokens.get('name')!r} does not match source theme {theme_name!r}"
        )
    palette = theme_tokens.get("palette")
    if not isinstance(palette, dict):
        raise FlowImportError("theme tokens must define a palette object")
    for key, value in palette.items():
        if not isinstance(key, str) or not isinstance(value, str) or not _COLOR_RE.fullmatch(value):
            raise FlowImportError(f"theme palette entry {key!r} must be a #RRGGBB color")
    colors = {
        "canvas": palette.get("bg", DEFAULT_THEME["canvas"]),
        "surface": palette.get("surface", DEFAULT_THEME["surface"]),
        "text": palette.get("text_on_dark", DEFAULT_THEME["text"]),
        "muted": palette.get("muted", DEFAULT_THEME["muted"]),
        "accent": palette.get("accent", DEFAULT_THEME["accent"]),
        "border": palette.get("border", DEFAULT_THEME["border"]),
        "button_text": palette.get("text_on_light", palette.get("bg", DEFAULT_THEME["button_text"])),
    }
    for key, value in colors.items():
        if not _COLOR_RE.fullmatch(value):
            raise FlowImportError(f"mapped theme token {key!r} is not a #RRGGBB color")
    return colors, palette


def project_from_legacy_flow_source(
    source: str,
    *,
    theme_tokens: dict[str, Any] | None = None,
    filename: str = "<legacy-flow>",
) -> dict[str, Any]:
    """Convert a strictly data-only legacy Flow UI document into canonical RGUI v1."""
    document = _FlowParser(source, filename).parse()
    root_props = document.props
    allowed_root = {
        "title", "width", "height", "theme", "stroke_px", "radius_px",
        "shadows", "gradients", "children",
    }
    unknown_root = set(root_props) - allowed_root
    if unknown_root:
        raise FlowImportError(f"unsupported Window properties: {', '.join(sorted(unknown_root))}")
    title = root_props.get("title", document.flow_name)
    theme_name = root_props.get(
        "theme",
        theme_tokens.get("name", "default") if theme_tokens is not None else "default",
    )
    if not isinstance(title, str) or not title.strip() or len(title) > 160:
        raise FlowImportError("Window.title must contain 1–160 characters")
    if not isinstance(theme_name, str) or not theme_name or len(theme_name) > 96:
        raise FlowImportError("Window.theme must be a non-empty name up to 96 characters")
    width = _number(root_props.get("width"), "Window.width", 1280, minimum=1, maximum=_MAX_COORDINATE)
    height = _number(root_props.get("height"), "Window.height", 720, minimum=1, maximum=_MAX_COORDINATE)
    if type(width) is not int or type(height) is not int:
        raise FlowImportError("Window.width and Window.height must be integer design units")
    if not isinstance(root_props.get("children", ()), tuple):
        raise FlowImportError("Window.children must be a node list")
    for key, default, upper in (("stroke_px", 2, 32), ("radius_px", 0, 128)):
        value = _number(root_props.get(key), f"Window.{key}", default, minimum=0, maximum=upper)
        if isinstance(value, bool):
            raise FlowImportError(f"Window.{key} must be numeric")
    for key in ("shadows", "gradients"):
        if key in root_props and type(root_props[key]) is not bool:
            raise FlowImportError(f"Window.{key} must be boolean")

    theme, palette = _read_theme(theme_tokens, theme_name)
    project = new_project(title, int(width), int(height))
    project["document_id"] = re.sub(r"[^A-Za-z0-9._-]+", "-", document.flow_name).strip("-_")[:96]
    if not project["document_id"]:
        project["document_id"] = "legacy-flow-ui"
    project["theme"] = theme

    next_id = 2
    legacy_ids: list[str] = []
    style_rows: list[str] = []
    control_rows: list[str] = []
    inert_handlers: list[str] = []
    id_rows: list[str] = []
    count = [0]

    def add_nodes(
        nodes: tuple[LegacyNode, ...],
        parent_id: int,
        *,
        depth: int,
    ) -> None:
        nonlocal next_id
        if depth > MAX_DEPTH:
            raise FlowImportError(f"node nesting exceeds {MAX_DEPTH} levels")
        for node in nodes:
            if count[0] >= MAX_NODES - 1:
                raise FlowImportError(f"project exceeds the {MAX_NODES}-node RGUI capacity")
            count[0] += 1
            p = node.props
            kind = node.kind
            prop_sets = {
                "Panel": {"id", "x", "y", "w", "h", "fill", "children"},
                "Button": {"id", "label", "x", "y", "w", "h", "fill", "on_click"},
                "Label": {"id", "text", "x", "y", "w", "h", "color", "fill"},
                "Slider": {"id", "min", "max", "value", "x", "y", "w", "h", "fill", "on_change"},
                "Grid": {"id", "x", "y", "w", "h", "fill", "cols", "children"},
            }
            if kind not in prop_sets:
                raise FlowImportError(f"unsupported legacy component: {kind}")
            unknown = set(p) - prop_sets[kind]
            if unknown:
                raise FlowImportError(
                    f"{kind} has unsupported properties: {', '.join(sorted(unknown))}"
                )
            legacy_id = p.get("id", f"{kind.lower()}_{count[0]:03d}")
            if not isinstance(legacy_id, str) or not _ID_RE.fullmatch(legacy_id):
                raise FlowImportError(f"invalid {kind} id: {legacy_id!r}")
            if legacy_id.casefold() in {item.casefold() for item in legacy_ids}:
                raise FlowImportError(f"duplicate legacy component id: {legacy_id}")
            legacy_ids.append(legacy_id)

            defaults = {
                "Panel": (320, 220), "Button": (112, 36), "Label": (80, 24),
                "Slider": (200, 28), "Grid": (320, 220),
            }
            default_width, default_height = defaults[kind]
            x = _number(p.get("x"), f"{legacy_id}.x", 0, minimum=-_MAX_COORDINATE, maximum=_MAX_COORDINATE)
            y = _number(p.get("y"), f"{legacy_id}.y", 0, minimum=-_MAX_COORDINATE, maximum=_MAX_COORDINATE)
            node_width = _number(p.get("w"), f"{legacy_id}.w", default_width, minimum=0, maximum=_MAX_COORDINATE)
            node_height = _number(p.get("h"), f"{legacy_id}.h", default_height, minimum=0, maximum=_MAX_COORDINATE)
            for style_key in ("fill", "color"):
                style_value = p.get(style_key)
                if style_value is not None:
                    if not isinstance(style_value, str) or not _COLOR_RE.fullmatch(style_value):
                        raise FlowImportError(f"{legacy_id}.{style_key} must be a #RRGGBB color")
                    style_rows.append(f"{legacy_id}.{style_key}={style_value.upper()}")
            text_value = p.get("label", p.get("text", legacy_id))
            if not isinstance(text_value, str) or len(text_value.encode("utf-8")) > 127:
                raise FlowImportError(f"{legacy_id} caption must fit the 127-byte native UTF-8 limit")
            if kind == "Slider":
                minimum = _number(p.get("min"), f"{legacy_id}.min", 0, minimum=-_MAX_COORDINATE, maximum=_MAX_COORDINATE)
                maximum = _number(p.get("max"), f"{legacy_id}.max", 1, minimum=-_MAX_COORDINATE, maximum=_MAX_COORDINATE)
                value = _number(p.get("value"), f"{legacy_id}.value", 0.5, minimum=-_MAX_COORDINATE, maximum=_MAX_COORDINATE)
                if not minimum < maximum or not minimum <= value <= maximum:
                    raise FlowImportError(f"{legacy_id} slider requires min < max and value within range")
                control_rows.append(f"{legacy_id}:slider({minimum},{maximum},{value})")
            callback = p.get("on_click", p.get("on_change"))
            if callback is not None:
                if not isinstance(callback, str) or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", callback):
                    raise FlowImportError(f"{legacy_id} callback must be a symbolic identifier")
                inert_handlers.append(f"{legacy_id}:{callback}")

            component = "panel" if kind in {"Panel", "Grid"} else kind.lower()
            layout = "grid" if kind == "Grid" else "absolute"
            cols = p.get("cols", 0)
            if isinstance(cols, bool) or not isinstance(cols, int) or not 0 <= cols <= MAX_NODES:
                raise FlowImportError(f"{legacy_id}.cols must be an integer from 0 to {MAX_NODES}")
            project["nodes"].append({
                "id": next_id,
                "parent_id": parent_id,
                "component": component,
                "layout": layout,
                "frame": {"x": x, "y": y, "width": node_width, "height": node_height},                "min_width": 0,
                "min_height": 0,
                "max_width": _MAX_COORDINATE,
                "max_height": _MAX_COORDINATE,
                "gap": 0,
                "grid_columns": cols,
                "dock_edge": "none",
                "visible": True,
                "enabled": True,
                "text": text_value,
                "on_click": "",
                "event_message": "",
            })
            assigned_id = next_id
            id_rows.append(f"{legacy_id}={assigned_id}")
            next_id += 1
            if node.children and kind not in {"Panel", "Grid"}:
                raise FlowImportError(f"{kind} is a leaf and cannot contain children")
            add_nodes(node.children, assigned_id, depth=depth + 1)

    add_nodes(root_props.get("children", ()), 1, depth=1)
    state_summary = ", ".join(f"{key}={value!r}" for key, value in sorted(document.states.items()))
    details = [
        "Imported from the legacy standalone RPR UI Builder Flow format.",
        "Legacy callback references are metadata only; no handler was executed or bound.",
        f"Legacy flow: {document.flow_name}.",
    ]
    if state_summary:
        details.append(f"Legacy designer state: {state_summary}.")
    if style_rows:
        details.append("Legacy node colors (preserved metadata; not per-node native styling): " + "; ".join(style_rows) + ".")
    if control_rows:
        details.append("Legacy control values (metadata; edit in Studio to rebind): " + "; ".join(control_rows) + ".")
    if id_rows:
        details.append("Legacy-to-RGUI ids: " + "; ".join(id_rows) + ".")
    if inert_handlers:
        details.append("Inert callback names (not executed): " + "; ".join(inert_handlers) + ".")
    if palette:
        details.append(
            "Legacy palette: " + "; ".join(
                f"{key}={value}" for key, value in sorted(palette.items())
            ) + "."
        )
    details.append(
        "Legacy rendering hints: "
        f"stroke_px={root_props.get('stroke_px', 2)}, "
        f"radius_px={root_props.get('radius_px', 0)}, "
        f"shadows={root_props.get('shadows', False)}, "
        f"gradients={root_props.get('gradients', False)}."
    )
    description = " ".join(details)
    if len(description) > 2000:
        raise FlowImportError(
            "preserved legacy metadata exceeds the RGUI 2000-character description limit; "
            "reduce the source metadata or split the design before importing"
        )
    project["metadata"]["description"] = description
    project["metadata"]["theme"] = theme_name
    project["metadata"]["version"] = "legacy-flow-import/1"

    try:
        validate_project(project)
        resolve_project_layout(project)
    except (GuiBuilderProjectError, TypeError, ValueError) as exc:
        raise FlowImportError(f"legacy Flow UI cannot be represented as an RGUI project: {exc}") from exc
    return project


def load_theme_tokens(path: str | Path) -> dict[str, Any]:
    theme_path = Path(path)
    try:
        value = json.loads(theme_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise FlowImportError(f"cannot read theme tokens {theme_path}: {exc}") from exc
    if not isinstance(value, dict):
        raise FlowImportError("theme token file must be a JSON object")
    return value


def import_flow_file(
    source_path: str | Path,
    *,
    output_path: str | Path | None = None,
    theme_path: str | Path | None = None,
    write: bool = True,
) -> dict[str, Any]:
    path = Path(source_path)
    try:
        source = path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise FlowImportError(f"cannot read {path}: {exc}") from exc
    if theme_path is not None:
        selected_theme = Path(theme_path)
    else:
        theme_candidates = [parent / "theme.tokens.json" for parent in (path.parent, *path.parents[:3])]
        selected_theme = next((candidate for candidate in theme_candidates if candidate.is_file()), theme_candidates[0])
    theme_data = load_theme_tokens(selected_theme) if selected_theme.is_file() else None
    project = project_from_legacy_flow_source(
        source, theme_tokens=theme_data, filename=str(path)
    )
    if write:
        destination = Path(output_path) if output_path else path.with_suffix(".rgui.json")
        save_project(project, destination)
    return project


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Safely import legacy Flow UI .rpr sources into the Reaper RGUI Studio format"
    )
    parser.add_argument("source", type=Path, help="legacy .rpr source file or directory")
    parser.add_argument("--output", type=Path, help="output .rgui.json path or directory")
    parser.add_argument("--theme", type=Path, help="theme.tokens.json for a single source file")
    parser.add_argument("--check", action="store_true", help="validate without writing files")
    args = parser.parse_args(argv)

    if args.source.is_dir():
        if args.theme:
            parser.error("--theme is only valid when source is a file")
        sources = sorted(args.source.rglob("*.rpr"))
        if not sources:
            parser.error(f"no .rpr files found under {args.source}")
        output_root = args.output or args.source
        if not args.check:
            output_root.mkdir(parents=True, exist_ok=True)
        failed = 0
        for source_path in sources:
            relative = source_path.relative_to(args.source).with_suffix(".rgui.json")
            destination = output_root / relative
            try:
                project = import_flow_file(
                    source_path, output_path=destination, write=not args.check
                )
                print(f"OK  {source_path} -> {destination} ({len(project['nodes'])} nodes)")
            except (FlowImportError, GuiBuilderProjectError, OSError) as exc:
                failed += 1
                print(f"ERR {source_path}: {exc}", file=sys.stderr)
        return 1 if failed else 0

    if args.source.suffix.lower() != ".rpr":
        parser.error("source file must use the .rpr extension")
    try:
        project = import_flow_file(
            args.source,
            output_path=args.output,
            theme_path=args.theme,
            write=not args.check,
        )
    except (FlowImportError, GuiBuilderProjectError, OSError) as exc:
        print(f"reaper-flow-ui-import: {exc}", file=sys.stderr)
        return 2
    destination = args.output or args.source.with_suffix(".rgui.json")
    action = "Checked" if args.check else "Imported"
    print(f"{action} {args.source} -> {destination} ({len(project['nodes'])} nodes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())






