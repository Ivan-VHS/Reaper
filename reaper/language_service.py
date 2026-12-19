"""Versioned, error-tolerant editor services, isolated from compiler execution."""
from __future__ import annotations
from concurrent.futures import Future, ThreadPoolExecutor
from dataclasses import dataclass
from difflib import SequenceMatcher
from pathlib import Path
import re, threading
from .errors import ReaperError
from .diagnostics import diagnostic_from_error
from .diagnostic_catalog import explain_diagnostic
from .lexer import KEYWORD_ALIASES
from .parser import parse
from .syntax_profiles import keyword_spellings, resolve_syntax_profile
from .source import SourceBuffer

IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*|[^\W\d]\w*", re.UNICODE)
DECLARATIONS = {"make","vary","reg","craft","scenario","fn","let","const","struct","enum","type"}
DECL_ALIASES = {alias for alias, canonical in KEYWORD_ALIASES.items() if canonical in DECLARATIONS}
DECL = re.compile(r"\b(" + "|".join(map(re.escape, sorted(DECLARATIONS | DECL_ALIASES))) + r")\s+([\w]+)")
KEYWORDS = {"make","vary","change","craft","yield","emit","when","otherwise","each","in","loop","while","true","false","nothing","and","or","not","import","export","as"} | set(KEYWORD_ALIASES) | set(KEYWORD_ALIASES.values())
BUILTINS = {"text","number","length","range","map","keep","fold","sum","min","max","sort","reverse","unique","join","split","maza_status","maza_links","maza_refresh","maza_detach"}

@dataclass(frozen=True, slots=True)
class Span:
    line: int
    start: int
    end: int
    end_line: int | None = None

@dataclass(frozen=True, slots=True)
class Symbol:
    name: str
    kind: str
    uri: str
    span: Span

@dataclass(frozen=True, slots=True)
class Diagnostic:
    message: str
    severity: str
    span: Span
    code: str
    help: str | None = None
    source_span: SourceSpan | None = None
    stage: str = "language-service"
    syntax_mode: str | None = None

@dataclass(frozen=True, slots=True)
class Snapshot:
    uri: str
    version: int
    text: str

@dataclass(frozen=True, slots=True)
class Analysis:
    snapshot: Snapshot
    symbols: tuple[Symbol, ...]
    identifiers: tuple[tuple[str, Span], ...]
    diagnostics: tuple[Diagnostic, ...]

class LanguagePluginRegistry:
    """Lazy extension registry; factories run only when a matching file opens."""
    def __init__(self):
        self._factories = {}
        self._instances = {}
        self._lock = threading.RLock()
    def register(self, language_id, extensions, factory):
        with self._lock:
            for ext in extensions: self._factories[ext.lower()] = (language_id, factory)
    def activate(self, filename):
        with self._lock:
            entry = self._factories.get(Path(filename).suffix.lower())
            if not entry: return None
            language_id, factory = entry
            if language_id not in self._instances: self._instances[language_id] = factory()
            return self._instances[language_id]

def _offset(text, pos):
    lines = text.splitlines(keepends=True)
    line = max(0, min(pos["line"], len(lines)))
    if line == len(lines): return len(text)
    prefix, units, index, target = lines[line], 0, 0, max(0, pos["character"])
    while index < len(prefix) and units < target:
        units += len(prefix[index].encode("utf-16-le")) // 2
        index += 1
    return sum(map(len, lines[:line])) + index

def _source_position(text, offset):
    """Convert a Python code-point offset to a zero-based source position."""
    offset = max(0, min(int(offset), len(text)))
    row = text.count("\n", 0, offset)
    line_start = text.rfind("\n", 0, offset) + 1
    return row, offset - line_start


def _span_from_offsets(text, start, end):
    start_row, start_character = _source_position(text, start)
    end_row, end_character = _source_position(text, end)
    return Span(start_row, start_character, end_character, end_row)

def _scan(snapshot):
    profile = resolve_syntax_profile(filename=snapshot.uri)
    declaration_spellings = DECLARATIONS | {
        alias for alias, canonical in profile.keyword_aliases.items()
        if canonical in DECLARATIONS
    }
    declaration_pattern = re.compile(
        r"\b(" + "|".join(map(re.escape, sorted(declaration_spellings))) + r")\s+([\w]+)"
    )
    symbols, identifiers, diagnostics, stack = [], [], [], []
    buffer = SourceBuffer.from_text(snapshot.text, snapshot.uri, syntax_mode=profile.profile_id)
    for row, source in enumerate(buffer.text.splitlines()):
        clean = re.sub(r'"(?:\\.|[^"\\])*"|#.*$', lambda m: " " * len(m.group()), source)
        for match in IDENT.finditer(clean):
            identifiers.append((match.group(), Span(row, match.start(), match.end())))
        for match in declaration_pattern.finditer(clean):
            name = match.group(2)
            canonical = profile.keyword_aliases.get(match.group(1), match.group(1))
            kind = "function" if canonical in {"craft", "fn"} else "variable"
            symbols.append(Symbol(name, kind, snapshot.uri,
                                  Span(row, match.start(2), match.end(2))))
        for col, char in enumerate(clean):
            if char in "([{": stack.append((char, row, col))
            elif char in ")]}":
                expected = {")":"(", "]":"[", "}":"{"}[char]
                if stack and stack[-1][0] == expected: stack.pop()
                else:
                    source_span = buffer.span(
                        buffer.line_index.line_starts[row] + col,
                        buffer.line_index.line_starts[row] + col + 1,
                    )
                    diagnostics.append(Diagnostic(
                        "неочікуваний закривальний роздільник" if profile.locale == "uk" else "unexpected closing delimiter", "error",
                        Span(row, col, col + 1), "RPR-E0014",
                        "Зіставте закривальну дужку з відкривальною або приберіть зайву." if profile.locale == "uk" else "Close the matching opener or remove the extra closing delimiter.",
                        source_span, "parser", source_span.syntax_mode,
                    ))
    for char, row, col in stack:
        source_span = buffer.span(
            buffer.line_index.line_starts[row] + col,
            buffer.line_index.line_starts[row] + col + 1,
        )
        diagnostics.append(Diagnostic(
            ("незакрита дужка " if profile.locale == "uk" else "unclosed delimiter ") + char, "hint",
            Span(row, col, col + 1), "RPR-W0001",
            "Додайте відповідну закривальну дужку або приберіть незавершену відкривальну." if profile.locale == "uk" else "Add the matching closing delimiter, or remove the incomplete opener.",
            source_span, "parser", source_span.syntax_mode,
        ))
    try:
        tree = parse(snapshot.text, snapshot.uri)
        from .typecheck import TypeChecker
        checked = TypeChecker(snapshot.uri).check(tree)
        for item in checked.diagnostics:
            if item.span is not None:
                source_span = _span_from_offsets(
                    snapshot.text, item.span.start, item.span.end
                )
            else:
                start = max(0, item.column - 1)
                source_span = Span(max(0, item.line - 1), start, start + 1)
            diagnostics.append(Diagnostic(
                item.message,
                item.severity,
                source_span,
                item.code,
                (explain_diagnostic(item.code, profile.locale) or {}).get("help"),
                source_span,
                "typecheck",
                getattr(source_span, "syntax_mode", buffer.syntax_mode),
            ))
    except (ReaperError, ValueError) as error:
        raw = str(error)
        parts = raw.rsplit(":", 3)
        try:
            row, column, message = int(parts[-3]) - 1, int(parts[-2]) - 1, parts[-1].strip()
        except (ValueError, IndexError):
            row, column, message = 0, 0, raw
        source_span = getattr(error, "span", None)
        if source_span is not None:
            source_range = _span_from_offsets(
                snapshot.text, source_span.start, source_span.end
            )
        else:
            source_range = Span(
                max(0, row), max(0, column), max(0, column) + 1
            )
        code = "RPR-E0001" if isinstance(error, LexError) else "RPR-E0013"
        definition = explain_diagnostic(code, profile.locale)
        diagnostics.append(Diagnostic(
            message,
            "error",
            source_range,
            code,
            definition["help"] if definition else None,
        ))
    return Analysis(snapshot, tuple(symbols), tuple(identifiers), tuple(diagnostics))

class LanguageService:
    """Fast document updates; stale background analyses are never published."""
    def __init__(self, workers=1):
        self._docs, self._results, self._jobs = {}, {}, {}
        self._lock = threading.RLock()
        self._pool = ThreadPoolExecutor(max_workers=max(1,workers), thread_name_prefix="reaper-index")
    def open(self, uri, text, version=1):
        snap = Snapshot(uri, version, text)
        with self._lock: self._docs[uri] = snap
        self.schedule(snap)
        return snap
    def change(self, uri, version, edits):
        with self._lock:
            old = self._docs[uri]
            if version <= old.version: return old
            text = old.text
            for edit in edits:
                replacement = edit["text"]
                if "range" not in edit: text = replacement
                else:
                    start, end = edit["range"]["start"], edit["range"]["end"]
                    a, b = _offset(text,start), _offset(text,end)
                    if b < a: raise ValueError("invalid edit range")
                    text = text[:a] + replacement + text[b:]
            snap = Snapshot(uri, version, text)
            self._docs[uri] = snap
        self.schedule(snap)
        return snap
    def schedule(self, snap):
        with self._lock:
            previous = self._jobs.get(snap.uri)
            if previous: previous.cancel()
            job = self._pool.submit(_scan, snap)
            self._jobs[snap.uri] = job
            job.add_done_callback(lambda f, s=snap: self._publish(s,f))
            return job
    def _publish(self, snap, job):
        if job.cancelled(): return
        try: result = job.result()
        except Exception: return
        with self._lock:
            if self._docs.get(snap.uri) == snap: self._results[snap.uri] = result
    def analyze(self, uri):
        with self._lock: snap = self._docs[uri]
        result = _scan(snap)
        with self._lock:
            if self._docs.get(uri) == snap: self._results[uri] = result
        return result
    def result(self, uri):
        with self._lock: return self._results.get(uri)
    def completion(self, uri, prefix=""):
        result = self.result(uri) or self.analyze(uri)
        names = {s.name:s.kind for s in result.symbols}
        for name,_ in result.identifiers: names.setdefault(name,"variable")
        for name in KEYWORDS | keyword_spellings(filename=result.snapshot.uri):
            names.setdefault(name,"keyword")
        for name in BUILTINS: names.setdefault(name,"function")
        ranked = sorted(names, key=lambda n:(not n.startswith(prefix),
                         -SequenceMatcher(None,prefix,n).ratio(), n.casefold()))
        return [{"label":n,"kind":names[n],"sortText":f"{i:04d}"} for i,n in enumerate(ranked[:100])]
    def workspace_symbols(self, query="", limit=1000):
        """Return declarations from currently open documents in stable order.

        The index is intentionally limited to editor buffers. It does not walk
        the filesystem, load unopened files, or execute project code.
        """
        if not isinstance(query, str):
            raise TypeError("workspace symbol query must be text")
        if isinstance(limit, bool) or not isinstance(limit, int) or not 1 <= limit <= 5000:
            raise ValueError("workspace symbol limit must be between 1 and 5000")
        needle = query.casefold()
        with self._lock:
            snapshots = tuple(sorted(
                self._docs.values(), key=lambda snapshot: snapshot.uri.casefold()
            ))
        matches = []
        for snapshot in snapshots:
            analysis = _scan(snapshot)
            for symbol in analysis.symbols:
                if not needle or needle in symbol.name.casefold():
                    matches.append((analysis.snapshot, symbol))
        matches.sort(key=lambda item: (
            item[0].uri.casefold(), item[1].name.casefold(),
            item[1].span.line, item[1].span.start,
        ))
        return matches[:limit]

    def definition(self, uri, name):
        result = self.result(uri) or self.analyze(uri)
        return next((s for s in result.symbols if s.name == name), None)

    def workspace_definitions(self, query="", limit=1000):
        """Return matching declarations from all open editor buffers."""
        return [symbol for _snapshot, symbol in self.workspace_symbols(query, limit)]

    def workspace_references(self, name):
        """Return matching identifier spans from all open editor buffers."""
        if not isinstance(name, str) or not name:
            raise ValueError("workspace reference name must be non-empty text")
        with self._lock:
            snapshots = tuple(sorted(
                self._docs.values(), key=lambda snapshot: snapshot.uri.casefold()
            ))
        references = []
        for snapshot in snapshots:
            analysis = _scan(snapshot)
            references.extend(
                (snapshot.uri, span)
                for value, span in analysis.identifiers
                if value == name
            )
        return references
    def references(self, uri, name):
        result = self.result(uri) or self.analyze(uri)
        return [span for value,span in result.identifiers if value == name]
    def rename(self, uri, name, replacement):
        active_keywords = KEYWORDS | keyword_spellings(filename=uri)
        if not IDENT.fullmatch(replacement) or replacement in active_keywords or replacement in BUILTINS:
            raise ValueError("replacement must be a non-keyword identifier")
        return [(span,replacement) for span in self.references(uri,name)]
    def close(self, uri):
        with self._lock:
            self._docs.pop(uri,None); self._results.pop(uri,None)
            job = self._jobs.pop(uri,None)
            if job: job.cancel()
    def shutdown(self):
        self._pool.shutdown(wait=True, cancel_futures=True)
