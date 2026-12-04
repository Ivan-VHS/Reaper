"""Versioned hardened transport helpers for the Ivan-VHS local mobile backend."""
from __future__ import annotations
import json, os, re, secrets, tempfile
from pathlib import Path
class RequestError(ValueError):
    def __init__(self, code, status=400): super().__init__(code); self.code=code; self.status=status
def validate_content_length(value, limit):
    if value is None or not value.isascii() or not value.isdecimal(): raise RequestError("content_length_invalid")
    n=int(value)
    if n<2: raise RequestError("body_too_small")
    if n>limit: raise RequestError("body_too_large",413)
    return n
def strict_json_loads(raw):
    def pairs(items):
        d={}
        for k,v in items:
            if k in d: raise RequestError("duplicate_json_key")
            d[k]=v
        return d
    try: obj=json.loads(raw.decode("utf-8"),object_pairs_hook=pairs,parse_constant=lambda _: (_ for _ in ()).throw(RequestError("non_finite_json")))
    except UnicodeDecodeError as e: raise RequestError("json_not_utf8") from e
    except json.JSONDecodeError as e: raise RequestError("json_malformed") from e
    if not isinstance(obj,dict) or not isinstance(obj.get("operation"),str): raise RequestError("operation_required")
    return obj
def read_json_request(handler, limit):
    if handler.headers.get("Transfer-Encoding"): raise RequestError("transfer_encoding_unsupported")
    if handler.headers.get("Content-Type","").split(";",1)[0].strip().lower()!="application/json": raise RequestError("json_content_type_required",415)
    n=validate_content_length(handler.headers.get("Content-Length"),limit); raw=handler.rfile.read(n)
    if len(raw)!=n: raise RequestError("body_truncated")
    return strict_json_loads(raw)
def make_request_id(value=None):
    return value if value and len(value)<=64 and re.fullmatch(r"[A-Za-z0-9._-]+",value) else secrets.token_hex(12)
def json_encode(data): return json.dumps(data,ensure_ascii=False,separators=(",",":"),allow_nan=False).encode("utf-8")
def send_json(handler,status,data):
    raw=json_encode(data); rid=make_request_id(handler.headers.get("X-Request-ID"))
    handler.send_response(status); handler.send_header("Content-Type","application/json; charset=utf-8"); handler.send_header("Content-Length",str(len(raw))); handler.send_header("Cache-Control","no-store"); handler.send_header("X-Content-Type-Options","nosniff"); handler.send_header("X-Request-ID",rid); handler.end_headers(); handler.wfile.write(raw)
def error_payload(exc):
    if isinstance(exc,RequestError): return exc.status,{"error":exc.code}
    if isinstance(exc,(ValueError,TypeError,KeyError)): return 400,{"error":"invalid_request","detail":str(exc)[:180]}
    return 500,{"error":"backend_failure"}
def resolve_workspace_path(root,relative,must_exist=True):
    if not isinstance(relative,str) or not relative or "\\0" in relative: raise ValueError("relative_path_invalid")
    base=Path(root).resolve(strict=True); p=(base/relative).resolve(strict=must_exist)
    if not p.is_relative_to(base): raise ValueError("path_outside_workspace")
    return p
def bounded_read(path,limit):
    with open(path,"rb") as f: data=f.read(limit+1)
    if len(data)>limit: raise ValueError("file_read_limit_exceeded")
    return data
def atomic_write_bytes(path,data,max_bytes):
    if len(data)>max_bytes: raise ValueError("file_write_limit_exceeded")
    path=Path(path); path.parent.mkdir(parents=True,exist_ok=True); fd,tmp=tempfile.mkstemp(prefix=".ivh-tmp-",dir=path.parent)
    try:
        with os.fdopen(fd,"wb") as f: f.write(data); f.flush(); os.fsync(f.fileno())
        os.replace(tmp,path)
    except BaseException:
        try: os.unlink(tmp)
        except OSError: pass
        raise
def validate_loopback(host):
    if host not in ("127.0.0.1","localhost","::1"): raise ValueError("non_loopback_bind_denied")
    return host
