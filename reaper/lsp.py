"""Small stdio JSON-RPC LSP bridge for Reaper Studio."""
from __future__ import annotations

import json
import re
import sys
from .language_service import LanguageService, Span, _offset

HOVER = {
    "make": "Immutable binding: `make name := expression`.",
    "vary": "Mutable binding: `vary name := expression`.",
    "change": "Reassign a mutable binding: `change name := expression`.",
    "craft": "Function declaration: `craft name(parameters) { ... }`.",
    "yield": "Return a value from a function.",
    "emit": "Write a value to the program output.",
    "when": "Conditional statement; may be followed by `otherwise`.",
    "each": "Iterate over a collection.",
    "loop": "Repeat while a condition is true.",
    "attempt": "Execute a block and recover language runtime errors.",
    "recover": "Handle a language runtime error; the binding contains diagnostic text.",
    "finally": "Run cleanup after success, recovery, an uncaught error or early return.",
    "throw": "Raise a catchable language runtime error from a value.",
    "попытка": "Выполнить блок с обработкой ошибок языка.",
    "обработать": "Обработать ошибку языка; переменная содержит текст диагностики.",
    "наконец": "Выполнить очистку после успеха, ошибки или раннего возврата.",
    "бросить": "Создать перехватываемую ошибку языка из значения.",
    "~>": "Flow operator: pass the left value to the next operation.",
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

    def _range(self, text, span: Span):
        lines = text.splitlines()
        line = lines[span.line] if span.line < len(lines) else ""
        start = len(line[:span.start].encode("utf-16-le")) // 2
        end = len(line[:span.end].encode("utf-16-le")) // 2
        return {"start": {"line": span.line, "character": start},
                "end": {"line": span.line, "character": end}}

    def _publish(self, uri):
        analysis = self.service.analyze(uri)
        diagnostics = [{
            "range": self._range(analysis.snapshot.text, item.span),
            "severity": {"error": 1, "warning": 2, "information": 3, "hint": 4}.get(item.severity, 1),
            "source": "reaper",
            "code": item.code,
            "message": item.message,
            **({"data": {"help": item.help}} if item.help else {}),
        } for item in analysis.diagnostics]
        self._notify("textDocument/publishDiagnostics", {
            "uri": uri, "version": analysis.snapshot.version, "diagnostics": diagnostics
        })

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
        for match in re.finditer(r"[\wА-Яа-яЁё]+|~>|::", line):
            if match.start() <= column <= match.end():
                return match.group(0)
        previous = [m for m in re.finditer(r"[\wА-Яа-яЁё]+|~>|::", line) if m.end() <= column]
        return previous[-1].group(0) if previous else ""

    def dispatch(self, message):
        method, params, request_id = message.get("method"), message.get("params") or {}, message.get("id")
        result = None
        if method == "initialize":
            result = {"capabilities":{"textDocumentSync":{"openClose":True,"change":2},
                "completionProvider":{"triggerCharacters":[".",":"]},
                "definitionProvider":True,"referencesProvider":True,
                "renameProvider":True,"documentSymbolProvider":True},
                "serverInfo":{"name":"reaper-language-server","version":"0.1"}}
        elif method == "textDocument/didOpen":
            doc=params["textDocument"]; self.service.open(doc["uri"],doc["text"],doc.get("version",1)); return None
        elif method == "textDocument/didChange":
            doc=params["textDocument"]; self.service.change(doc["uri"],doc["version"],params["contentChanges"]); return None
        elif method == "textDocument/didClose":
            self.service.close(params["textDocument"]["uri"]); return None
        elif method == "textDocument/completion":
            uri=params["textDocument"]["uri"]; pos=params["position"]
            line=self.service._docs[uri].text.splitlines()[pos["line"]]
            prefix=re.search(r"[\w]*$",line[:pos["character"]]).group()
            result={"isIncomplete":False,"items":self.service.completion(uri,prefix)}
        elif method in {"textDocument/definition","textDocument/references","textDocument/rename"}:
            uri=params["textDocument"]["uri"]; pos=params["position"]
            line=self.service._docs[uri].text.splitlines()[pos["line"]]
            word=next((m.group() for m in re.finditer(r"\w+",line) if m.start()<=pos["character"]<=m.end()),"")
            if method.endswith("definition"):
                target=self.service.definition(uri,word)
                result=({"uri":uri,"range":_lsp_range(target.span)} if target else None)
            elif method.endswith("references"):
                result=[{"uri":uri,"range":_lsp_range(s)} for s in self.service.references(uri,word)]
            else:
                edits=self.service.rename(uri,word,params["newName"])
                result={"changes":{uri:[{"range":_lsp_range(s),"newText":t} for s,t in edits]}}
        elif method == "textDocument/documentSymbol":
            uri=params["textDocument"]["uri"]; a=self.service.result(uri) or self.service.analyze(uri)
            result=[{"name":s.name,"kind":12 if s.kind=="function" else 13,
                     "range":_lsp_range(s.span),"selectionRange":_lsp_range(s.span)} for s in a.symbols]
        elif method in {"initialized","$/cancelRequest","exit"}: return None
        elif method == "shutdown": self.service.shutdown(); return {"jsonrpc":"2.0","id":request_id,"result":None}
        elif request_id is not None:
            return {"jsonrpc":"2.0","id":request_id,"error":{"code":-32601,"message":"Method not found: "+str(method)}}
        return {"jsonrpc":"2.0","id":request_id,"result":result} if request_id is not None else None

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
