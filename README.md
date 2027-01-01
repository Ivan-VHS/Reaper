# Clo Reaper — Flow-First Language Platform

**Windows release trust:** Reaper Studio tagged releases can Authenticode-sign the Windows application and setup installer. The release workflow retains its GitHub provenance attestation. See [release trust guidance](docs/RELEASE_TRUST.md); this does not bypass SmartScreen or antivirus scanning.

> **Project Atlas:** [Interactive module explorer](PROJECT_ATLAS.html) · [Architecture map](PROJECT_ATLAS.md) · [Control Center](control-center/index.html)

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><strong>CLO REAPER / LANGUAGE CORE / TOOLCHAIN / STUDIO</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · CLO REAPER</sub></p>

- Lexer, parser, syntax profiles and a structured language runtime for .rpr source files.
- Static analysis and diagnostics through the command-line interface.
- Explicit module imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- Canonical IR with a selectable Python bytecode VM; the tree-walk interpreter remains the compatibility path.
- REPL, JSON output, execution limits and optional hash-chained audit logs.
- Tooling and integrations for editors, frameworks and local project workbenches.

Clo Reaper is the integrated language platform built around the Reaper programming language: editor, compiler, runtime, and integrations form one contract-driven toolchain.

The Python reference runtime is the primary executable language implementation. Native C17 libraries and integrations are developing alongside it; they do not yet imply full native compiler parity, self-hosting or native ahead-of-time compilation for every language feature.

## Quick start

- Explicit language syntax and typed program structures.
- Diagnostics and conformance tests for language behavior.
- Command-line workflows and a desktop Studio environment.
- **NEKO:** one language/runtime namespace for legacy byte joining and the lossless NEKO v2 indexed container; neko.pack, neko.verify, neko.inspect and neko.unpack are available from Reaper source and the reaper-neko CLI.
- **RPR File Editor:** a multi-document `.rpr` source workbench integrated into Clo Reaper Studio, with canonical syntax/type diagnostics, syntax highlighting, safe saves and formatting.
- **Hyter:** a Reaper-native framework unifier with deterministic semantic pruning, `workframe.lock`, verified `wfplan.bin`, and explicit promote/rollback snapshots. v1 compiles bounded framework descriptors into plans; it does not claim universal cross-language source fusion or native executable code generation.
- Shared contracts and integrations across the Ivan-VHS project family.
- **Cognitive Compute Fabric:** portfolio-wide orchestration boundaries and optional NVIDIA/Triton provider contract ([architecture](docs/COGNITIVE_COMPUTE_FABRIC_V1.md), [Triton adapter](docs/TRITON_NVIDIA_INFERENCE_ADAPTER_V1.md)).
- **ImageForge:** offline local AI image generation, model registry, inference runtime, Reaper Studio UI and loopback API for Duck, Potreby and DIND.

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

## Native components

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

See the [Reaper growth and search-visibility playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), [offline HTML visibility audit](growth/search_visibility_audit.py) and [Google Sheets measurement workbook](growth/google_sheets_dashboard.gs). The playbook distinguishes implemented runtime capabilities from evolving native work.
