# Reaper source admission and format routing v1

**Contract:** `language/source-admission.v1.json`  
**Schema:** `schemas/source-admission.v1.schema.json`  
**Repository profile schema:** `schemas/repository-source-admission.v1.schema.json`  
**Native API:** `include/reaper/source_admission.h` / `src/source_admission.c`  
**Status:** routing contract and native filename gate implemented; foreign semantic adapters remain domain-owned.

## 1. Required boundary

Every supported source-like file must pass Reaper source admission before a parser, validator, VM, or delegated adapter is selected. Extension lookup is only a routing hint: the selected adapter must still validate the file contents against its versioned grammar and resource limits. The metadata API never opens a file, starts a process, loads a module, or grants capabilities.

Unknown and unregistered extensions fail closed. Reaper must not silently send an unrecognized suffix to the canonical `.rpr` parser. Explicit syntax selection may choose among registered Reaper profiles, but it cannot override a domain-owned `.ptl` or `.opl` route or reinterpret `.gdr` as ordinary Reaper source.

## 2. Five requested formats

| Suffix | Meaning and owner | Mandatory Reaper route | Actual processing boundary |
|---|---|---|---|
| `.ptl` | Pytyliki source family. The KREMNIY v1 subset contains target/layout/region/IRQ/contract declarations; other Pytyliki hardware constructs have a separate structural frontend. | `contract-validator` | Reaper admits and records the source identity, then selects a versioned Pytyliki frontend by declared module/profile. KREMNIY v1 has bounded semantic checks; the 21-construct hardware parser is structural-only. No `.ptl` file is executed by admission. |
| `.opl` | OPlague Language v1; OPlague owns the grammar and read-only inspection semantics. | `delegated-read-only` | Reaper admits and selects `oplague-opl-v1`; OPlague performs its own bounded check/run. Reaper does not parse it as `.rpr`, spawn a shell, load inspected DLLs/drivers or mutate devices. |
| `.ka` | Ukrainian keyword profile of Reaper. | `reaper-profile` | Exact registered Ukrainian aliases feed the canonical Reaper parser, AST, type checks, IR and managed runtime. Locale defaults to `uk`; no stemming, transliteration or guessed synonyms. |
| `.gdr` | GodRa mathematical notation; Reaper owns the grammar and native frontend. | `static-validator` | `reaper-godra` performs bounded syntax validation. `check`/`⊢` statements are proof obligations, not proven theorems. No evaluator or theorem-proving claim is made. |
| `.most` | Russian-language surface of Reaper, not an independent language. | `reaper-profile` | Exact registered aliases feed the same canonical Reaper parser/AST/IR/runtime. No morphology, stemming, transliteration or synonym guessing. |

The contract also records `.gdx` as the GodRa GDX/1 interchange envelope and preserves existing Reaper-owned profiles (`.rflow`, `.rpru`, `.rclass`, `.rpr2`). Each consumer repository carries a profile validated by `schemas/repository-source-admission.v1.schema.json`; it declares its role, the domain owners, the input extensions scanned, and the fail-closed policy.

## 3. IDE and editor boundary

Reaper IDE and Polyglot Studio recognize registered source suffixes in project navigation and allow them to be opened as text. `.ka`, `.most` and `.most-uk` receive Reaper-profile highlighting and are routed into the managed Reaper frontend. `.ptl`, `.opl`, `.gdr` and `.gdx` are not sent through the Reaper keyword highlighter or parser: they remain plain text/data views until their owning adapter provides its own editor integration. This prevents a generic editor fallback from being mistaken for a grammar implementation.

## 4. CLI boundaries

- `reaper-source-route FILE` reports the required owner, route and adapter using filename metadata only.
- `reaper-c` is the native C17 canonical `.rpr` CLI. It rejects `.ka`, `.most`, `.gdr`, `.ptl`, `.opl` and unknown suffixes rather than parsing them with the wrong grammar. `.ka` and `.most` remain supported by the Reaper managed frontend; this is not a claim of native C17 keyword-profile parity.
- `reaper-godra FILE.gdr` validates GodRa source syntax only. `reaper-godra --check-exchange FILE.gdx` validates the GDX/1 envelope and its embedded source.
- `.ptl` is validated by the Pytyliki-owned KREMNIY v1 semantic frontend or the hardware-construct structural frontend, selected from the declared module/profile. `.opl` is checked/run by the OPlague-owned CLI, subject to the OPL v1 read-only limits.

## 5. Capability and safety policy

1. Extension lookup is bounded, ASCII case-insensitive and allocation-free.
2. Unknown or malformed paths are rejected; there is no default parser fallback.
3. A route descriptor does not authorize execution. The adapter must independently verify schema/version, source contents, path containment, resource ceilings and explicit capabilities.
4. `.gdr` and `.gdx` are static validation/transport formats. Their proof obligations do not count as proofs.
5. `.opl` stays read-only: artifact bytes are inspected as data; no DLL or driver is loaded or executed. Only explicit report-file output is a write effect.
6. `.ptl` stays a declarative target/processor contract. A target declaration does not map physical memory or authorize hardware effects.
7. Reaper and domain owners retain separate grammars and semantic authority. Reaper is the required admission/orchestration boundary, not a replacement for Pytyliki or OPlague.

## 6. Conformance requirements

The native tests cover all five suffixes, `.gdx`, existing Reaper profiles, case-insensitive matching, nested paths, missing/unknown suffixes, explicit owner/adapter selection, and the non-executing boundaries of `.ptl`, `.opl` and `.gdr`. The C17 compiler and GodRa CLI reject files assigned to other adapters. The Reaper managed frontend selects `.ka`/`.most`/`.most-uk` profiles and refuses attempts to force delegated/static formats through the regular parser.

A format may be promoted to a full compiler/runtime frontend only after a content parser, typed semantics or verified descriptor model, stable diagnostics, positive/negative fixtures, bounded resource policy and end-to-end adapter tests all exist.
