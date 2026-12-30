# Reaper: Flow-First Programming Language

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md) · [Control Center](control-center/index.html)


<p align="center"><strong>LANGUAGE CORE / TOOLCHAIN / STUDIO</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · REAPER</sub></p>

## 1. 🜏 ONTOLOGICAL CONTRACT

Reaper is the language substrate that turns authored source into structured, inspectable program intent; editor, compiler, runtime, and integrations are separate stages of one contract-driven toolchain.

## 2. ⚔️ SOVEREIGNTY DECLARATION

CLI and Studio run locally, but the current toolchain requires its documented Python package/runtime. ImageForge is an optional local service and does not bundle foundation-model weights. No zero-dependency or fully self-hosted compiler claim is made.

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- **NEKO:** one language/runtime namespace for legacy byte joining and the lossless NEKO v2 indexed container; neko.pack, neko.verify, neko.inspect and neko.unpack are available from Reaper source and the reaper-neko CLI.
- **RPR File Editor:** a multi-document `.rpr` source workbench integrated into Reaper Studio, with canonical syntax/type diagnostics, syntax highlighting, safe saves and formatting.
- **Hyter:** a Reaper-native framework unifier with deterministic semantic pruning, `workframe.lock`, verified `wfplan.bin`, and explicit promote/rollback snapshots. v1 compiles bounded framework descriptors into plans; it does not claim universal cross-language source fusion or native executable code generation.
- **.SPIT:** one managed C# 14 / .NET 10 assembly whose signature capability is **Project Compass & Impact Radar**. It maps a .NET workspace, follows project dependencies transitively, identifies NuGet version drift and structural risks, then produces a deterministic, digest-bound evolution plan. Use the `spit doctor`, `spit impact` and `spit plan` commands. Atomic State Weave backs its immutable graph and compare-and-commit snapshots. The report is static and read-only; it never runs project code or edits files. [Specification](docs/SPIT_V1.md).
- **NuGet distribution:** prepared as `Reaper.SPIT` (C# library) and `Reaper.SPIT.Tool` (global `spit` command). Public publication is gated on the reviewed release, NuGet package-ID availability and the `NUGET_API_KEY` Actions secret. [Release guide](docs/SPIT_NUGET.md).
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for DAK, Potreby and DIND.

- Opening or saving `.rpr` never executes source implicitly.
- Preserve stable `RPR-E####` diagnostics where defined.
- RPR File Editor uses atomic same-directory save and rejects symlink targets.
- Track compiler, runtime, self-hosting, and packaging maturity separately.
- Never claim local inference without a compatible backend and installed model.

## 4. 🔮 APEX STAGE ROADMAP

Current: language frontend, diagnostics, CLI, Studio, and safe RPR editor. Next: compiler/runtime parity, conformance fixtures, and versioned integration contracts. Apex target: a mature native toolchain with reproducible builds and stable cross-project IR/ABI boundaries; roadmap, not current guarantee.

## 5. ⚙️ BOOTSTRAP CHAIN

The documented chain installs the Python package in editable mode, checks a small `.rpr` program, then advances to editor and runtime workflows. ImageForge is installed separately when needed. No C89 seed compiler or dependency-free native bootstrap is claimed.

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
~~~

## 6. 🛡️ THREAT MODEL MATRIX

| Threat surface | Control / response | Limit |
|---|---|---|
| Accidental source execution | Separate edit/save/format operations from execution. | Safe-save is not an execution sandbox. |
| Symlink/path redirection | Atomic replace in the same directory; RPR editor rejects symlink targets. | Other file operations still depend on OS permissions. |
| Untrusted model/provider inputs | ImageForge is local and opt-in; validate backend and model availability. | Weights and backends are installed separately. |

## 7. 📐 CONFORMANCE VECTORS

Use language examples, parser/type diagnostics, regression fixtures, editor file-safety tests, and CLI checks. No compiler or self-hosting pass rate is claimed without the matching test suite and CI run.

**Explore:** [NEKO v2 container and language API](docs/NEKO_V2.md) · [NEKO compatibility](docs/NEKO_V1.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [.SPIT C# Framework](docs/SPIT_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

The commands below define the reproducibility route. They are not a universal pass-rate promise; use the CI run attached to the exact commit for current status.

## 8. 🗣️ ERROR DIALECT

The diagnostic dialect uses stable `RPR-E####` identifiers where defined. Editor errors should retain file path, line/column, operation, and OS error. Do not collapse parser, type, runtime, native compiler, and packaging failures into one status.

Preserve subsystem, operation, input context, native error details, and actionable recovery guidance. Stable numeric codes are used only where the project actually defines them; no code family is invented here.

## 9. 🧬 ABI / TYPE ALGEBRA

`.rpr` is the language-source contract. Diagnostics, editor operations, runtime interfaces, and ImageForge provider boundaries are distinct typed surfaces. Cross-project integrations must pin schema versions.

## 10. ⏳ TEMPORAL ANCHOR

- **Anchor date:** 2026-12-28
- **Baseline commit:** `efb9d17044465b736b31d5c6a90674e2faa55726`
- **Git tree object:** `b44f578f2bbe95ed7ed8dc0c9bc527d1c6a1decf`
- **Digest semantics:** native Git object ID; not relabelled as SHA-3 or a release signature.

The commit and Git tree IDs below identify the exact baseline snapshot used for this README rewrite. They are native Git object identifiers, not a fabricated SHA-3 digest or a claim of a signed release.

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.


## Search visibility and project growth

Use the [Reaper growth and search-visibility playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), [offline HTML visibility audit](growth/search_visibility_audit.py) and [Google Sheets measurement workbook](growth/google_sheets_dashboard.gs). The playbook distinguishes implemented runtime capabilities from evolving native work.


## Market, enterprise and growth strategy

See the [2027 market positioning, enterprise packaging, SaaS fit, SEO and 90-day growth plan](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md). It distinguishes current capabilities from commercial roadmap items and defines measurable adoption goals.


## Product site and market operations

- **Public product page source:** [product-site/index.html](product-site/index.html)
- **Quick start, team evaluation and alternatives:** [product-site/guides/](product-site/guides/)
- **Market, demo and enterprise runbook:** [marketing/GO_TO_MARKET_SYSTEM.md](marketing/GO_TO_MARKET_SYSTEM.md)
- **Privacy-safe CRM import template:** [marketing/crm/lead-import-template.csv](marketing/crm/lead-import-template.csv)
- **Search and growth strategy:** [docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md)

The product site is a static source in this repository. Its quality workflow checks titles, descriptions, headings, structured data, local links and accessibility basics. After this change is merged, enable **Settings → Pages → Build and deployment → Source: GitHub Actions** to publish it. Verify the generated Pages URL before adding canonical URLs, a sitemap or a custom domain. The CRM template contains pseudonymous IDs only; keep contact data in an approved CRM, not in Git.
