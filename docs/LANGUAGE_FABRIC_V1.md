# VHS Language Fabric v1

**System:** VHS Language Fabric (VLF)  
**Application:** VHS Foundry  
**Canonical control language:** Reaper  
**Native mechanism and host language:** Pytyliki  
**Status:** architecture and versioned contracts introduced; Pytyliki now provides a bounded parallel batch host slice. Full foreign-language coverage and persistent always-on service supervision are not implemented.

> **Migration direction (15 December 2026):** first-party product logic is converging on its owning internal language. Existing Python, C/C++, Rust, JavaScript/TypeScript and shell implementations are migration sources, not permanent default owners of product behavior. They remain temporarily where required for compiler bootstrap, platform ABI, third-party dependencies or parity testing. Retire a source only after the internal implementation is executable, integrated and passes differential and target-level verification. The repository-by-repository scope and baseline are governed by [Internal Language Migration v1](INTERNAL_LANGUAGE_MIGRATION_V1.md) and [.vhs/internal-language-migration.v1.json](../.vhs/internal-language-migration.v1.json). This does not merge Reaper, Pytyliki, VENTU or OPL/OPLAG grammars.

> **Migration direction (15 December 2026):** first-party product logic is converging on its owning internal language. Existing Python, C/C++, Rust, JavaScript/TypeScript and shell implementations are migration sources, not permanent default owners of product behavior. They remain temporarily where required for compiler bootstrap, platform ABI, third-party dependencies or parity testing. Retire a source only after the internal implementation is executable, integrated and passes differential and target-level verification. The repository-by-repository scope and baseline are governed by [Internal Language Migration v1](INTERNAL_LANGUAGE_MIGRATION_V1.md) and [.vhs/internal-language-migration.v1.json](../.vhs/internal-language-migration.v1.json). This does not merge Reaper, Pytyliki, VENTU or OPL/OPLAG grammars.

## 1. Purpose

VLF gives every Ivan-VHS repository one language identity, one module contract, one interchange representation, one capability model and one route to execution. VHS Foundry is the shared local-first application for discovering language packs, importing source, inspecting toolchains, checking adapter compatibility, building cross-language projects and launching only verified execution plans.

The objective is not to replace every grammar with Reaper syntax. It is to remove incompatible project boundaries: each module declares what language it is, what adapter understands it, which semantic contract applies, what it may do and what evidence makes execution admissible.

**One contract, two canonical ecosystem languages, an open adapter ecosystem.**