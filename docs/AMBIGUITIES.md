# Reaper ambiguity register

**Purpose:** explicit register of unresolved normative language and ABI questions. A listed entry blocks any release profile that includes the affected behavior until resolved or explicitly excluded by a versioned compatibility statement.

| ID | Area | Unresolved question | Current impact | Required closure evidence |
|---|---|---|---|---|
| RPR-AMB-001 | Integer semantics | What integer width/overflow rule is normative across tree-walk, VM and native backends? | Reference uses arbitrary precision; native AOT uses checked signed i64. | Semantic Core decision, machine-readable contract update and boundary/overflow fixtures on each claimed backend. |
| RPR-AMB-002 | Unicode identifiers | Which Unicode version, normalization policy and combining-mark rules define portable identifiers? | Compatibility lexer delegates to host Unicode classification; bootstrap lexer has a bounded script table. | Versioned lexical rule and cross-implementation Unicode fixtures. |
| RPR-AMB-003 | Source positions | What is the canonical offset encoding and projection contract for UTF-8 bytes, code points and LSP UTF-16 positions? | Current bootstrap records are not a complete cross-backend span contract. | Versioned SourceMap/Span contract and goldens for multibyte text and CRLF. |
| RPR-AMB-004 | Diagnostics | Which structured diagnostic fields and message identifiers are guaranteed for all lexer, parser, semantic and runtime failures? | Seed conformance still checks class/message fragments for some negative cases. | Versioned diagnostic envelope and complete code/severity/source/span assertions for each negative fixture. |

No entry in this register is marked resolved. Do not declare an affected language profile RC-ready while its applicable ambiguity remains open.
