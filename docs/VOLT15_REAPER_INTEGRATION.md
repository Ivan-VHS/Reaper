# VOLT//15 integration for Reaper

**Contracts:** volt15.result/v1 and volt15.report/v1  
**Implementation:** stdlib/volt15.rpr  
**Interactive entry point:** examples/volt15_cli.rpr

VOLT//15 is integrated as a Reaper library, not as a second C runtime. The original fifteen concepts are retained as deterministic computational modules. Their layout scores are illustrative indices: they are neither browser measurements nor performance telemetry from a running UI.

## Language-native mapping

| C11 sketch | Reaper implementation |
|---|---|
| VoltModule array and function pointers | Reaper list of metadata maps containing first-class craft function values |
| VoltCtx struct | Explicit function arguments (selector, param, seed, query) and map-shaped reports |
| VoltResult struct | Versioned map with schema, module identity, category, score, status and summary |
| --list / --category | catalog(query); empty query returns the full catalog |
| --run id or slug | run_one(selector, param, seed) |
| --run all | run_all(query, param, seed) |
| C-side JSON/HTML writers | Reaper's bounded write_json and explicit with_file/file_write effects |
| atof / atoi fallbacks | Explicit number / to_int conversion and per-module range policy |
| Fixed seed | Seed argument normalized to an integer; deterministic handlers |

The library uses the existing .rpr grammar and module loader. It adds no lexer keyword, parser production, native ABI or implicit host authority. File output happens only when save_json or save_html is called.

## Public API

Import the library from a Reaper source file:

    import "../stdlib/volt15.rpr" as volt15

- module_count() — number of registered modules.
- catalog(query) — public metadata only; case-insensitive search over slug, title, category, archetype and focus.
- run_one(selector, param, seed) — run by integer ID, decimal-text ID or slug.
- run_all(query, param, seed) — run all matches in registry order.
- build_report(results) — aggregate deterministic result maps.
- render_html(results) — render an escaped HTML report string.
- save_json(path, results) / save_html(path, results) — explicitly persist a report.

The imported functions are accessed through the module map, for example volt15["run_all"]("", nothing, 2026).

param may be nothing or text/number. Numeric handlers accept numeric text; textual handlers retain it as text. An empty query selects all modules. The default seed is 2026 when nothing or empty text is supplied.

## Module catalog

| ID | Slug | Category | Adapted role |
|---:|---|---|---|
| 01 | split-hero | layout | asymmetric split and contrast index |
| 02 | bento-grid | telemetry | grid density and seeded load index |
| 03 | manifest-rail | workflow | stable manifest index from tag length and seed |
| 04 | swiss-editorial | typography | 12-column layout and readability index |
| 05 | command-hud | interaction | query-sized command workload estimate |
| 06 | param-sandbox | interaction | bounded parameter mapped by quadratic ease-out |
| 07 | timeline-track | planning | milestone count and cadence index |
| 08 | compare-matrix | analysis | weighted contrast/speed score |
| 09 | inspector-rail | inspection | bounded token count and sync index |
| 10 | spatial-canvas | layout | bounded depth-layer model |
| 11 | ticker-stream | stream | bounded marquee-speed input |
| 12 | diff-comparator | analysis | absolute visual delta and stability index |
| 13 | disclosure-stack | content | selected row and focus index |
| 14 | poster-cover | typography | bounded scale and capped impact index |
| 15 | switchboard | orchestration | master mode and registry summary |

## Run it

Check and launch the interactive selector:

    python -m reaper --check examples/volt15_cli.rpr
    python -m reaper examples/volt15_cli.rpr

Choose list, run or all. run accepts an ID or slug and an optional module parameter. all accepts an optional search/category filter. Run/export operations offer JSON or HTML output to volt15-report.json or volt15-report.html beside the entry script.

The language contract does not define a general process-argument vector for .rpr programs, so the front end is intentionally interactive instead of pretending that C-style --run flags are already a Reaper builtin. The public functions remain composable from other .rpr programs and the REPL.

## Fidelity and safety decisions

- The registry uses callable Reaper values; no C pointers or manually managed allocation are needed.
- All fifteen handlers are deterministic and side-effect-free. Export functions are the only report-persistence boundary.
- The source's C11 sin-based curve is expressed as a portable quadratic ease-out because the standard Reaper math surface used here does not expose that exact sin contract. Its metric is explicitly named in the summary.
- The original FNV checksum is not reproduced with a non-cryptographic approximation. Module 03 reports a deterministic index, not a checksum or integrity proof.
- score is a demonstration score copied/adapted from the source sketch's heuristics. It must not be interpreted as measured latency, contrast accessibility, frame rate, readability, or real system load.
- HTML text fields are escaped before insertion. JSON goes through Reaper's bounded, atomic write_json builtin.
- Registry filters return public metadata without internal callable handler values, keeping exports JSON-safe.

## Verification

The integration tests exercise both reference engines (tree-walk and bytecode VM), all fifteen handlers, slug/ID dispatch, deterministic seeds, filtering, report aggregation, JSON/HTML persistence and HTML escaping:

    python -m unittest tests.test_volt15 -v
    python -m reaper --check examples/volt15_cli.rpr

A Reaper language change is not required: this is an application-library vertical slice over the existing grammar, runtime and module capability boundary.
