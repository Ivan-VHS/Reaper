# Reaper — Brand Positioning and Communication v1

**Brand status:** existing language name retained; category clarity strengthened  
**Canonical name:** Reaper  
**Repository:** Ivan-VHS/Reaper  
**Portfolio standard:** [Ivan-VHS Brand, Naming and Market Communication Standard v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/BRAND_MARKET_STANDARD_V1.md)
**Product naming:** [Ivan-VHS Product Naming Standard](PRODUCT_NAMING_STANDARD.md)  
**Category:** systems programming language and local developer toolchain

## Brand statement

**Tagline:** Systems programming with a language of its own.

**Positioning:** Reaper is a distinct systems programming language and local developer environment for people who need source semantics, diagnostics, execution paths and native boundaries to remain inspectable.

**Promise:** Make systems intent explicit and language behaviour traceable from source through the supported execution path.

The public name remains **Reaper**. In first-contact copy, search titles, articles and conference material, prefer “Reaper programming language” or “Reaper systems language” so the category is unambiguous. Preserve the spelling, capitalization and .rpr source-file identity.

## Priority audiences

| Audience | Job to be done | Value to communicate |
|---|---|---|
| Systems and embedded developers | Express low-level intent with explicit semantics and boundaries | A purpose-built language with documented behaviour |
| Compiler and language-tooling researchers | Inspect grammar, diagnostics, IR and conformance | Versioned contracts and traceable implementation status |
| Tool and application builders | Use a coherent local language/toolchain workflow | CLI, REPL, editor foundations and composable contracts |

## Message pillars

1. **A language in its own right.** Reaper has its own syntax, grammar, diagnostics and semantic contract.
2. **Visible semantics.** The supported language slice is described by normative specifications and conformance material.
3. **Explicit execution boundaries.** Reference runtime, bytecode VM and native AOT path are described separately.
4. **A practical local loop.** Source, diagnostics, REPL/CLI and editor foundations support iterative development.

## Proof points to keep linked to implementation

- Semantic Core v1, grammar profile and conformance corpus.
- Lexer, parser, diagnostics and the documented reference execution path.
- Separate bytecode VM and the explicitly scoped native AOT subset.
- Local developer surfaces and documented editor integration foundations.

The README and migration roadmap remain authoritative for current status. Do not promote partial native support as whole-language parity.

## Claims to avoid

Do not claim a complete self-hosted compiler, complete Typed AST → verified IR → backend parity, finished package manager, full LSP/DAP semantic parity or a production-ready native compiler unless the relevant gates are actually met. Do not imply that an experimental native component replaces the reference runtime.

## Naming and search presentation

Use **Reaper** as the stable language brand. Use “Reaper programming language” in external descriptions and keep Reaper distinct from unrelated products or generic uses of the word. Keep module, operator and language-feature names governed by the repository's naming standard; product marketing must not trigger mass renames of code identifiers or public contracts.

The current naming improvement is therefore descriptive rather than a product rename: pair the established name with its category and strongest supported distinction.

## Visual and verbal identity

Use a precise, direct, technically literate voice. Prefer a short language example, a diagnostic excerpt or a conformance result to abstract superlatives. Reuse the existing repository visual and typography rules. A screenshot or syntax highlight must come from the real editor/tooling path and must not imply capabilities that are only planned.

## Promotion sequence

- Publish a “first program → diagnostic → execution” walkthrough for the supported language slice.
- Publish a separate native AOT status/demo that labels the subset and environment.
- Make the semantic specification, conformance corpus and migration status easy to reach from the project landing page.
- Gather feedback from systems-language users on syntax comprehension, error clarity and first successful build.
- Use technical articles and relevant communities before considering paid campaigns.

## Review metrics

Measure correct category identification, first successful program, conformance-example completion, repeat usage, issue resolution and qualified contributor interest separately. Record the version, environment and denominator for each metric. A star, clone or view is not proof of language adoption.
