
## Implemented local adapters (verification pending)

The following 9 local handlers have implementations in Reaper source and dedicated conformance assertions; execution of those assertions is still pending a successful CI job: `csv_analyze` (unquoted CSV dialect only; quoted fields fail closed), `document_diff` (duplicate-aware line multiset), `architecture_diagram_export` (Mermaid source), `experiment_analysis` (descriptive means and lift, no significance claim), `svg_asset_generate` (deterministic monogram template, not an image model), `tutor_anki_generate` (one source-grounded card per non-empty line), `tool_orchestrate` (topological planning only), `semantic_file_search` (lexical overlap only, no embeddings) and `dashboard_create` (validated data specification, not a hosted dashboard). The conformance suite asserts outputs and important negative cases. The remaining 41 tools still require real provider/host adapters.


## Strict offline mode

The dispatcher now enforces a hard deny for `network.read`, `network.write`, cloud storage, GitHub remote operations and connected-account effects. The deny runs before adapter dispatch; it does not attempt a request and does not inspect credentials. The current 9 deterministic local adapters continue to operate.

The remaining 41 catalog entries are **not** declared production replacements by this change. Live web, market, weather, cloud-account, mail, calendar and webhook capabilities cannot produce fresh remote state without network or prior local data. Their offline replacements require explicit imported snapshots, local exports, file-backed drafts or a local worker with its own approved model. The catalog now reports strict offline partial readiness rather than pretending those remote functions are available.
