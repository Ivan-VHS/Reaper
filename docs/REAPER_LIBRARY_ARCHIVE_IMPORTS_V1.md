# Reaper library archive imports v1

**Destination:** `Ivan-VHS/Reaper`  
**Snapshot:** 2026-12-28

This import extracts source-oriented Reaper archives into explicit integration boundaries. It does not replace the canonical Reaper frontend, runtime, or compiler graph. Archive fingerprints, imported component destination roots and inclusion/exclusion decisions are in `REAPER_LIBRARY_ARCHIVE_IMPORTS_V1.json`.

## Imported packages

- **Native Systems Toolchain v1:** added as an experimental direct GNU assembly / Linux x86-64 System V path backed by Reaper-authored self-host modules. It does not emit C and does not claim cross-platform or full-language parity.
- **RIL 0.1.0:** unpacked under `integrations/ril/` as an optional low-level instruction-language toolchain and host bridge. It is not the canonical Reaper grammar and is not automatically enabled by the compiler.
- **Reaper Loom v0.1.0:** unpacked under `tools/reaper-loom-v0.1.0/`; the older MVP and bytecode caches were excluded.
- **OpenAI 34 source integration:** placed under `integrations/openai-34/`.
- **Reaper Pro Workbench 50:** source, descriptors and tests placed under `integrations/vhs-agent/workbench-50/`. Its local MCP adapter defaults to loopback and is not automatically started.
- **VHS Agent 50 skill packages:** recursively unpacked under `integrations/vhs-agent/workbench-50/packages/`; private account plugin IDs and private URLs are omitted from the catalogue.
- **Universal language Reaper port:** retained under `experiments/universal-language-v1/`, isolated from the canonical compiler path.

## Avoided duplicates and ownership leaks

RPR archive migration (#1197), VentuSample federation (#1200), and DAK systems target (#1284) already have Reaper-side extraction in open PRs; those files were not copied a second time. DAK OS binaries, DIND-owned engine sources, and the old Reaper 0.1.0-alpha full snapshot were not imported into the language/toolchain core.

No server, native executable, external plugin, or privileged operation is launched by this source import.
