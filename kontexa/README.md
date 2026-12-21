# Kontexa

**Maintainer:** Ivan-VHS  
**Engineering standard:** [Ivan-VHS Engineering Standard](../docs/IVAN_VHS_ENGINEERING_STANDARD.md)

**Kontexa** is a local-first, context-aware translator for long technical, analytical and Markdown documents. It preserves document structure, protects code and embedded markup, applies a controlled glossary, and checks translated output for structural, numeric and terminology drift.

Kontexa is an independent application distributed alongside the Reaper toolchain. It is not a Reaper plugin, does not compile `.rpr` files and does not depend on the Reaper language runtime.

Jora can catalogue Kontexa through the optional `kontexa.workspace` integration component. This adds a composition and framework contract only; it does not turn Kontexa into a Reaper plugin or move provider credentials and execution into Jora. Kontexa remains independently packaged and continues to use its user-configured OpenAI-compatible translation provider.

## Product contract

| Contract | Supported behavior |
|---|---|
| Document size | Up to 60,000 Unicode code points per source document |
| Primary input | UTF-8 Markdown (`.md`, `.markdown`) and plain text (`.txt`) |
| Additional imports | `.rst`, `.html`, `.htm` are accepted as text; specialised AST round-trip is not claimed |
| Output | Markdown/text translation, source export, quality report JSON |
| Languages | 30 common language presets plus a custom language name |
| Translation engine | User-configured Chat Completions API endpoint |
| Provider transport | HTTPS for remote endpoints; HTTP only for loopback services |
| Runtime | Python 3.10+ standard library; browser UI uses local HTML/CSS/JavaScript assets |
| Dependencies | No third-party Python runtime dependencies |

The document limit is a local input contract, not a guarantee that one provider request accepts 60,000 characters. Kontexa splits documents into bounded semantic segments and submits them sequentially with shared context.

## Capabilities

- Desktop-first local web workspace with file import, drag-and-drop, text paste, Markdown/text export and a live translation editor.
- Markdown-aware segmentation with exact source reconstruction and heading paths.
- Reversible Structural Shield for fenced and indented code, multi-backtick code spans, HTML comments/tags and raw code/script/style/preformatted regions, templates, placeholders, URLs, link destinations, table separators and structural Markdown markers.
- Whole-document context graph, per-segment context passport and rolling memory across the previous five translated segments.
- Glossary candidate extraction and explicit rules: hard lock, preferred/allowed term and do-not-translate.
- Chat Completions provider adapter for hosted HTTPS services and local loopback endpoints such as Ollama-compatible servers.
- SQLite delta cache keyed by segment, neighboring context, document context, language pair, glossary, style, domain, model and provider endpoint.
- Deterministic checks for protected-token multiplicity, numeric/unit markers and glossary locks. Heuristic checks flag negation, references and likely ambiguities for review.
- Optional back-translation/tone audit and 2–3 contextual alternatives for selected ambiguous phrases.
- Local browser history, document map, progress/cancellation controls and machine-readable quality report.
- Strict input validation, loopback-only API, same-origin checks, Content Security Policy and no-follow provider HTTP transport.

## Linguistics workbench (0.3.0)

The workspace adds a **Языковая лаборатория** view with local and provider-assisted operations.

- Local: Unicode tokenization with code-point offsets, lexical/script profile, NFC/NFD/NFKC/NFKD normalization, Ukrainian/Russian transliteration profiles, approximate reverse transliteration, literal concordance, and per-code-point Unicode inspection.
- Locale preview: browser-native Intl formatting for dates, number/currency formats, plural categories and selected time zones, plus LTR/RTL and vertical-writing preview.
- Provider-assisted: translation, localization, morphology, syntax, lexical/phraseological analysis, semantics, pragmatics/discourse, text-based phonetic/IPA analysis, proofreading, tone/style transfer, summary, paraphrase, glossary suggestions, entity annotation, classification/intent, tagging, subtitle formatting, dubbing adaptation, transcript cleanup and constrained generation.
- Model outputs use a bounded JSON contract and are explicitly marked for human review. Probabilistic linguistic interpretation is not presented as proof.
- Audio recognition and speech synthesis adapters are not connected. Speech-related features in this release are text workflows only; exact timecodes and lip-sync are never fabricated.

Advanced model-assisted tasks accept up to 20,000 characters each. Use document translation for long-form content.

## Install and run

Python 3.10 or newer is required.

Install the standalone application from the repository root:

```bash
python -m pip install ./kontexa
kontexa
```

Or run it directly from the source checkout:

```bash
python -m kontexa
```

The application opens at `http://127.0.0.1:8765`. Stop it with `Ctrl+C`.

Optional arguments:

```bash
kontexa --port 9000
kontexa --no-browser
kontexa --help
```

When installing the complete Reaper toolchain from the repository root, Kontexa is also included and exposed as the `kontexa` console command. Its runtime remains independent of Reaper.

## Configure a provider

Open **Настройки движка** and configure:

- **API Base URL** — for example `https://api.example.com/v1`, or a loopback local server such as `http://127.0.0.1:11434/v1`.
- **Model ID** — the exact model identifier accepted by that server.
- **API key** — optional for local keyless providers; use the key required by a hosted provider.
- **Timeout** — 15–300 seconds per provider request.

Use **Проверить соединение** before translating a large document. The key is held in process memory by default. Enable **Сохранить API-ключ** only when you explicitly want it stored in the local user configuration directory. On POSIX systems the config file is created with mode `0600` where supported. Remote providers must use HTTPS, and Kontexa rejects redirects rather than forwarding credentials or document content to another URL.

Kontexa sends document segments only to the provider configured by the user. The local application binds to `127.0.0.1`, validates same-origin requests, and never returns the stored API key from its read API. Review the provider's data-handling and retention policy before translating confidential material.

## Local data

- Configuration: `%APPDATA%/Kontexa/config.json` on Windows, or `$XDG_CONFIG_HOME/kontexa/config.json` (default `~/.config/kontexa/config.json`) on other platforms.
- Translation cache: `%LOCALAPPDATA%/Kontexa/translation-cache.sqlite3` on Windows, or `$XDG_DATA_HOME/kontexa/translation-cache.sqlite3` (default `~/.local/share/kontexa/translation-cache.sqlite3`) on other platforms.
- Draft and browser history: the current browser profile's local storage. Clear history there or use the in-app history control.
- Provider credentials: memory-only unless the user explicitly enables local persistence.

The cache can be disabled or cleared in settings. Clearing the translation cache does not clear the browser's local document history.

## Quality and review contract

- Structural Shield token integrity, numeric signatures and hard glossary locks are deterministic checks. A mismatch is surfaced and the report cannot be marked clean.
- Ambiguity, pronoun-reference, negation and model-based semantic/tone audits are review signals, not formal proofs.
- A successful API response does not prove that the translation is correct. Human review is required for legal, clinical, safety-critical, financial and contractual material.
- The product does not claim a fixed semantic accuracy percentage. Translation quality depends on the configured model, source text, domain, glossary and review process.
- Cache reuse is context-aware, not a proof of complete semantic dependency analysis. Global changes to a document can still require a full retranslation.
- Cancellation is cooperative between provider requests. An already-running provider request is bounded by its configured timeout and cannot be forcibly interrupted by the local UI; shutdown may therefore wait for an in-flight request to finish or time out.
- HTML and reStructuredText files are accepted as text inputs; Kontexa does not claim a full standards-compliant HTML/RST AST transformation in this release.
- PDF, DOCX, scanned-document OCR and simultaneous multi-document batch jobs are not part of this release contract.

## Verification

From the repository root:

```bash
python -m unittest discover -s tests -p 'test_kontexa*.py' -v
python -m compileall -q kontexa
python -m pip wheel --no-deps ./kontexa --wheel-dir dist
```

The dedicated **Kontexa release contract** workflow runs the test suite and standalone wheel smoke test on Python 3.10, 3.11, 3.12 and 3.13.

## Package identity

- Product: **Kontexa**
- Package ID: `jora.app.kontexa`
- Python distribution: `kontexa`
- Slug: `kontexa`
- Local API: loopback HTTP v1
- Product implementation: Python standard-library service + HTML/CSS/JavaScript workspace


## Cognitive translation layer (0.2.0)

Kontexa now adds counterpoint chronology for recurring lexical motifs across sections, a heuristic score layer for sentence rhythm and acoustic density, and a tension map for polysemy, contrast and figurative signals. These are inspectable evidence signals—not proof of authorial intent or exact phonetic scansion.

A configured provider can generate four counterfactual translation branches (literal, idiomatic, subtext, terminological), each with explicit gains, losses and adjacent-text effects. Branches are review-only and never auto-applied. The editor must select the target range and confirm replacement.

Approved voice, motif, rhythm, compensation, gap and register decisions form a local resonance contract. They are passed into translation context and cache identity. The local decision log supports revocation and restoring the previous snapshot. See [Cognitive Layer v1](../docs/KONTEXA_COGNITIVE_LAYER_V1.md) for the contract and evidence boundaries.


## Reaper domain backend

With the full Reaper distribution installed, translation request acceptance is executed by `kontexa/reaper/translation_policy.v1.rpr` through Reaper's bounded reference runtime. The host validates untrusted JSON types and owns HTTP, provider I/O, SQLite, process lifecycle and secrets; Reaper owns the product-level document, language-pair and segment-size decision. Runtime mode is reported by `GET /api/backend` and `GET /api/health`.

The standalone Kontexa wheel remains independent. Without Reaper installed it uses an explicitly reported compatibility validator. The feature map distinguishes implemented, partial and planned categories; it does not claim audio, camera, OCR, embedded offline MT or other roadmap-only behavior as shipped.
