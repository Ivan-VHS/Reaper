"""Reaper-owned translation policy adapter for the Kontexa host service."""
from __future__ import annotations
from pathlib import Path
from typing import Any
from .engine import KontexaError

_POLICY_PATH = Path(__file__).resolve().parent / "reaper" / "translation_policy.v1.rpr"
_MAX_DOCUMENT_CHARS = 60_000


def _load_interpreter():
    try:
        from reaper.runtime import Interpreter
        import reaper
    except ModuleNotFoundError as error:
        if error.name == "reaper" or (error.name or "").startswith("reaper."):
            return None, None
        raise
    return Interpreter, getattr(reaper, "__version__", "unknown")


def backend_status() -> dict[str, Any]:
    interpreter, version = _load_interpreter()
    if interpreter is None:
        return {"engine":"host-compatibility","policy":"kontexa.translation-policy.v1","status":"fallback","reaper_available":False,"runtime_version":None,"note":"The standalone wheel uses a bounded compatibility validator; install the full Reaper distribution to execute the .rpr policy."}
    return {"engine":"reaper-treewalk","policy":"kontexa.translation-policy.v1","status":"ready","reaper_available":True,"runtime_version":version,"note":"Request policy runs in Reaper's reference runtime; provider I/O remains in the host adapter."}


def _validate_host_types(request: Any) -> dict[str, Any]:
    if not isinstance(request, dict):
        raise KontexaError("Translation request must be a JSON object.")
    text = request.get("text")
    if not isinstance(text, str):
        raise KontexaError("Document must be text.")
    if "\x00" in text:
        raise KontexaError("Document contains an unsupported NUL character.")
    if len(text) > _MAX_DOCUMENT_CHARS:
        raise KontexaError("Document exceeds the 60,000-character limit.")
    source_lang, target_lang = request.get("source_lang"), request.get("target_lang")
    if not isinstance(source_lang, str) or not source_lang.strip() or len(source_lang) > 80:
        raise KontexaError("source_lang must be non-empty text of at most 80 characters.")
    if not isinstance(target_lang, str) or not target_lang.strip() or len(target_lang) > 80:
        raise KontexaError("target_lang must be non-empty text of at most 80 characters.")
    chunk_chars = request.get("chunk_chars", 4200)
    if isinstance(chunk_chars, bool) or not isinstance(chunk_chars, int):
        raise KontexaError("chunk_chars must be an integer between 800 and 8000.")
    return {"text":text,"source_lang":source_lang,"target_lang":target_lang,"chunk_chars":chunk_chars}


def _compatibility_validate(request: dict[str, Any]) -> dict[str, Any]:
    if request["source_lang"].strip().casefold() == request["target_lang"].strip().casefold():
        raise KontexaError("Source and target languages must differ.")
    if not 800 <= request["chunk_chars"] <= 8000:
        raise KontexaError("Chunk size must be between 800 and 8,000 characters.")
    return {"accepted":True,"code":"OK","policy":"kontexa.translation-policy.v1","source_chars":len(request["text"]),"chunk_chars":request["chunk_chars"]}


def validate_translation_request(request: Any) -> dict[str, Any]:
    normalized = _validate_host_types(request)
    interpreter_class, _version = _load_interpreter()
    if interpreter_class is None:
        result = _compatibility_validate(normalized)
    else:
        try:
            source = _POLICY_PATH.read_text(encoding="utf-8")
        except OSError as error:
            raise KontexaError("Packaged Reaper translation policy is missing.") from error
        interpreter = interpreter_class(output=lambda _line: None,max_steps=5_000,max_call_depth=32,max_collection_items=128,max_text_length=65_000,max_heap_bytes=8*1024*1024,max_open_resources=4)
        try:
            interpreter.globals.define("request", normalized)
            result = interpreter.run(source,filename="kontexa/reaper/translation_policy.v1.rpr",engine="treewalk")
        except Exception as error:
            raise KontexaError(f"Reaper translation policy failed: {type(error).__name__}") from error
        if not isinstance(result,dict):
            raise KontexaError("Reaper translation policy returned an invalid result.")
    if result.get("accepted") is not True:
        raise KontexaError(f'{result.get("code","KON-E-POLICY")}: {result.get("message","Translation request rejected by policy.")}')
    return result
