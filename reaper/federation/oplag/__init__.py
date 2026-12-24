"""OPLAG declarative platform language bootstrap."""

from .compiler import Diagnostic, OplagError, build_manifest, manifest_json, parse_source, validate_references

__all__ = [
    "Diagnostic",
    "OplagError",
    "build_manifest",
    "manifest_json",
    "parse_source",
    "validate_references",
]
