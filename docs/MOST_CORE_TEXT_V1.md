# МОСТ Core Text v1

МОСТ is a Russian surface profile over the single Reaper semantic core. This C17 leaf provides bounded deterministic text primitives; it does not add a second parser or runtime.

- Validate UTF-8 before normalization; reject overlong sequences, continuation bytes, surrogate encodings and code points above U+10FFFF.
- Keep byte offsets for source slicing and code-point columns for diagnostics. Editor cursor movement over grapheme clusters remains an editor/provider concern.
- MOST_TEXT_FOLD_YO optionally maps Ё/ё to Е/е in temporary lookup text; source is never mutated. Default: no folding.
- NFC/NFKC is not claimed: use a pinned Unicode provider and versioned policy. Malformed-input rejection is a separate gate.
- Alias resolution is exact and table-driven. Canonical IDs are stable contracts; aliases are user-facing spellings. No inflection or synonym guessing.
- Russian integer plural forms use one/few/many; fractional quantities belong to an ICU/CLDR-style other branch outside this integer API.
- Input cap: 4096 bytes. Caller owns buffers. Truncation returns a named status.

Integrate before lexer/router/config-key alias lookup only. Do not globally rewrite string literals or identifiers. Preserve original spelling in source spans and diagnostic metadata.

Status codes: OK, ARGUMENT, UTF8, LIMIT, CAPACITY, NOT_FOUND. Higher-level diagnostics add module, source context and remediation; this leaf does not log.
