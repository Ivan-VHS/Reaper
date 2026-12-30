# Ivan-VHS Product Naming Standard

**Status:** normative cross-repository naming standard  
**Version:** 1.1  
**Scope:** product and application names, repository presentation, documentation, UI labels, module names, file and directory naming, cross-repository references.

This document is the single source of truth for first-party product spellings. It standardizes identity and presentation; it does not claim that a concept is implemented merely because it appears in this catalog.

## 1. Canonical product registry

Use these exact display names and spellings in titles, prose, UI, release notes and cross-repository documentation.

| Canonical name | Product area | Repository / compatibility note |
|---|---|---|
| **Duck** | Operating system, kernel, platform services and desktop environment | Existing repository slug `DAK` is retained as a repository locator and compatibility namespace |
| **Clo Reaper** | Integrated language platform, compiler/runtime/toolchain product identity | `Ivan-VHS/Reaper` (repository slug retained) |\n| **Reaper** | Programming language and canonical source-language identity within Clo Reaper | `Ivan-VHS/Reaper` (language and technical namespace) |
| **Pytyliki** | Native processor diagnostics and repeatable measurement toolkit | `Ivan-VHS/Pytyliki` |
| **OPlague** | Hardware inventory, driver intelligence and controlled lifecycle workbench | `Ivan-VHS/OPlague`; `OPL` remains a distinct technical language/format identifier |
| **VentuSample** | Audio and sample-generation workstation | `Ivan-VHS/VentuSample` |
| **Kaskad** | Mathematical and formal research system | `Ivan-VHS/Kaskad` |
| **Ynifed** | Decision archive, federation language and contract tooling | `Ivan-VHS/Ynifed` |
| **MEMENTO** | Local-first task and context workspace built around RIFT | `Ivan-VHS/MEMENTO` |
| **SAM** | Safe Auto-Merge and repository-fleet control plane | `Ivan-VHS/SAM`; acronym spelling is intentional |
| **KUNGEN** | Karate learning, reference and practice archive | Existing repository slug `Kungen`; preserve the product's uppercase display identity |

### 1.1 Duck-owned application identities

These names are registered as first-party product/application identities. Their inclusion does not assert a particular implementation or release state.

| Canonical name | Role |
|---|---|
| **Mora** | Duck desktop shell and desktop environment |
| **Potreby** | Fully offline 1-v-1 fighting game for Duck |
| **Klipot** | Unified security center and security product family |
| **Illidia** | Game launcher |
| **Kavun** | Photo gallery |
| **Ka-bon** | Finance and expense application |
| **Gloverty** | Automation and gesture system |

Use each name exactly as written. Do not split, respell, translate or change the capitalization of a registered brand.

## 2. Mandatory spelling rules

- The operating system's sole user-facing product name is **Duck**. Use `Duck` in titles, prose, UI, release notes and portfolio references.
- Keep `DAK` as the existing GitHub repository slug and preserve established `dak` technical namespaces and compatibility identifiers. Do not use `DAK`, `Dak` or `Dac` as alternate user-facing product names.
- **Clo Reaper** is the canonical user-facing name of the integrated language platform.\n- **Reaper** remains the exact name of the programming language within Clo Reaper. Never spell the language name `RIPER`, `Riper` or `REAPER` in user-facing product copy.
- The hardware product is **OPlague**. Do not normalize it to `Oplague` or `OPLAGUE`. The separate identifier `OPL` is not a spelling of the product name.
- **MEMENTO** and **KUNGEN** retain their uppercase display identities. Their existing repository slugs remain locators.
- **SAM** remains uppercase because it is an acronym and established product identity.
- Preserve the exact internal capitals of **Pytyliki**, **VentuSample**, **Kaskad**, **Ynifed**, **Mora**, **Potreby**, **Klipot**, **Illidia**, **Kavun**, **Ka-bon** and **Gloverty**.

## 3. Product names and descriptive labels

Keep the brand separate from its category or application surface. Use clear descriptions such as:

- Clo Reaper platform; Reaper programming language; Clo Reaper Studio.
- Pytyliki Workbench.
- OPlague Workbench.
- VentuSample workstation.
- Duck desktop; Mora desktop shell.
- Klipot Security Center.
- Potreby fighting game.

Use **Studio** for an editing or creative production surface, **Workbench** for a technical inspection/configuration surface, and **Control Center** for a product's central navigation or status surface. These suffixes describe an application surface; they do not silently rename the underlying product.

Do not prepend Duck to independent product names. Clo Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM and KUNGEN remain independent identities. Within Clo Reaper, the programming language itself is named Reaper.

## 4. Identifier conventions

Follow the idioms of the implementation language rather than imposing one spelling on every language.

| Surface | Preferred convention |
|---|---|
| C functions, variables and source-level modules | `snake_case` |
| C constants and macros | `UPPER_SNAKE_CASE` |
| Python modules, functions and variables | `snake_case` |
| Python classes and public types | `PascalCase` |
| JavaScript / TypeScript functions and variables | `camelCase` |
| JavaScript / TypeScript types and classes | `PascalCase` |
| CLI commands and new CLI flags | `kebab-case` |
| New documentation filenames | `kebab-case.md` |
| JSON keys and wire fields | Preserve the owning schema's established convention |
| Acronyms and protocol names | Preserve their registered technical spelling |

Choose names that communicate the actual domain role, state, unit or operation. Do not add ornamental prefixes, invented synonyms or brand words to ordinary technical identifiers. A name must not promise a capability or guarantee that the implementation does not provide.

## 5. Compatibility and migration

Established technical uses of the word `duck` are not alternative OS names. Preserve the standard term **duck typing**, the Reaper structural-inspection profile and its `duck_*` built-ins. Preserve the existing `ReaperDuck*` C ABI symbol family until a separately versioned ABI migration is designed; these public symbols are compatibility identifiers, not the Duck product spelling.

The machine identifiers `dak` and legacy `duckos` remain schema/compatibility values only; neither changes the user-facing product name **Duck**. Preserve existing producer/consumer compatibility during any separately reviewed migration.


This is a presentation and naming correction, not authorization for destructive renames.

Do not rename a GitHub repository, default branch, source path, package, executable, public symbol, ABI entry, CLI flag, environment variable, diagnostic code, JSON key, database field, schema property, protocol identifier or persisted value solely to achieve visual consistency.

For the current cleanup, correct user-facing titles, headings, prose, product labels and new documentation references. Preserve legacy identifiers when they are part of a live contract. When a technical identifier genuinely needs migration:

1. inventory its owner, callers, generated sources and downstream repositories;
2. record the existing name and A/B/C alternatives;
3. select the most precise name and document the rationale;
4. introduce a versioned alias or migration where compatibility requires it;
5. update producers, consumers, fixtures and tests together;
6. run relevant tests and stale-reference searches before claiming completion.

The detailed source-identifier review procedure in [Infernal Style](INFERNAL_NAMING_STANDARD.md) remains in force. This document governs product identity and cross-repository display names.

## 6. Shared presentation vocabulary

Optional mascot, onboarding or decorative vocabulary may exist as a secondary presentation layer. It must never replace a registered product name, real action label, technical noun, error, security finding, consent decision, evidence field or serialized value. The ordinary interface must remain clear with decorative vocabulary disabled.

Every repository retains its domain vocabulary and visual identity. A shared naming standard does not force identical layouts, palettes, terminology or application architecture.

## 7. Acceptance checklist

- [ ] Product names match the canonical registry exactly.
- [ ] Duck is the only user-facing name for the operating system.
- [ ] Clo Reaper is used for the integrated platform; Reaper is used for the programming language.\n- [ ] OPlague, MEMENTO and KUNGEN use their canonical casing.
- [ ] Repository slugs and technical compatibility identifiers are not mistaken for product names.
- [ ] Independent products are not prefixed with Duck.
- [ ] New identifiers follow their implementation language's idioms.
- [ ] No public or persisted contract was silently renamed.
- [ ] Any actual identifier migration has an owner, compatibility plan and verification evidence.
