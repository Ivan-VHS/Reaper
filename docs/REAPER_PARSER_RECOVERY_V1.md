# Reaper parser recovery v1

**Status:** implemented recovery slice; not a lossless or incremental parser.

## Contract

`reaper_parse_program_recovering` accepts a complete token stream ending in EOF and parses top-level source units independently. It synchronizes on a newline or semicolon only when parentheses, brackets and braces are balanced.

Successful units are returned as separately owned `REAPER_AST_PROGRAM` roots. Rejected units produce ordered `RPR-E0013` diagnostics with line, column and a best-effort byte span. A caller may lower successful roots while presenting the diagnostics for rejected roots.

The diagnostic collection is bounded: zero selects 64 diagnostics; values above 256 are capped at 256. Further failures are counted in `diagnostics_dropped`, and `diagnostics_truncated` is set. The report is deterministic for the same token stream.

The Reaper-authored implementation lives in `selfhost/parser_recovery.rpr`; the native C17 boundary is in `include/reaper/parser_recovery.h` and `src/parser_recovery.c`. Both expose the same top-level synchronization rule.

## Deliberate limits

Recovery is currently top-level. A syntax error inside a block rejects that entire block unit. An unterminated `(`, `[`, or `{` prevents a top-level synchronization boundary until EOF; the remainder is reported as one malformed unit. The parser does not synthesize missing delimiters, resume inside a damaged block, or claim lossless/incremental editing support.

Lexical errors remain the lexer's responsibility. This API expects a valid token array with a final EOF token; it does not turn lexical failures into parser diagnostics.

## Verification

The native C test covers multiple independent errors followed by valid statements, diagnostic caps, deterministic replay, empty input, malformed token streams and unterminated grouping. The Reaper module carries equivalent positive, negative and boundary assertions and is loaded by the static self-host test runner.
