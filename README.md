# Reaper: Flow-First Programming Language

> **Signature feature:** [Flow-First Language Pipeline — source → typed FlowIR → verified lowering → target artifact](PRODUCT_CORE_V1.md)

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md) · [Control Center](control-center/index.html)

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><strong>THE UNIVERSAL NATIVE LANGUAGE</strong></p>
<p align="center"><strong>One semantic core. Verified compilation. Native execution.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · CLO REAPER</sub></p>

- Lexer, parser, syntax profiles and a structured language runtime for .rpr source files.
- Static analysis and diagnostics through the command-line interface.
- Explicit module imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- Canonical IR with a selectable Python bytecode VM; the tree-walk interpreter remains the compatibility path.
- REPL, JSON output, execution limits and optional hash-chained audit logs.
- Tooling and integrations for editors, frameworks and local project workbenches.

Reaper is being engineered as one universal programming language and native compiler platform for the whole software stack: product and AI/data systems, cloud and distributed services, full-stack applications and developer tools, operating systems and security software, and enterprise/financial infrastructure. Its defining architectural goal is one coherent semantic core—from types, ownership and effects through verified IR and target-specific code generation—instead of five disconnected languages or runtimes.

The product promise is ambitious; implementation claims stay evidence-based. The current direct native executable path is a bounded signed-i64 expression profile for Linux x86-64/ELF64. It is not yet full-language AOT, a general-purpose target-neutral Machine IR backend, or a direct PE/COFF compiler. The scalar target-specific x86-64 Machine IR v1 is implemented and verified. A public `reaper-native-aot` driver exposes this bounded route; see [the native AOT contract](docs/REAPER_NATIVE_AOT_TO_EXECUTABLE_V1.md) for its exact supported subset and promotion gates.

The Python reference runtime is the primary executable language implementation. Native C17 libraries and integrations are developing alongside it; they do not yet imply full native compiler parity, self-hosting or native ahead-of-time compilation for every language feature.

## Quick start

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- **NEKO:** one language/runtime namespace for legacy byte joining and the lossless NEKO v2 indexed container; neko.pack, neko.verify, neko.inspect and neko.unpack are available from Reaper source and the reaper-neko CLI.
- **RPR File Editor:** a multi-document `.rpr` source workbench integrated into Clo Reaper Studio, with canonical syntax/type diagnostics, syntax highlighting, safe saves and formatting.
- **Hyter:** a Reaper-native framework unifier with deterministic semantic pruning, `workframe.lock`, verified `wfplan.bin`, and explicit promote/rollback snapshots. v1 compiles bounded framework descriptors into plans; it does not claim universal cross-language source fusion or native executable code generation.
- **.SPIT 0.2.0:** a C# 14 / .NET 10 framework for workspace architecture and compatibility work. Project Compass maps projects and packages; Impact Radar finds downstream consumers; Atomic State Weave provides deterministic immutable graphs and compare-and-commit snapshots. The optional **Roslyn API Radar** snapshots public declarations and reports removed/changed signatures before a release. Use `spit doctor`, `spit impact`, `spit plan`, `spit api snapshot` and `spit api compare`. Inspection is bounded and read-only; no project code is executed. [Framework spec](docs/SPIT_V1.md) · [API Radar spec](docs/SPIT_API_RADAR_V1.md).
- **NuGet distribution:** prepared as three coordinated packages — `Reaper.SPIT` (core), `Reaper.SPIT.Roslyn` (optional API compatibility), and `Reaper.SPIT.Tool` (global `spit` command). Public publication is gated on the reviewed release, package-ID availability and the `NUGET_API_KEY` Actions secret. [Release guide](docs/SPIT_NUGET.md).
- Shared contracts and integrations across the Ivan-VHS project family.
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for DAK, Potreby and DIND.

~~~bash
python -m reaper --version
python -m reaper --repl
~~~

Check a source file without executing it:

~~~bash
python -m reaper --check path/to/program.rpr
~~~

Run a Reaper program:

~~~bash
python -m reaper path/to/program.rpr
~~~

**Explore:** [NEKO v2 container and language API](docs/NEKO_V2.md) · [NEKO compatibility](docs/NEKO_V1.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [.SPIT C# Framework](docs/SPIT_V1.md) · [SPIT API Radar](docs/SPIT_API_RADAR_V1.md) · [Language overview](LANGUAGE.md) · [Architecture](ARCHITECTURE.md) · [Getting started](GETTING_STARTED.md) · [Releases](https://github.com/Ivan-VHS/Reaper/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

The repository also contains C17 components and CMake configuration. Build the native targets with a C17-capable toolchain:

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
~~~

## Platforms

The reference runtime targets Windows, Linux and macOS. The desktop application workbench is currently focused on Windows.

## Documentation

- [Language guide](LANGUAGE.md)
- [Getting started](GETTING_STARTED.md)
- [Project contract](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Examples](examples/README.md)

## Contributing and license

- **Anchor date:** 2026-12-28
- **Baseline commit:** `efb9d17044465b736b31d5c6a90674e2faa55726`
- **Git tree object:** `b44f578f2bbe95ed7ed8dc0c9bc527d1c6a1decf`
- **Digest semantics:** native Git object ID; not relabelled as SHA-3 or a release signature.

The commit and Git tree IDs below identify the exact baseline snapshot used for this README rewrite. They are native Git object identifiers, not a fabricated SHA-3 digest or a claim of a signed release.

## 11. 🎭 AESTHETIC ARCHETYPE

Dark Architect / Language Foundry: ink-black editorial surfaces, severe typographic hierarchy, precise diagnostics, restrained metallic accents, and minimal visual noise. README style does not dictate every Studio theme token.

## 12. 🔄 ECOSYSTEM SYMBIOSIS

Reaper is the language/automation layer for DIND production plans, OPlague evidence work orders, Noi workflow contracts, and local integrations. ImageForge provides optional local image inference; consumers own review and production decisions.

## 13. 🪦 ANTI-PATTERNS GRAVEYARD

No implicit execution on file open. No claim that the current frontend is already a complete native compiler. No bundled model weights. No hidden cloud inference. Do not conflate syntax checking, execution, compilation, and packaging.

## 14. 📜 LICENSE AS COVENANT

Apache License 2.0. Preserve LICENSE, NOTICE, and third-party notices. Patent, attribution, redistribution, and trademark terms follow the actual Apache-2.0 text; this README adds no proprietary covenant.

## 15. ✍️ AUTHORIAL SIGNATURE

Repository owner / maintainer handle: `Ivan-VHS`. No personal GPG fingerprint is asserted in this README. Verify commit signatures through GitHub's commit-verification metadata.

**Maintainer seal:** Ivan-VHS · **Repository:** Reaper · **Edition:** Sovereign 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims. No decorative promises.</sub></p>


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
