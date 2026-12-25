# Reaper source-coordinate contract v1

## Coordinate domains

Reaper source services use three explicit coordinate domains:

- **Code-point offsets** are zero-based Python string positions. AST/token spans store these in `start` and `end`.
- **UTF-8 byte offsets** are zero-based encoded-source positions. Spans store these in `byte_start` and `byte_end`; the `start_offset` and `end_offset` aliases refer to the byte domain.
- **LSP positions** are zero-based line/character pairs, with the character measured in UTF-16 code units as required by the LSP protocol.

The domains are not interchangeable. An astral symbol occupies one Python code point, four UTF-8 bytes and two UTF-16 code units. Use `SourceBuffer.span()` for code-point inputs and `LineIndex.lsp_position()` for UTF-8 byte inputs.

A byte offset that lands inside a multi-byte UTF-8 sequence maps to the preceding complete code point. Invalid/out-of-range offsets are rejected. CRLF is treated as one line break, and the carriage return is excluded from the editor-visible line text.

## Source identity and snapshots

A `SourceBuffer` is an immutable snapshot identified by `source_id`. Its `syntax_mode` is carried into every span created from that buffer. `SourceMap.add()` rejects reuse of an identity for different text; this prevents diagnostics from being resolved against the wrong document version. Call `SourceMap.replace()` when a caller intentionally advances a document snapshot.

`SourceMap.resolve()` returns the owning buffer and recomputed one-based source line/column. `SourceBuffer.excerpt()` returns the complete line range covered by the source span.

## Malformed editor buffers

The source index uses UTF-8/UTF-16 `surrogatepass` when measuring Python strings that contain an unpaired surrogate. This lets editor tooling retain and position malformed input long enough for the lexer to report a normal source diagnostic instead of crashing while constructing a coordinate.

This compatibility does not make an unpaired surrogate valid Reaper source and does not bypass lexer validation.

## Verification

The source-map tests cover Unicode byte-to-UTF-16 projection, source-mode preservation, explicit snapshot replacement, imported-buffer resolution, diagnostic excerpts, invalid offsets, and malformed-surrogate handling.
