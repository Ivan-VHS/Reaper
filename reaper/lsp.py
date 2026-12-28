"""Small stdio JSON-RPC LSP bridge for Reaper Studio."""
from __future__ import annotations

import json
import re
import sys
from .language_service import BUILTINS, KEYWORDS, LanguageService, Span, _offset
from .lexer import KEYWORD_ALIASES
from .formatter import format_document
from .source import SourceBuffer, Span as SourceSpan
from .ide_support import highlight_spans

SEMANTIC_TOKEN_TYPES = [
    "namespace", "type", "class", "enum", "interface", "struct",
    "typeParameter", "parameter", "variable", "property", "enumMember",
    "event", "function", "method", "macro", "keyword", "modifier",
    "comment", "string", "number", "regexp", "operator", "decorator",
]
SEMANTIC_TOKEN_MODIFIERS = [
    "declaration", "readonly", "static", "deprecated", "abstract",
    "async", "modification", "documentation", "defaultLibrary",
]
_SEMANTIC_TOKEN_RE = re.compile(
    r'"(?:\\.|[^"\\])*"|#.*$|(?:\d+(?:\.\d+)?)|'
    r'(?:[A-Za-z_][A-Za-z0-9_]*|[^\W\d]\w*)|'
    r'(?:~>|::|:=|==|!=|<=|>=|\*\*|//|[+\-*/%<>=!{}()[\],.:])',
    re.UNICODE,
)
_DECLARATION_KEYWORDS = {"make", "vary", "craft", "fn", "let", "const", "функция", "процедура", "пусть", "переменная", "связать"}

HOVER = {
    "make": "Immutable binding: `make name := expression`.",
    "vary": "Mutable binding: `vary name := expression`.",
    "change": "Reassign a mutable binding: `change name := expression`.",
    "craft": "Function declaration: `craft name(parameters) { ... }`.",
    "yield": "Return a value from a function.",
    "emit": "Write a value to the program output.",
    "when": "Conditional statement; may be followed by `otherwise`.",
    "match": "Select the first matching literal, binding, list, map or variant pattern.",
    "case": "One pattern arm inside a match statement; an optional if guard may follow the pattern.",
    "if": "Optional boolean guard on a match case.",
    "each": "Iterate over a collection.",
    "loop": "Repeat while a condition is true.",
    "attempt": "Execute a block and recover language runtime errors.",
    "recover": "Catch all failures with `recover failure { ... }`, or filter by kind with `recover glitch failure { ... }`. Typed handlers run in source order; a catch-all handler must be last.",
    "finally": "Run cleanup after success, recovery, an uncaught error or early return.",
    "throw": "Raise a catchable language runtime error from a value.",
    "raise": "English alias for `throw`; raise a catchable Reaper runtime failure.",
    "fail": "English alias for `throw`; raise a catchable Reaper runtime failure.",
    "error": "Generic runtime failure; use `error(message)` to raise it.",
    "bug": "Programming defect: non-retryable failure, action inspect-source.",
    "glitch": "Transient failure: retryable failure, action retry-with-bounded-backoff. Reaper never retries automatically.",
    "mistake": "Invalid input or incorrect usage: non-retryable; correct the input.",
    "fault": "Environment or resource failure: restore the resource/environment before retrying.",
    "flaw": "Design or invariant failure: review the logic or invariant.",
    "defect": "Component contract failure: repair the violated component contract.",
    "blunder": "Incorrect call sequence or API usage: correct the call order.",
    "screwup": "Operational or procedural mishap: non-retryable; correct the procedure.",
    "issue": "Warning-severity condition represented as a catchable failure.",
    "error_kind": "Return the typed failure kind from a value bound by recover.",
    "error_code": "Return the stable diagnostic code from a recovered failure.",
    "error_retryable": "Return whether the failure is classified as retryable; this does not retry it.",
    "error_severity": "Return the severity metadata from a recovered failure.",
    "error_action": "Return the recommended handling action from a recovered failure.",
    "попытка": "Выполнить блок с обработкой ошибок языка.",
    "обработать": "Обработать ошибку языка; переменная содержит текст диагностики.",
    "вибір": "Почати зіставлення значення з упорядкованими case-гілками.",
    "випадок": "Один шаблонний блок усередині вибору.",
    "за_умови": "Додаткова булева умова для case-гілки.",
    "спробувати": "Виконати блок, у якому може виникнути помилка.",
    "обробити": "Перехопити помилку та виконати recovery-блок.",
    "нарешті": "Виконати очищення після успіху або помилки.",
    "кинути": "Створити перехоплювану помилку з переданого значення.",
    "случай": "One pattern arm inside a `match` statement.",
    "при_условии": "Дополнительная булева проверка для ветви `case`.",
    "наконец": "Выполнить очистку после успеха, ошибки или раннего возврата.",
    "бросить": "Создать перехватываемую ошибку языка из значения.",
    "~>": "Flow operator: pass the left value to the next operation.",
    "+-": "ZDMO Zero Balance: requires two equal finite numeric operands and returns zero; unequal values are a runtime error.",
    "--": "ZDMO Double Dash: checked paired debit, defined as left - (2 * right). This is the infix form; the reserved prefix composition marker is unchanged.",
    "=+": "ZDMO Medal Assignment: wraps the left value in an immutable medal record. Specification fields: rank, reason, optional id.",
    "=$=": "ZDMO Obscura Accretion: reserves a bounded scratch allocation with a finite TTL and a release receipt; it is not a memory leak.",
}

class LspServer:
    def __init__(self):
        self.service = LanguageService()
        self.notifications = []
        self.exit_requested = False

    def _notify(self, method, params):
        self.notifications.append({"jsonrpc": "2.0", "method": method, "params": params})

    def drain_notifications(self):
        pending, self.notifications = self.notifications, []
        return pending

    def _range(self, text, span: Span | SourceSpan):
        if isinstance(span, SourceSpan):
            buffer = SourceBuffer.from_text(text)
            start_line, start_character = buffer.line_index.lsp_position(span.start)
            end_line, end_character = buffer.line_index.lsp_position(span.end)
            return {
                "start": {"line": start_line, "character": start_character},
                "end": {"line": end_line, "character": end_character},
            }

        lines = text.splitlines()
        start_line = span.line
        end_line = span.end_line if span.end_line is not None else span.line
        start_text = lines[start_line] if 0 <= start_line < len(lines) else ""
        end_text = lines[end_line] if 0 <= end_line < len(lines) else ""
        start = len(start_text[:span.start].encode("utf-16-le")) // 2
        end = len(end_text[:span.end].encode("utf-16-le")) // 2
        return {
            "start": {"line": start_line, "character": start},
            "end": {"line": end_line, "character": end},
        }

    def _publish(self, uri):
        analysis = self.service.analyze(uri)
        diagnostics = [{
            "range": self._range(
                analysis.snapshot.text, item.source_span or item.span
            ),
            "severity": {"error": 1, "warning": 2, "information": 3, "hint": 4}.get(item.severity, 1),
            "source": "reaper",
            "code": item.code,
            "message": item.message,
            **({
                "data": {
                    **({"help": item.help} if item.help else {}),
                    "stage": item.stage,
                    "syntax_mode": item.syntax_mode,
                    **({"span": item.source_span.to_dict()} if item.source_span else {}),
                    **({"details": item.details} if item.details else {}),
                }
            } if item.help or item.source_span or item.details else {}),
        } for item in analysis.diagnostics]
        self._notify("textDocument/publishDiagnostics", {
            "uri": uri, "version": analysis.snapshot.version, "diagnostics": diagnostics
        })

    def _effect_contract_edit(self, source, function_name, required_effects):
        """Build a narrow source edit for a missing effects(...) annotation."""
        if not isinstance(function_name, str) or not function_name:
            return None
        if not isinstance(required_effects, list):
            return None
        effects = []
        for item in required_effects:
            if not isinstance(item, str) or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", item):
                return None
            if item not in effects:
                effects.append(item)

        # Mask strings and comments so examples cannot be selected as edit targets.
        masked = re.sub(
            r'"(?:\\.|[^"\\])*"|#.*$',
            lambda match: " " * len(match.group(0)),
            source,
            flags=re.MULTILINE,
        )
        spellings = {"craft"} | {
            alias for alias, canonical in KEYWORD_ALIASES.items()
            if canonical == "craft"
        }
        keyword_pattern = "|".join(re.escape(item) for item in sorted(spellings, key=len, reverse=True))
        declaration = re.compile(
            r"\b(?:" + keyword_pattern + r")\s+" + re.escape(function_name) +
            r"\b(?P<header>[^{}]*)(?P<brace>\{)",
            re.UNICODE,
        )
        match = declaration.search(masked)
        if match is None:
            return None
        header_start = match.start("header")
        header = source[header_start:match.start("brace")]
        existing_match = re.search(r"\beffects\s*\((?P<items>[^()]*)\)", header)
        if existing_match:
            existing = [part.strip() for part in existing_match.group("items").split(",") if part.strip()]
            merged = existing + [item for item in effects if item not in existing]
            if merged == existing:
                return None
            start = header_start + existing_match.start()
            end = header_start + existing_match.end()
            replacement = "effects(" + ", ".join(merged) + ")"
        else:
            start = match.start("brace")
            end = start
            prefix = " " if start == 0 or not source[start - 1].isspace() else ""
            replacement = prefix + "effects(" + ", ".join(effects) + ") "

        def position(offset):
            prefix_text = source[:offset]
            line = prefix_text.count("\n")
            line_text = prefix_text.rsplit("\n", 1)[-1]
            character = len(line_text.encode("utf-16-le")) // 2
            return {"line": line, "character": character}

        return {
            "range": {"start": position(start), "end": position(end)},
            "newText": replacement,
        }

    def _word_at(self, uri, position):
        snapshot = self.service._docs[uri]
        lines = snapshot.text.splitlines()
        row = position.get("line", 0)
        if row < 0 or row >= len(lines):
            return ""
        absolute = _offset(snapshot.text, position)
        line_start = _offset(snapshot.text, {"line": row, "character": 0})
        column = max(0, absolute - line_start)
        line = lines[row]
        for match in re.finditer(r"=\$=|\+\-|--|=\+|[\wА-Яа-яЁё]+|~>|::", line):
            if match.start() <= column <= match.end():
                return match.group(0)
        previous = [m for m in re.finditer(r"=\$=|\+\-|--|=\+|[\wА-Яа-яЁё]+|~>|::", line) if m.end() <= column]
        return previous[-1].group(0) if previous else ""

    def _code_actions(self, uri, context):
        """Return only source-local repairs whose effect is unambiguous."""
        snapshot = self.service._docs.get(uri)
        if snapshot is None:
            raise ValueError(f"document is not open: {uri}")

        analysis = self.service.analyze(uri)
        buffer = SourceBuffer.from_text(snapshot.text, uri)
        actions = []
        unfinished = [
            item for item in analysis.diagnostics if item.code == "RPR-W0001"
        ]

        for item in analysis.diagnostics:
            if item.code == "RPR-E0014":
                line = item.span.line
                if line < 0 or line >= len(buffer.line_index.line_starts):
                    continue
                offset = buffer.line_index.line_starts[line] + item.span.start
                if offset < 0 or offset >= len(snapshot.text):
                    continue
                if snapshot.text[offset] not in ")]}":
                    continue
                actions.append({
                    "title": "Remove unmatched closing delimiter",
                    "kind": "quickfix",
                    "isPreferred": True,
                    "diagnostics": [{
                        "range": self._range(snapshot.text, item.span),
                        "message": item.message,
                        "code": item.code,
                        "source": "reaper",
                    }],
                    "edit": {"changes": {uri: [{
                        "range": self._range(snapshot.text, item.span),
                        "newText": "",
                    }]}},
                })
            elif item.code == "RPR-W0001" and len(unfinished) == 1:
                line = snapshot.text.count("\n")
                last_line = snapshot.text.rsplit("\n", 1)[-1]
                end_position = {
                    "line": line,
                    "character": len(last_line.encode("utf-16-le")) // 2,
                }
                open_line = item.span.line
                if open_line < 0 or open_line >= len(buffer.line_index.line_starts):
                    continue
                open_offset = buffer.line_index.line_starts[open_line] + item.span.start
                if open_offset < 0 or open_offset >= len(snapshot.text):
                    continue
                closer = {"(": ")", "[": "]", "{": "}"}.get(snapshot.text[open_offset])
                if closer is None:
                    continue
                insertion = {"start": end_position, "end": end_position}
                actions.append({
                    "title": f"Close unfinished delimiter with {closer}",
                    "kind": "quickfix",
                    "isPreferred": True,
                    "diagnostics": [{
                        "range": self._range(snapshot.text, item.span),
                        "message": item.message,
                        "code": item.code,
                        "source": "reaper",
                    }],
                    "edit": {"changes": {uri: [{
                        "range": insertion,
                        "newText": closer,
                    }]}},
                })

        return actions

    def _semantic_tokens(self, uri):
        """Return Reaper Spectrum tokens encoded with LSP UTF-16 coordinates."""
        snapshot = self.service._docs.get(uri)
        if snapshot is None:
            raise ValueError(f"document is not open: {uri}")

        token_types = {name: index for index, name in enumerate(SEMANTIC_TOKEN_TYPES)}
        modifier_types = {name: index for index, name in enumerate(SEMANTIC_TOKEN_MODIFIERS)}
        role_types = {
            "declaration": "keyword", "control": "keyword", "reserved": "keyword",
            "import": "namespace", "type": "type", "function": "function",
            "builtin": "function", "parameter": "parameter", "identifier": "variable",
            "property": "property", "constant": "enumMember", "string": "string",
            "escape": "string", "number": "number", "operator": "operator",
            "pipeline": "operator", "punctuation": "operator", "comment": "comment",
            "invalid": "keyword", "keyword": "keyword",
        }
        buffer = SourceBuffer.from_text(snapshot.text, uri)
        absolute_tokens = []
        for span in highlight_spans(snapshot.text, filename=uri):
            role = span.role or span.kind
            token_name = role_types.get(role)
            if token_name is None:
                continue
            start_line, start_character = buffer.line_index.lsp_position(span.start)
            end_line, end_character = buffer.line_index.lsp_position(span.end)
            if start_line != end_line or end_character <= start_character:
                continue
            modifiers = 0
            prefix = snapshot.text[max(0, span.start - 48):span.start]
            if role == "function" and re.search(r"\\b(?:craft|scenario)\\s+$", prefix):
                modifiers |= 1 << modifier_types["declaration"]
            elif role == "identifier" and re.search(r"\\b(?:vary|change|reg)\\s+$", prefix):
                modifiers |= 1 << modifier_types["declaration"]
            elif role == "constant":
                modifiers |= 1 << modifier_types["readonly"]
                if re.search(r"\\bmake\\s+$", prefix):
                    modifiers |= 1 << modifier_types["declaration"]
            elif role == "builtin":
                modifiers |= 1 << modifier_types["defaultLibrary"]
            absolute_tokens.append((
                start_line, start_character, end_character - start_character,
                token_types[token_name], modifiers,
            ))

        absolute_tokens.sort(key=lambda item: (item[0], item[1]))
        data = []
        previous_line = 0
        previous_character = 0
        for line, character, length, token_type, modifiers in absolute_tokens:
            delta_line = line - previous_line
            delta_character = character - previous_character if delta_line == 0 else character
            data.extend((delta_line, delta_character, length, token_type, modifiers))
            previous_line = line
            previous_character = character
        return data

    def dispatch(self, message):
        method, params, request_id = message.get("method"), message.get("params") or {}, message.get("id")
        result = None
        try:
            if method == "initialize":
                result = {
                    "capabilities": {
                        "textDocumentSync": {"openClose": True, "change": 2},
                        "completionProvider": {"triggerCharacters": [".", ":", "~", "+", "-", "="]},
                        "hoverProvider": True,
                        "definitionProvider": True,
                        "referencesProvider": True,
                        "renameProvider": {"prepareProvider": False},
                        "documentSymbolProvider": True,
                        "documentFormattingProvider": True,
                        "workspaceSymbolProvider": True,
                        "semanticTokensProvider": {
                            "legend": {
                                "tokenTypes": SEMANTIC_TOKEN_TYPES,
                                "tokenModifiers": SEMANTIC_TOKEN_MODIFIERS,
                            },
                            "full": True,
                            "range": False,
                        },
                        "codeActionProvider": {"codeActionKinds": ["quickfix"], "resolveProvider": False},
                    },
                    "serverInfo": {"name": "reaper-language-server", "version": "0.2.0"},
                }
            elif method == "textDocument/didOpen":
                doc = params["textDocument"]
                uri = doc["uri"]
                self.service.open(uri, doc.get("text", ""), doc.get("version", 1))
                self._publish(uri)
            elif method == "textDocument/didChange":
                doc = params["textDocument"]
                uri = doc["uri"]
                snapshot = self.service.change(uri, doc["version"], params.get("contentChanges", []))
                if snapshot.version == doc["version"]:
                    self._publish(uri)
            elif method == "textDocument/didClose":
                uri = params["textDocument"]["uri"]
                self.service.close(uri)
                self._notify("textDocument/publishDiagnostics", {"uri": uri, "diagnostics": []})
            elif method == "textDocument/completion":
                uri = params["textDocument"]["uri"]
                prefix = self._word_at(uri, params["position"])
                result = {"isIncomplete": False, "items": self.service.completion(uri, prefix)}
            elif method == "textDocument/hover":
                uri = params["textDocument"]["uri"]
                word = self._word_at(uri, params["position"])
                description = HOVER.get(word)
                if description:
                    result = {"contents": {"kind": "markdown", "value": description}}
                elif word:
                    result = {"contents": {"kind": "markdown", "value": f"REAPER symbol `{word}`."}}
            elif method == "textDocument/codeAction":
                uri = params["textDocument"]["uri"]
                snapshot = self.service._docs[uri]
                actions = []
                for diagnostic in (params.get("context") or {}).get("diagnostics", []):
                    code = diagnostic.get("code")
                    details = (diagnostic.get("data") or {}).get("details") or {}
                    if code not in {"RPR-EFF0002", "RPR-EFF0003"}:
                        continue
                    edit = self._effect_contract_edit(
                        snapshot.text,
                        details.get("function"),
                        details.get("missing_effects", details.get("required_effects", [])),
                    )
                    if edit is None:
                        continue
                    function_name = details.get("function", "function")
                    title = (
                        f"Add missing effects to '{function_name}'"
                        if code == "RPR-EFF0002"
                        else f"Declare effects on '{function_name}'"
                    )
                    actions.append({
                        "title": title,
                        "kind": "quickfix",
                        "isPreferred": True,
                        "diagnostics": [diagnostic],
                        "edit": {"changes": {uri: [edit]}},
                    })
                result = actions
            elif method in {"textDocument/definition", "textDocument/references", "textDocument/rename"}:
                uri = params["textDocument"]["uri"]
                snapshot = self.service.snapshot(uri)
                if snapshot is None:
                    raise ValueError(f"document is not open: {uri}")
                word = self._word_at(uri, params["position"])
                if method == "textDocument/definition":
                    definitions = self.service.workspace_definitions(word) if word else []
                    locations = []
                    for symbol in definitions:
                        target = self.service.snapshot(symbol.uri)
                        if target is not None:
                            locations.append({
                                "uri": symbol.uri,
                                "range": self._range(target.text, symbol.span),
                            })
                    result = locations[0] if len(locations) == 1 else locations or None
                elif method == "textDocument/references":
                    matches = self.service.workspace_references(word) if word else []
                    result = []
                    include_declaration = (params.get("context") or {}).get("includeDeclaration", True)
                    declarations = {
                        (symbol.uri, symbol.span.line, symbol.span.start, symbol.span.end)
                        for symbol in self.service.workspace_definitions(word)
                    } if word else set()
                    for target_uri, span in matches:
                        if not include_declaration and (
                            target_uri, span.line, span.start, span.end
                        ) in declarations:
                            continue
                        target = self.service.snapshot(target_uri)
                        if target is not None:
                            result.append({
                                "uri": target_uri,
                                "range": self._range(target.text, span),
                            })
                else:
                    edits = self.service.rename(uri, word, params["newName"])
                    result = {"changes": {uri: [
                        {"range": self._range(snapshot.text, span), "newText": replacement}
                        for span, replacement in edits
                    ]}}
            elif method == "textDocument/codeAction":
                uri = params["textDocument"]["uri"]
                result = self._code_actions(uri, params.get("context", {}))
            elif method == "textDocument/documentSymbol":
                uri = params["textDocument"]["uri"]
                analysis = self.service.result(uri) or self.service.analyze(uri)
                result = [{
                    "name": symbol.name,
                    "kind": 12 if symbol.kind == "function" else 13,
                    "range": self._range(analysis.snapshot.text, symbol.span),
                    "selectionRange": self._range(analysis.snapshot.text, symbol.span),
                } for symbol in analysis.symbols]
            elif method == "textDocument/formatting":
                uri = params["textDocument"]["uri"]
                snapshot = self.service._docs.get(uri)
                if snapshot is None:
                    raise ValueError(f"document is not open: {uri}")
                options = params.get("options", {})
                tab_size = options.get("tabSize", 4) if isinstance(options, dict) else 4
                if isinstance(tab_size, bool) or not isinstance(tab_size, int):
                    tab_size = 4
                style_profile = options.get("reaperStyleProfile") if isinstance(options, dict) else None
                if style_profile is not None:
                    formatted = format_document(snapshot.text, style=style_profile)
                else:
                    formatted = format_document(snapshot.text, indent_width=tab_size)
                if formatted != snapshot.text:
                    end_line = snapshot.text.count("\n")
                    last_line = snapshot.text.rsplit("\n", 1)[-1]
                    end_character = len(last_line.encode("utf-16-le")) // 2
                    result = [{
                        "range": {
                            "start": {"line": 0, "character": 0},
                            "end": {"line": end_line, "character": end_character},
                        },
                        "newText": formatted,
                    }]
                else:
                    result = []
            elif method == "textDocument/semanticTokens/full":
                uri = params["textDocument"]["uri"]
                result = {"data": self._semantic_tokens(uri)}
            elif method == "shutdown":
                self.service.shutdown()
            elif method == "exit":
                self.exit_requested = True
            elif method in {"initialized", "$/cancelRequest"}:
                return None
            elif request_id is not None:
                return {"jsonrpc": "2.0", "id": request_id,
                        "error": {"code": -32601, "message": f"Method not found: {method}"}}
        except (KeyError, IndexError, TypeError, ValueError) as error:
            if request_id is not None:
                return {"jsonrpc": "2.0", "id": request_id,
                        "error": {"code": -32602, "message": str(error)}}
            return None
        return {"jsonrpc": "2.0", "id": request_id, "result": result} if request_id is not None else None

def _lsp_range(span):
    return {"start":{"line":span.line,"character":span.start},
            "end":{"line":span.line,"character":span.end}}

def serve():
    server=LspServer(); reader,writer=sys.stdin.buffer,sys.stdout.buffer
    while True:
        header=reader.readline()
        if not header: break
        if not header.lower().startswith(b"content-length:"): continue
        length=int(header.split(b":",1)[1].strip())
        while reader.readline() not in (b"\r\n",b"\n",b""): pass
        message=json.loads(reader.read(length)); response=server.dispatch(message)
        if response is not None:
            body=json.dumps(response,separators=(",",":")).encode()
            writer.write(f"Content-Length: {len(body)}\r\n\r\n".encode()+body); writer.flush()
        if message.get("method")=="exit": break

if __name__ == "__main__": serve()
