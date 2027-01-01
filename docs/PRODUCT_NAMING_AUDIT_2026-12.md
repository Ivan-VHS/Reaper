# Ivan-VHS Product Naming Audit — 2026-12-19

**Status:** first-pass portfolio audit and migration record  
**Authority:** [Product Naming Standard](PRODUCT_NAMING_STANDARD.md)  
**Scope:** the 10 repositories visible to the connected GitHub account during this audit. This covers repository identity, README titles and descriptions, named first-party applications, and selected cross-repository naming records. It is not a claim that every source identifier in every non-indexed repository has been exhaustively scanned.

## 1. Repository inventory

The following project identities were confirmed from repository names and README entry points:

| Repository | README identity | Canonical display identity | Decision |
|---|---|---|---|
| `Ivan-VHS/DAK` | `DAK` | **DAK** | Retain |
| `Ivan-VHS/Reaper` | `Clo Reaper` | **Clo Reaper** | Adopt platform brand; preserve Reaper as the language identity |
| `Ivan-VHS/Pytyliki` | `Pytyliki` | **Pytyliki** | Retain |
| `Ivan-VHS/OPlague` | `OPlague` | **OPlague** | Retain |
| `Ivan-VHS/VentuSample` | `VentuSample` | **VentuSample** | Retain |
| `Ivan-VHS/Kaskad` | `Kaskad` | **Kaskad** | Retain |
| `Ivan-VHS/Ynifed` | `Ynifed` | **Ynifed** | Retain |
| `Ivan-VHS/MEMENTO` | `MEMENTO` | **MEMENTO** | Retain uppercase identity |
| `Ivan-VHS/SAM` | `SAM — Safe Auto-Merge` | **SAM** | Retain acronym; keep category descriptor |
| `Ivan-VHS/Kungen` | `KUNGEN` | **KUNGEN** | Retain uppercase identity |

The GitHub repository slug is a locator and is not automatically a display-name rule. In particular, the existing `MEMENTO` and `Kungen` repository slugs remain unchanged.

## 2. Decisions for names that required review

The A/B/C review below follows the repository's Infernal Style naming procedure. Alternatives are recorded only for names with an observed naming conflict or an actual rename decision.

| Existing forms | A — Minimalist | B — Infernal | C — Domain | Selected |
|---|---|---|---|---|
| `DAK`, `Dak`, `DAK`, `Dac` for the OS | **DAK** | DAK Sovereign | Operating System | **DAK** |
| `Reaper`, `RIPER`, `REAPER` for the language | **Reaper** | Reaper Forge | Systems Programming Language | **Reaper** |
| Previous integrated-platform label | Reaper | Reaper Omega | **Clo Reaper** | **Clo Reaper** |
| `MEMENTO` / `Memento` | **MEMENTO** | MEMENTO Vault | Local-First Workspace | **MEMENTO** |
| `KUNGEN` / `Kungen` | **KUNGEN** | KUNGEN Dojo | Karate Learning Archive | **KUNGEN** |

**Rationale:** the registered product identity is the clearest, shortest stable name. Category descriptors belong beside the brand, not inside a replacement brand. The uppercase identity of MEMENTO, KUNGEN and SAM is deliberate; a universal Title Case conversion would damage their chosen identity rather than improve consistency.

The remaining portfolio brands — Pytyliki, Clo Reaper, OPlague, VentuSample, Kaskad and Ynifed — retain their canonical display identities. Reaper remains the programming-language name inside the Clo Reaper platform.

## 3. DAK operating-system identity

**DAK is the only canonical product spelling for the operating system.**

- `DAK` is the product name and the existing repository slug.
- `dak` remains valid where a lowercase technical namespace is required.
- `Dak`, `DAK` and `Dac` are not alternate OS names.
- The v1 project-contract schema now accepts `dak` as the canonical integration identifier.
- The historical OS schema value remains accepted only by the v1 compatibility boundary. New records must write `dak`.
- The old product-naming document that called the OS “Dak” has been replaced by the DAK naming canon.
- References to “DAK owns the kernel” and “DAK operating-system repository” were corrected to DAK in Reaper's architecture and continuity documents.
- A broken sovereign-canon link was corrected to the existing `DAK_SOVEREIGN_CANON.md` document.

## 4. Reaper language identity

**Reaper is the only canonical programming-language name.**

- The Reaper README, brand-positioning record and language canon use **Reaper**.
- A legacy extension-pack heading and its machine-readable language field were corrected to **Reaper**.
- The historical document path `docs/RIPER_CATALYTIC_LANGUAGE_PACK.md` remains as a compatibility locator and links to `docs/REAPER_CATALYTIC_EXTENSION_PACK.md`.
- The extension pack explicitly states that its `|>` and `??` forms are extension-profile material; it does not override the canonical `::` operator or the normative Reaper grammar.
- The language's category descriptor should be “Reaper programming language” or “Reaper systems language” in first-contact material.

## 5. Clo Reaper platform identity

**Clo Reaper** is the canonical display name for the integrated language platform previously referred to by an earlier working label.

- Product-facing platform titles, README headings, edition labels and Studio UI copy use **Clo Reaper**.
- **Reaper** remains the programming language name; language grammar, diagnostics, source syntax, compiler internals and language documentation continue to use Reaper where that is the technical subject.
- The existing GitHub repository slug `Ivan-VHS/Reaper`, `reaper/` source paths, package names, ABI symbols and serialized identifiers are preserved unless a separately versioned technical migration is approved.
- The version marker `Ω-1.0` is not part of the brand name and remains a specification/version identifier.

## 6. Compatibility exceptions — intentionally not renamed

| Existing identifier | Why it remains |
|---|---|
| `duck typing`, `docs/DUCK_LANGUAGE_PROFILE.md`, `duck_*` Reaper built-ins | These are technical structural-typing terms and existing language/runtime identifiers, not the DAK operating-system brand. |
| Historical OS-labelled C ABI types and macros in `include/reaper/dak_abi.h` | Existing public ABI names are preserved until a separately versioned migration updates producers, consumers and conformance tests together. |
| Historical OS identifier in the v1 schema | Legacy serialized value retained at the compatibility boundary; `dak` is the canonical value for new records. |
| `dak` lowercase paths and namespaces | Technical identifiers may remain lowercase where their owning contract requires it. |
| Repository slugs and existing source paths | Renaming a GitHub repository or public path can break links, workflows, packages and downstream consumers; display-name work does not authorize such migrations. |

Do not run a global replacement over language-runtime identifiers or compatibility symbols. Preserve Reaper's structural-typing terminology and existing public ABI until a versioned migration is ready.

## 7. First-pass cleanup applied on this branch

1. Added the canonical product registry and naming rules in `docs/PRODUCT_NAMING_STANDARD.md`.
2. Adopted **Clo Reaper** as the integrated platform brand while retaining **Reaper** as the programming-language name; updated English, Ukrainian, Russian and Chinese README entry points.
2. Added the standard link to all 10 accessible repository README entry points.
3. Replaced the conflicting OS naming canon with a DAK-only canon.
4. Corrected Reaper architecture and continuity wording that called the OS “DAK”.
5. Corrected the Reaper DAK boot-target document and fixed its sovereign-canon documentation link.
6. Added `dak` as the canonical project identifier while retaining historical v1 input compatibility.
7. Corrected the catalytic extension pack's displayed language name and metadata to Reaper, while preserving its old document path as a compatibility link.
8. Clarified that Anatidae is optional presentation vocabulary and does not control product identity.

## 8. Verification and remaining scope

**Verified in this pass:**
- The README in each of the 10 accessible repositories contains a link to the portfolio naming standard.
- All 10 README H1 identities were read back from the dedicated naming branch.
- `schemas/unified-project-contract.v1.schema.json` parses as JSON and declares `dak` as the canonical project identifier.
- `language/evolution_pack.json` parses as JSON and identifies its language as `Reaper`.
- The conflicting DAK canon and Reaper language documentation were read back from the branch after edits.

**Not claimed:** a complete source-code-wide rename of every symbol, a successful full test matrix, a merged deployment to `main`, or a review of repositories not visible to the connected GitHub account. Source-level public APIs, ABI, persisted fields, generated files and paths require owner-specific migration plans and regression verification before any rename.

