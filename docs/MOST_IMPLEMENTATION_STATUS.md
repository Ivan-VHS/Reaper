# MOST implementation status

**Status:** deprecated historical profile; no active source-language support.

| Surface | Historical record | Current status |
|---|---:|---|
| Russian keyword aliases | 54 | Archived only |
| Former executable aliases | 21 | Not accepted by active lexer |
| Former reserved aliases | 33 | Not accepted by active lexer |
| Separate parser/runtime | 0 | Never introduced |
| Current source syntax | Reaper ASCII grammar | Active |

The active Reaper grammar uses lower-case English ASCII keywords, identifiers matching [A-Za-z_][A-Za-z0-9_]* and ordinary ASCII operators. UTF-8 remains available inside strings and comments. The 54 historical spellings are retained for documentation and migration evidence only.
