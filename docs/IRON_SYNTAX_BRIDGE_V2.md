# Reaper Iron Syntax AST bridge v2

**Canonical syntax owner:** Pytyliki  
**Consumer:** Reaper compiler/tooling  
**Schema:** pytyliki.iron-syntax-ast.v2  
**Version:** 2.0.0  
**Status:** immutable AST envelope validation; no execution or lowering

Reaper consumes the exact word-only ASCII catalogue owned by Pytyliki Iron Syntax v2. It validates schema and version, owner, syntax-only status, record IDs, exact phrases, metadata fields, source ordering and source locations. This is an interchange-envelope validator, not a second Iron lexer.

The twenty numeric record IDs and family assignments are stable across the migration. Source phrases are now ordinary lower-case words; the metadata marker is the literal value none and no punctuation marker is required.

The bridge does not interpret records as runtime commands, lower them to executable IR or authorize MMIO/DMA, devices, drivers, privilege changes, instructions or firmware writes. execution_performed must be false. Unknown fields and unsupported versions are rejected.

    from reaper.iron_syntax import decode_iron_ast

    ast = decode_iron_ast(json_payload)
    for record in ast.records:
        print(record.kind, record.line, record.column)

The v1 schema is intentionally not accepted. Historical source spelling remains documented in IRON_SYNTAX_BRIDGE_V1.md.
