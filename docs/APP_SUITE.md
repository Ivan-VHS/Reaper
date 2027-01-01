# Reaper first-party application suite

The application suite packages 20 bounded, first-party JSON tools with the Reaper reference runtime. Standalone products may also have manifest metadata; MEMENTO owns its separate SQLite-backed PWA runtime and is not dispatched through the bounded `app_run` handler registry. Each application is a separate module under `reaper/apps/`, has a manifest entry, and can be invoked from a valid `.rpr` front-end through the `app_run` runtime builtin.

This is a service layer for the current Python reference runtime. It does not claim native C17 compiler parity or introduce new Reaper grammar. The supplied pseudocode used `fn`, `match`, anonymous functions and record literals that are not current Reaper syntax; the `.rpr` front-ends use the implemented `craft`, `make`, `ask`, `read_json`, `app_run` and `write_json` forms.

## Applications

| ID | Purpose | Input |
|---|---|---|
| `telemetry_guard` | Sensor range validation and power derivation | `readings[]` |
| `log_sieve` | Delimited log parsing and 5xx aggregation | `lines[]` |
| `game_tuner` | Thermal/resource profile recommendation | `hardware` |
| `table_cleaner` | SKU, decimal price, quantity and currency normalization | `rows[]` |
| `api_gateway` | Route selection and request-id idempotency decision | `request`, `routes[]`, optional `cache` |
| `secret_patrol` | Credential-pattern scanning and redacted findings | `files[]` with caller-supplied text |
| `latency_probe` | Nearest-rank p50/p95/p99 | `samples_ms[]` |
| `dag_runner` | Stable dependency ordering and cycle detection | `tasks[]` |
| `span_indexer` | Function declaration index from Reaper lexer tokens | `source`, optional `source_id` |
| `ledger_reconcile` | Integer-cent invoice/payment reconciliation | `invoices[]`, `payments[]` |
| `driver_manifest` | Driver update candidates and hand-off to an approved host lifecycle action | `devices[]` |
| `most_build` | Artifact metadata and SHA-256 preflight | `artifact` |
| `text_shield` | Explainable spam score and action recommendation | `text`, optional `links` and `banned_phrases` |
| `physics_bench` | Kinetic energy, mechanical work and efficiency | `run` |
| `bf_vm` | Bounded implementation of all eight Brainfuck commands | `code`, optional input and VM limits |
| `content_foundry` | Offline creative content generator and local-tool router | `task` plus task-specific fields |
| `application_forge` | Requirement analysis, evidence-gap audit, deterministic repair planning and bounded scaffolding | `task`, `project`, `source_tool_ids?`, `requirements[]`, `inventory?` |
| `motion_studio` | DIND frame-animation project validation and render-plan hand-off; no renderer process is launched | `task`, `project` |

The complete machine-readable registry is `reaper/apps/manifest.json`. Every CLI operation returns JSON. Applications validate input and reject non-finite numeric values or invalid record shapes.

## CLI

From the Reaper repository root:

```sh
python -m reaper apps list
python -m reaper apps describe telemetry_guard
python -m reaper apps run telemetry_guard --input examples/apps/fixtures/telemetry.json
python -m reaper apps run latency_probe --input samples.json --output reports/latency.json
python -m reaper apps describe content_foundry
python -m reaper apps run content_foundry --input examples/apps/fixtures/content_foundry.json --output reports/content.json
python -m reaper apps describe application_forge
python -m reaper apps run application_forge --input examples/apps/fixtures/application_forge.json --output reports/application-forge.json
```

Use `--input -` to read a JSON object from stdin and `--output -` to write the JSON result to stdout. Input is limited to 4 MiB; output is limited to 16 MiB. File inputs and outputs must not be symbolic links. File output is written atomically and the destination directory must already exist. Duplicate JSON keys and NaN/Infinity are rejected.

## Running from Reaper source

Each `examples/apps/<app_id>.rpr` front-end asks for an input JSON path and an output JSON path, calls `app_run("<app_id>", payload)`, then writes the result through the runtime's bounded JSON helper:

```sh
python -m reaper --check examples/apps/telemetry_guard.rpr
python -m reaper examples/apps/telemetry_guard.rpr
```

The wrapper is a Reaper program, while the domain handler is a standard-library Python service in the reference runtime. The experimental native C17 subset does not include collection pipelines or these services.

## Runtime and OS boundaries

- Telemetry, log, table, latency, ledger, physics and moderation tools are offline JSON transforms.
- Secret Patrol only scans text included in the request; it does not recursively traverse the host filesystem.
- Game Tuner returns a recommendation and does not alter scheduler, frame rate or device state.
- API Gateway creates a route/idempotency plan and does not listen on sockets or dispatch handlers.
- DAG Runner orders tasks but never executes task callbacks or shell commands.
- Driver Manifest produces update candidates and a structured hand-off; the JSON handler itself does not install, enable, unload or sign drivers. Those changes belong to a separately approved and qualified host lifecycle adapter.
- MOST Build validates artifact metadata; it is not a MOST compiler or release signer.
- Brainfuck VM has bounded tape memory, instruction steps and output.
- `app_run` executes only the registered first-party handler selected by an exact application ID. It does not load plugins or arbitrary Python modules.

## Verification

```sh
python -m unittest tests.test_apps -v
python -m unittest discover -s tests -v
python -m reaper apps list
```

The suite is available through the Python reference runtime. Native C17 and freestanding target parity require separate implementation and differential conformance work.


## Content Foundry: offline creative workbench

Run the Reaper front-end with `python -m reaper examples/apps/content_foundry.rpr`, or use the JSON app contract directly. The `task` field selects one bounded operation:

| Task | Built-in result |
|---|---|
| `catalog` | Supported tasks and resource limits |
| `toolchain` | Local tool discovery for FontForge, Inkscape, GIMP, Krita, Blender, FFmpeg, Audacity, OBS, office/document tools and optional local neural runtimes |
| `route` | Deterministic keyword routing to a built-in task and any discovered local editor |
| `font` | CSS fallback stacks, local @font-face manifests and Unicode coverage ranges |
| `svg` | Escaped SVG primitives for icons and simple illustrations |
| `raster` | Deterministic procedural RGB PNG textures (solid, gradient, checker, stripes and noise) |
| `audio` | No local renderer: route metadata identifies VentuSample as the exclusive audio owner |
| `video` | FFmpeg argument-vector recipe with explicit approval; it is not executed |
| `text` | Markdown, CSV, deterministic sample records, placeholder copy and caller-supplied dictionary substitutions |
| `neural` | Local model-runtime discovery and explicit invocation-plan generation for Ollama/llama.cpp/ComfyUI tools |

All built-in non-audio generation is standard-library-only, deterministic when a seed is supplied, and offline. Generated binary payloads are returned as base64 in the JSON result. Audio tools may appear in the PATH-only external tool inventory, but Reaper does not generate, process or dispatch audio. Audio requirements belong to VentuSample. The inventory does not probe versions, launch applications, download model weights, call hosted inference APIs, open sockets or modify source files.

This is a practical non-audio content-production layer, not a claim that Reaper replaces a full interactive font editor, photo-retouching workstation, multi-track DAW, NLE, screen recorder or neural inference engine. Audio is routed to VentuSample as domain owner; the Content Foundry audio renderer has been removed. Font binary compilation, advanced photo editing, full video rendering and actual model inference remain delegated to explicitly installed local tools and require a user-controlled host integration. Native C17 parity is not claimed; the application runs through the Python reference-runtime `app_run` service.


## Application Forge: requirement-to-evidence engineering

`application_forge` accepts a versioned project request and returns one of four bounded operations: `catalog`, `decompose`, `analyze`, `plan` or `scaffold`. It checks requirement IDs, acceptance criteria, target matrices, dependency cycles, evidence artifacts and successful test/build/security checks tied to the current commit. Verification must cover every applicable target, not merely one platform.

The scaffold is returned as JSON content with per-file SHA-256 digests. It is not written to disk by the handler. Only registered Content Foundry recipes receive runnable adapter wrappers; unsupported features become explicit domain-engine implementation work, not no-op stubs. Caller-reported evidence remains unattested and the release decision is always `not-certified` until trusted host scanning, CI attestation and independent review exist.

Run `python -m reaper examples/apps/application_forge.rpr` and provide `examples/apps/fixtures/application_forge.json` when prompted. See `docs/REAPER_APPLICATION_FORGE_V1.md` for the request contract, evidence semantics, safety limits and DAK ANTHEM integration boundary.


Application Forge's source catalog is included as package data. It contains 50 distinct tool profiles and 200 capability statements extracted from the supplied Autarky encyclopedia, distributed across `publish`, `visual`, `audio`, `motion` and `foundry`. Use `task: decompose` with a project domain to expand all profiles in that domain, or pass `source_tool_ids` to select a narrower scope. The result contains stable source-tool/feature IDs and a follow-on `analyze` request.

## Writable outputs for every first-party application service

The application suite has no app-wide read-only mode. Every registered service returns a domain result that the CLI can commit atomically with the user-selected --output path. The service's inputs may be inspected without mutation; its result is a writable artifact that can be saved, versioned, compared or used by the next workflow.

| Service group | Writable result |
|---|---|
| Telemetry, logs, latency and source indexing | Validation reports, grouped log reports, percentile reports and source indexes |
| Game tuning, physics and moderation | Saved profile recommendations, calculation results and assessment reports |
| Tables, ledger and API routing | Normalized tables, reconciliation reports and route/idempotency manifests |
| Secret and driver inspection | Redacted findings and driver-update candidate manifests for a separately approved host adapter |
| DAG Runner and MOST Build | Dependency manifests and artifact preflight reports; task execution and compilation remain separate capabilities |
| Brainfuck VM | Bounded program output and execution receipt |
| Content Foundry | Generated asset payloads and manifests, saved by the caller to the selected output location |
| Application Forge | Project scaffolds; workspace_apply writes approved files, and workspace_verify saves bounded verification reports |

The workspace_apply service is the explicit file-materialization path for approved scaffolds. Other services do not silently write outside a caller-selected output path. If an output adapter is missing for a particular frontend, that adapter is a capability-level implementation gap; it must not be used to classify the application as read-only.
