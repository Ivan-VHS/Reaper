# Reaper ambiguity register

**Purpose:** explicit register of unresolved normative language and ABI questions. A listed entry blocks any release profile that includes the affected behavior until resolved or explicitly excluded by a versioned compatibility statement.

| ID | Area | Unresolved question | Current impact | Required closure evidence |
|---|---|---|---|---|
| RPR-AMB-001 | Integer semantics | What integer width/overflow rule is normative across tree-walk, VM and native backends? | Reference uses arbitrary precision; native AOT uses checked signed i64. | Semantic Core decision, machine-readable contract update and boundary/overflow fixtures on each claimed backend. |
| RPR-AMB-002 | Unicode identifiers | RESOLVED: source identifiers and keywords are ASCII-only; UTF-8 remains valid in strings/comments. | Non-ASCII source tokens are rejected by reference, native and self-hosted lexers. | Reaper ASCII-first source policy v1 plus cross-frontend rejection fixtures. |
| RPR-AMB-003 | Source positions | How are UTF-8 byte offsets, code-point coordinates and LSP UTF-16 positions represented and preserved across every frontend and IR stage? | The compatibility lexer now records both code-point and UTF-8 byte offsets; bootstrap Span/SourceMap remain code-point-only and end-to-end LSP projection is not yet proven. | One versioned SourceMap/Span wire contract, multibyte/CRLF goldens, and reference/self-hosted/IR/LSP parity evidence. |
| RPR-AMB-004 | Diagnostics | Which structured diagnostic fields and message identifiers are guaranteed for all lexer, parser, semantic and runtime failures? | Seed conformance still checks class/message fragments for some negative cases. | Versioned diagnostic envelope and complete code/severity/source/span assertions for each negative fixture. |

RPR-AMB-002 is resolved by the ASCII-first source policy. All other listed ambiguities remain open and continue to block release profiles that include their affected behavior.
