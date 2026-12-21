# Kontexa — product and Reaper distribution contract

**Maintainer:** Ivan-VHS  
**Code and documentation standard:** [Ivan-VHS Engineering Standard](IVAN_VHS_ENGINEERING_STANDARD.md)

**Product ID:** `jora.app.kontexa`  
**Python distribution:** `kontexa`  
**Canonical name:** Kontexa  
**Product boundary:** independent local application; not a Reaper plugin, language feature or runtime dependency.

## Architecture

```text
Local browser workspace
  ├─ source editor / language pair / glossary / history
  ├─ document map / progress / review report
  └─ loopback API (127.0.0.1 only)
       ├─ input and option validation
       ├─ document graph + context passport
       ├─ Markdown Structural Shield + semantic chunker
       ├─ bounded translation jobs + cooperative cancellation
       ├─ Chat Completions HTTPS / loopback provider
       ├─ SQLite context-aware translation cache
       └─ deterministic structure, number and glossary checks
```

Kontexa may be installed as a standalone Python distribution (`python -m pip install ./kontexa`) or shipped with the Reaper toolchain. This is a packaging relationship only: the Kontexa engine does not import Reaper modules, inspect compiler internals, compile `.rpr` files or require Reaper to run.

## Runtime and security boundaries

- The local UI and API bind to `127.0.0.1`; the browser API accepts only configured loopback Host/Origin combinations.
- The local service does not expose API keys through its read API. Credentials are memory-only unless local persistence is explicitly enabled.
- Provider URLs use HTTPS remotely; HTTP is allowed only for loopback hosts. HTTP redirects are rejected so the configured authorization header and document payload are not forwarded to an alternate destination.
- HTTP request sizes, document code points, glossary entries, option lengths, chunk sizes, provider timeouts and provider response size are bounded.
- Local responses include Content Security Policy, anti-framing, no-sniff, no-referrer and restrictive Permissions-Policy headers.
- Documents are submitted only to the provider explicitly configured by the user. Provider privacy and retention remain the provider's responsibility.
- Translation cache and configuration reside under the user's local profile; cache can be disabled or cleared.

## Translation contract

- One document is limited to 60,000 Unicode code points.
- Markdown and plain text are primary supported inputs. HTML and RST are accepted as text, not promised as full AST round-trip formats.
- Structural Shield protects code fences (including variable-length and unclosed fences), indented code, multi-backtick code spans, HTML raw/code regions, comments, templates, placeholders, URLs, link destinations, tables and Markdown delimiters.
- Semantic chunking preserves exact source reconstruction before provider calls. Each translated segment receives the global document outline, terminology context and rolling memory from the previous five segments.
- Numeric/unit signatures, protected-token multiplicity and hard glossary locks are deterministic release invariants.
- Ambiguity, negation, reference, semantic and tone checks are review signals; they are not mathematical proofs of correctness.
- Cancellation is cooperative between provider calls; an in-flight request cannot be forcefully interrupted and remains bounded by the configured timeout. Process shutdown may wait for it to complete or time out.

## Linguistics workbench v0.3

The local language service exposes GET /api/linguistics/catalog and POST /api/linguistics. Deterministic routes cover Unicode profiling and normalization, tokenization, lexical/script statistics, transliteration and concordance. Provider-assisted routes cover the language tasks listed in kontexa/linguistics.py and require the user's configured provider. Model-task input is capped at 20,000 characters; the existing long-document translation limit remains 60,000 Unicode code points.

Linguistic model output is structured, bounded, evidence-oriented and marked for editorial review. Reverse transliteration is explicitly approximate; regex tokenization and sentence segmentation do not claim language-specific morphological correctness. The locale preview uses browser Intl/ICU data.

Speech recognition and synthesis are not shipped adapters in this release. Transcript cleanup, phonetic text analysis, subtitle formatting and dubbing adaptation are text-only; exact audio timing and lip synchronization are not claimed.

## Distribution

Standalone application:

```bash
python -m pip install ./kontexa
kontexa --help
kontexa
```

Reaper toolchain integration:

```bash
python -m pip install .
kontexa
```

The root `pyproject.toml` exposes `kontexa = "kontexa.server:main"` and includes `kontexa` package data. A nested `kontexa/pyproject.toml` defines the independent `kontexa` wheel.

## Verification

```bash
python -m unittest discover -s tests -p 'test_kontexa*.py' -v
python -m compileall -q kontexa
python -m pip wheel --no-deps ./kontexa --wheel-dir dist
```

The `.github/workflows/kontexa.yml` workflow performs the test, Python compilation, standalone wheel build, isolated wheel install, packaged web-asset check and launcher smoke test on Python 3.10–3.13.

## Release maturity boundary

The implemented application, local API, package build and deterministic safety checks are testable locally. Translation quality still depends on a user-configured model and human review. A green local test suite or successful provider call does not certify semantic accuracy. PDF/DOCX ingestion, OCR, standards-complete HTML/RST AST transformations and multi-document batch processing are explicitly outside this release contract.


## Cognitive layer v1

The cognitive analysis profile, score heuristics, counterfactual branch schema and editorial resonance contract are specified in [KONTEXA_COGNITIVE_LAYER_V1.md](KONTEXA_COGNITIVE_LAYER_V1.md). All content interpretation remains explicitly reviewable; motif recurrence and acoustic metrics are not semantic proofs. The UI never applies a model-produced branch without a selected target range and explicit confirmation.


## Reaper domain-policy integration

The host adapter retains HTTP, external provider I/O, SQLite, worker lifecycle and secrets. Reaper's `kontexa/reaper/translation_policy.v1.rpr` owns request admission limits and is executed by the reference tree-walk runtime in the full Reaper distribution. The host validates JSON types before the policy is called. The standalone wheel uses and reports a bounded compatibility path through `/api/backend`. `/api/features` and the **Карта возможностей** UI expose all 100 source categories with conservative implementation status; roadmap-only speech, video, camera, OCR, cross-device and embedded-model functions are not presented as shipped.
