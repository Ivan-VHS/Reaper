#!/usr/bin/env python3
"""Reaper Mobile Language Service mobile-local backend. Python 3.10+, stdlib only; no network dependency."""
from __future__ import annotations
import json, os, platform, secrets, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from runtime_v1 import read_json_request, send_json, error_payload, validate_loopback

PRODUCT = "Reaper Mobile Language Service"
VERSION = "0.1.0"
ROOT = Path(os.environ.get("IVAN_VHS_MOBILE_WORKSPACE", str(Path.home() / "IvanVHS"))).resolve()
MAX_BODY = 65536
import re
TOKEN = re.compile(r'(?P<ws>\s+)|(?P<comment>#[^\n]*)|(?P<number>\b\d+(?:\.\d+)?\b)|(?P<ident>[A-Za-z_][A-Za-z0-9_]*)|(?P<op>==|!=|<=|>=|[+*/=<>()-])|(?P<other>.)')
def execute(req):
    if req["operation"] != "language.tokenize": raise ValueError("unsupported operation")
    text=req.get("source")
    if not isinstance(text,str) or len(text)>32768: raise ValueError("source must be a string up to 32 KiB")
    out=[]
    for m in TOKEN.finditer(text):
        kind=m.lastgroup
        if kind=="ws" or kind=="comment": continue
        out.append({"kind":kind,"text":m.group(),"offset":m.start()})
    return {"tokens":out,"count":len(out),"note":"lexical service; not a compiler or execution sandbox"}

class Handler(BaseHTTPRequestHandler):
    server_version = PRODUCT.replace(" ", "-") + "/" + VERSION
    def reply(self, code, data):
        return send_json(self, code, data)

    def do_GET(self):
        if self.path == "/health":
            return self.reply(200, {"ok": True, "product": PRODUCT, "version": VERSION})
        if self.path == "/v1/capabilities":
            return self.reply(200, {"product": PRODUCT, "version": VERSION, "operations": ["language.tokenize"], "workspace": str(ROOT)})
        return self.reply(404, {"error": "not_found"})
    def do_POST(self):
        if self.path != "/v1/execute": return self.reply(404, {"error":"not_found"})
        try:
            req = read_json_request(self, MAX_BODY)
            result = execute(req)
            return self.reply(200, {"ok":True,"request_id":secrets.token_hex(8),"result":result})
        except Exception as e:
            status, payload = error_payload(e)
            return self.reply(status, payload)

    def log_message(self, fmt, *args): pass

def main():
    ROOT.mkdir(parents=True, exist_ok=True)
    host = os.environ.get("IVAN_VHS_BIND", "127.0.0.1")
    port = int(os.environ.get("IVAN_VHS_PORT", "8765"))
    if host not in ("127.0.0.1", "localhost", "::1"):
        raise SystemExit("Refusing non-loopback bind; configure a reviewed authenticated gateway.")
    server = ThreadingHTTPServer((host, port), Handler)
    server.daemon_threads = True
    print(f"{PRODUCT} mobile backend listening at http://{host}:{port}")
    try: server.serve_forever()
    except KeyboardInterrupt: pass
    finally: server.server_close()

if __name__ == "__main__": main()
