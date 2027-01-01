"""Pure, testable editor services used by Reaper Studio."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import re
from collections.abc import Iterable, Mapping
from typing import Any, Iterator

from .syntax_profiles import keyword_spellings, resolve_syntax_profile, CORE_KEYWORDS

SOURCE_EXTENSIONS = frozenset({".rpr", ".rpr2", ".most", ".most-uk", ".rclass", ".rflow", ".ka", ".js", ".mjs", ".cjs"})
IGNORED_DIRECTORIES = frozenset({"__pycache__", "node_modules", "build", "dist", ".venv"})
KEYWORDS = frozenset({
    "make", "vary", "change", "craft", "yield", "emit", "when", "otherwise",
    "each", "in", "loop", "while", "true", "false", "nothing", "and", "or",
    "not", "attempt", "recover", "finally", "throw", "raise", "fail", "module", "import", "as", "pub", "export", "fn", "struct", "enum",
    "trait", "impl", "type", "const", "let", "mut", "return", "if", "else",
    "match", "case", "region", "raw", "arena", "signal", "async", "await", "test",
    "comptime", "requires", "ensures", "unsafe", "extern", "drop", "where",
    "for", "break", "continue", "defer", "пусть", "переменная", "изменить",
    "функция", "вернуть", "вывести", "если", "иначе", "для", "в", "цикл",
    "пока", "истина", "ложь", "ничего", "и", "или", "не", "импорт",
    "экспорт", "как", "попытка", "обработать", "наконец", "бросить", "модуль", "публичный", "процедура", "структура",
    "перечисление", "типаж", "реализация", "тип", "константа", "связать",
    "изменяемый", "возврат", "условие", "альтернатива", "выбор", "область",
    "сырой", "арена", "сигнал", "асинхронно", "ожидать", "тест",
    "вычислить_при_сборке", "требует", "гарантирует", "небезопасно",
    "внешний", "где", "уничтожить", "для_каждого", "прервать",
    "продолжить", "отложить",
    "случай", "при_условии", "вибір", "випадок", "за_умови",
    "спробувати", "обробити", "нарешті", "кинути",
})
_TOKEN_PATTERN = re.compile(
    r'(?P<comment>//[^\n]*|/\*[\s\S]*?\*/)'
    r'|(?P<string>"(?:\\.|[^"\\])*")'
    r'|(?P<number>\b(?:0x[0-9A-Fa-f]+|[0-9]+(?:\.[0-9]+)?)\b)'
    r'|(?P<identifier>[^\W\d]\w*)',
    re.UNICODE,
)



# Canonical semantic role groups for Reaper Spectrum. These names are
# presentation metadata; they do not alter parser/runtime acceptance.
_REAPER_CONSTANTS = frozenset({"true", "false", "nothing"})
_REAPER_DECLARATIONS = frozenset({"make", "vary", "change", "craft", "reg", "scenario"})
_REAPER_CONTROL = frozenset({
    "yield", "emit", "when", "otherwise", "each", "in", "loop", "while",
    "continue", "and", "or", "not", "attempt", "recover", "finally", "throw",
    "raise", "fail", "match", "case",
})
_REAPER_IMPORTS = frozenset({"import", "export", "as"})
_REAPER_TYPES = frozenset({
    "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "isize",
    "usize", "f32", "f64", "bool", "string", "unit", "option", "result",
    "Int", "Float", "Number", "Text", "Bool", "Unit", "Result", "Option",
    "List", "Map",
})
_REAPER_BUILTINS = frozenset(BUILTIN_ARITY) | frozenset({
    "ok", "err", "some", "none", "result_is_ok", "result_is_err",
    "result_value", "result_error", "option_is_some", "option_is_none",
    "option_value", "option_or", "len", "min", "max", "first", "last",
    "has_key", "get", "contains", "starts_with", "ends_with",
})
DIAGNOSTIC_SEVERITIES = frozenset({"error", "warning", "information", "hint"})


@dataclass(frozen=True, slots=True)
class IdeDiagnostic:
    """Stable IDE diagnostic record with one-based source coordinates."""

    file: str
    start_line: int
    start_column: int
    end_line: int
    end_column: int
    severity: str
    code: str
    message: str

    def as_dict(self) -> dict[str, Any]:
        return {
            "file": self.file,
            "range": {
                "start": {"line": self.start_line, "column": self.start_column},
                "end": {"line": self.end_line, "column": self.end_column},
            },
            "severity": self.severity,
            "code": self.code,
            "message": self.message,
        }


def normalize_diagnostics(
    source_file: str | Path,
    diagnostics: Iterable[Any],
) -> tuple[IdeDiagnostic, ...]:
    """Normalize compiler-owned diagnostics without inventing semantic ranges.

    The current typechecker exposes a point location rather than a source span,
    so the end position equals the start position until the compiler provides a
    real range. Coordinates remain one-based, matching native diagnostics and
    the Tk editor contract.
    """
    file_name = str(source_file)
    normalized: list[IdeDiagnostic] = []

    def field(item: Any, name: str, default: Any = None) -> Any:
        if isinstance(item, Mapping):
            return item.get(name, default)
        return getattr(item, name, default)

    def positive_position(value: Any, fallback: int) -> int:
        if isinstance(value, bool):
            return fallback
        try:
            position = int(value)
        except (TypeError, ValueError, OverflowError):
            return fallback
        return max(1, position)

    for item in diagnostics:
        line = positive_position(field(item, "line", 1), 1)
        column = positive_position(field(item, "column", 1), 1)
        end_line = positive_position(field(item, "end_line", line), line)
        end_column = positive_position(field(item, "end_column", column), column)
        if (end_line, end_column) < (line, column):
            end_line, end_column = line, column

        severity = str(field(item, "severity", "error")).lower()
        if severity not in DIAGNOSTIC_SEVERITIES:
            severity = "error"
        code = str(field(item, "code", "RPR-UNKNOWN")).strip() or "RPR-UNKNOWN"
        message = str(field(item, "message", ""))

        normalized.append(IdeDiagnostic(
            file=file_name,
            start_line=line,
            start_column=column,
            end_line=end_line,
            end_column=end_column,
            severity=severity,
            code=code,
            message=message,
        ))

    return tuple(sorted(
        normalized,
        key=lambda diagnostic: (
            diagnostic.start_line,
            diagnostic.start_column,
            diagnostic.severity,
            diagnostic.code,
            diagnostic.message,
        ),
    ))


@dataclass(frozen=True, slots=True)
class HighlightSpan:
    kind: str
    start: int
    end: int
    role: str | None = None


@dataclass(frozen=True, slots=True)
class ProjectEntry:
    path: Path
    is_directory: bool
    depth: int


_REAPER_DECLARATIONS = frozenset({"make", "vary", "change", "craft", "reg", "scenario"})
_REAPER_CONTROL = frozenset({
    "yield", "emit", "when", "otherwise", "each", "in", "loop", "while",
    "continue", "and", "or", "not",
})
_REAPER_IMPORTS = frozenset({"import", "export", "as"})
_REAPER_CONSTANTS = frozenset({"true", "false", "nothing"})
_REAPER_TYPES = frozenset({
    "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "f32", "f64",
    "bool", "string", "unit", "option", "result",
})
_REAPER_BUILTINS = frozenset({
    "absolute_path",
    "accumulate",
    "aggregate",
    "amplify",
    "analysis_empty",
    "angle_between",
    "app_run",
    "ask",
    "assert",
    "calculate",
    "capsule_checkpoint",
    "capsule_list",
    "capsule_load",
    "capsule_restore",
    "capsule_save",
    "capsule_verify",
    "cartesianize",
    "chebyshev_distance",
    "chunk",
    "combine",
    "combine_variances",
    "compound",
    "compute",
    "concat",
    "consent_check",
    "consent_revoke",
    "contains",
    "convolve",
    "cosine_similarity",
    "couple",
    "cross_multiply",
    "de_gua_area",
    "distribute",
    "divmod_euclidean",
    "embedded_build_plan",
    "embedded_inspect",
    "embedded_profile",
    "embedded_targets",
    "embedded_toolchain",
    "ends_with",
    "err",
    "euclidean_distance",
    "euclidean_divmod",
    "expand",
    "exponentiate",
    "extend",
    "factorize",
    "ffi_bind",
    "ffi_close",
    "ffi_open",
    "file_close",
    "file_open",
    "file_read",
    "file_write",
    "filter",
    "first",
    "flatten",
    "fold",
    "fuse",
    "get",
    "has_key",
    "heap_collect",
    "heap_stats",
    "hyperbolic_hypotenuse",
    "impact_catalog",
    "impact_profile",
    "impact_rank",
    "impact_search",
    "is_divisible",
    "is_finite",
    "is_orthogonal",
    "iterate",
    "join",
    "keep",
    "kind",
    "law_of_cosines",
    "len",
    "lower",
    "manhattan_distance",
    "map",
    "map_alter",
    "map_err",
    "map_new",
    "map_ok",
    "map_values",
    "max_or",
    "maza_detach",
    "maza_links",
    "maza_refresh",
    "maza_status",
    "metric_dot",
    "minkowski_interval",
    "multiply",
    "none",
    "normalize_vector",
    "number",
    "octa8_assert_kind",
    "octa8_digest",
    "octa8_kind",
    "octa8_map",
    "octa8_pack",
    "octa8_unpack",
    "octa8_validate",
    "ok",
    "oplage_compare",
    "oplage_gpu_load",
    "oplage_gpu_normalize",
    "oplage_metrics",
    "option_is_none",
    "option_is_some",
    "option_or",
    "option_value",
    "pair",
    "parse_rfc3339",
    "parseval_energy",
    "partition",
    "path_exists",
    "path_is_dir",
    "path_is_file",
    "path_join",
    "path_name",
    "path_stem",
    "path_suffix",
    "product",
    "proportional_split",
    "push",
    "pytyliki_analyze_file",
    "pytyliki_benchmark",
    "pytyliki_cpu_profile",
    "pytyliki_distance",
    "pytyliki_dot",
    "pytyliki_embedded_budget",
    "pytyliki_embedded_inspect",
    "pytyliki_embedded_profiles",
    "pytyliki_embedded_targets",
    "pytyliki_norm",
    "pytyliki_open",
    "pytyliki_orthogonal",
    "pytyliki_plugin_catalog",
    "pytyliki_plugin_info",
    "pytyliki_write_json",
    "quadratic_form",
    "quotient",
    "range",
    "read_json",
    "reciprocal_altitude",
    "reduce",
    "region_begin",
    "region_end",
    "remainder",
    "replace",
    "research_kernel_catalog",
    "research_kernel_plan",
    "resource_stats",
    "rest",
    "result_error",
    "result_is_err",
    "result_is_ok",
    "result_value",
    "reverse",
    "say",
    "scale_values",
    "size",
    "some",
    "sort_by",
    "sorted",
    "spherical_hypotenuse",
    "split",
    "split_limit",
    "squared_euclidean_distance",
    "starts_with",
    "stream",
    "sum",
    "take",
    "text",
    "to_float",
    "to_int",
    "to_str",
    "token_catalog",
    "token_info",
    "token_is_reserved",
    "trim",
    "try_float",
    "try_int",
    "try_rfc3339",
    "unique",
    "unit_circle_residual",
    "upper",
    "vector_centroid",
    "vector_norm",
    "vector_normalize",
    "vector_projection",
    "ventusample_compare",
    "ventusample_metrics",
    "with_file",
    "write_json",
    "zip3_ok",
    "zip_ok",
})
_REAPER_TOKEN_PATTERN = re.compile(
    r'(?P<comment>\#[^\n]*)'
    r'|(?P<string>"(?:\\.|[^"\\\n])*")'
    r'|(?P<number>[0-9]+(?:\.[0-9]+)?)'
    r'|(?P<identifier>[^\W\d]\w*)'
    r'|(?P<operator>::|:=|==|!=|<=|>=|//|\*\*|\+\+|\.\.|->|\|>|[+\-*/%<>=!])'
    r'|(?P<punctuation>[()\\[\\]{},;.:])',
    re.UNICODE,
)


def _reaper_highlight_spans(
    source: str,
    filename: str,
    syntax: str | None,
) -> tuple[HighlightSpan, ...]:
    """Color implemented Reaper syntax separately from catalogued reserved words."""
    profile = resolve_syntax_profile(syntax, filename)
    aliases = profile.keyword_aliases
    spans: list[HighlightSpan] = []
    previous_word = ""
    awaiting_function_name = False
    awaiting_parameters = False
    parameter_depth = 0
    type_context = False
    generic_depth = 0

    for match in _REAPER_TOKEN_PATTERN.finditer(source):
        value = match.group()
        kind = match.lastgroup or "identifier"
        canonical = aliases.get(value, value)
        role: str | None = None

        if kind == "comment":
            role = "comment"
        elif kind == "string":
            cursor = 0
            for escape in re.finditer(r'\\.', value):
                if escape.start() > cursor:
                    spans.append(HighlightSpan(
                        "string", match.start() + cursor,
                        match.start() + escape.start(), "string"
                    ))
                escape_value = escape.group()
                escape_role = (
                    "escape" if re.fullmatch(r'\\[nrt"\\]', escape_value)
                    else "invalid"
                )
                spans.append(HighlightSpan(
                    escape_role, match.start() + escape.start(),
                    match.start() + escape.end(), escape_role
                ))
                cursor = escape.end()
            if cursor == 0:
                spans.append(HighlightSpan("string", match.start(), match.end(), "string"))
            elif cursor < len(value):
                spans.append(HighlightSpan(
                    "string", match.start() + cursor, match.end(), "string"
                ))
            previous_word = ""
            continue
        elif kind == "number":
            role = "number"
        elif kind == "operator":
            role = "pipeline" if value == "::" else "operator"
            if value == "->":
                type_context = True
                generic_depth = 0
            elif type_context and value == "<":
                generic_depth += 1
            elif type_context and value == ">" and generic_depth:
                generic_depth -= 1
            elif value == ":=":
                type_context = False
                generic_depth = 0
        elif kind == "punctuation":
            role = "punctuation"
            if value == ":":
                type_context = True
                generic_depth = 0
            elif value == "{":
                type_context = False
                generic_depth = 0
            elif type_context and value in {",", ")"} and generic_depth == 0:
                type_context = False
            if value == "(" and awaiting_parameters:
                parameter_depth = 1
                awaiting_parameters = False
            elif value == "(" and parameter_depth:
                parameter_depth += 1
            elif value == ")" and parameter_depth:
                parameter_depth -= 1
        elif kind == "identifier":
            if canonical in _REAPER_CONSTANTS:
                role = "constant"
            elif canonical in _REAPER_DECLARATIONS:
                role = "declaration"
                awaiting_function_name = canonical in {"craft", "scenario"}
            elif canonical in _REAPER_CONTROL:
                role = "control"
            elif canonical in _REAPER_IMPORTS:
                role = "import"
            elif type_context or canonical in _REAPER_TYPES or (canonical[:1].isupper() and canonical in {"Int","Float","Number","Text","Bool","Unit","Result","Option","List","Map"}):
                role = "type"
            elif canonical in _REAPER_BUILTINS:
                role = "builtin"
            elif canonical in CORE_KEYWORDS or value in KEYWORDS:
                role = "reserved"
            elif awaiting_function_name:
                role = "function"
                awaiting_function_name = False
                awaiting_parameters = True
            elif parameter_depth:
                role = "parameter"
            elif previous_word == ".":
                role = "property"
            elif re.match(r'\\s*\\(', source[match.end():]):
                role = "function"
            else:
                role = "identifier"

        if role is not None:
            broad_kind = (
                "keyword" if role in {
                    "declaration", "control", "import", "reserved"
                } else role
            )
            spans.append(HighlightSpan(broad_kind, match.start(), match.end(), role))

        if kind == "identifier":
            previous_word = canonical
        elif kind == "punctuation" and value == ".":
            previous_word = "."
        elif kind == "punctuation" and value in {",", ";", "(", ")", "[", "]", "{", "}"}:
            previous_word = ""
        elif kind == "operator":
            previous_word = ""

    return tuple(spans)

def highlight_spans(
    source: str,
    filename: str = "<memory>",
    syntax: str | None = None,
) -> tuple[HighlightSpan, ...]:
    """Return profile-aware, non-overlapping spans with optional semantic roles.

    The historical generic highlighter remains unchanged for in-memory and
    non-Reaper documents. Reaper-family files use the canonical lexical comment
    marker (#) and distinguish executable syntax from catalog-only reserved words.
    """
    extension = Path(filename).suffix.casefold()
    selected = str(syntax or "").casefold()
    if extension in {".rpr", ".most", ".most-uk", ".rflow"} or selected in {
        "reaper", "reaper-flow", "most-ru", "most-uk"
    }:
        return _reaper_highlight_spans(source, filename, syntax)

    spans: list[HighlightSpan] = []
    active_keywords = KEYWORDS | keyword_spellings(syntax, filename)
    for match in _TOKEN_PATTERN.finditer(source):
        kind = match.lastgroup
        if kind == "identifier" and match.group() in active_keywords:
            kind = "keyword"
        if kind in {"keyword", "string", "number", "comment"}:
            spans.append(HighlightSpan(kind, match.start(), match.end()))
    return tuple(spans)


def iter_project_entries(
    root: Path,
    *,
    max_depth: int = 5,
    max_entries: int = 2000,
) -> Iterator[ProjectEntry]:
    """Yield a deterministic, bounded source-file tree without following symlinks."""
    if max_depth < 0 or max_entries < 1:
        raise ValueError("project tree limits must be non-negative depth and positive entries")
    root = Path(root)
    emitted = 0

    def walk(folder: Path, depth: int) -> Iterator[ProjectEntry]:
        nonlocal emitted
        if depth >= max_depth or emitted >= max_entries:
            return
        try:
            children = sorted(folder.iterdir(), key=lambda item: (not item.is_dir(), item.name.casefold()))
        except OSError:
            return
        for child in children:
            if emitted >= max_entries:
                return
            if child.name.startswith(".") or child.is_symlink():
                continue
            is_directory = child.is_dir()
            if is_directory and child.name in IGNORED_DIRECTORIES:
                continue
            if not is_directory and child.suffix.lower() not in SOURCE_EXTENSIONS:
                continue
            emitted += 1
            yield ProjectEntry(child, is_directory, depth + 1)
            if is_directory:
                yield from walk(child, depth + 1)

    yield from walk(root, 0)
