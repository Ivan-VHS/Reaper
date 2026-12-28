# Reaper Spectrum — LSP semantic tokens

The Reaper stdio language server advertises `textDocument/semanticTokens/full` and returns standard five-integer delta-encoded tokens. Its legend uses the LSP token categories for keywords, types, parameters, variables, properties, functions, comments, strings, numbers and operators.

## Shared role mapping

The server calls the same `highlight_spans()` classifier used by Reaper Studio. Reaper Spectrum roles map to LSP categories as follows:

| Reaper Spectrum role | LSP token type |
|---|---|
| Declaration / control / reserved | `keyword` |
| Import | `namespace` |
| Type | `type` |
| Function / built-in | `function` |
| Parameter | `parameter` |
| Identifier | `variable` |
| Property | `property` |
| Constant | `enumMember` |
| String / escape | `string` |
| Number | `number` |
| Operator / pipeline / punctuation | `operator` |
| Comment | `comment` |

Declaration names, immutable bindings and registered built-ins receive LSP modifiers where the lexical context is unambiguous. Token positions and lengths are encoded in UTF-16 code units, as required by LSP.

## Scope and limitations

This is shared lexical/structural highlighting, not a compiler-owned resolved-symbol stream. Custom PascalCase types and some context-sensitive roles are inferred lexically; the service does not claim cross-file type resolution or general type inference. It only analyzes explicitly opened documents, does not crawl the workspace from this request, and does not execute source. Unknown or closed documents return the normal invalid-params response.

## Palette ownership

The protocol returns semantic categories, not RGB values. Clients render them with the Reaper Spectrum palette in `reaper/syntax_spectrum.py` and the synchronized `design-system/mora/tokens.v1.json` token source. This lets native Studio, VS Code-compatible clients and other LSP editors share the same syntax meaning while respecting each client's theme.

