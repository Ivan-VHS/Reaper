# Reaper Ecosystem Migration v1

**Coordinator:** Ivan-VHS/Reaper  
**Canonical language:** Reaper (`.rpr`)  
**Scope:** 29 source languages, query languages, target artifacts and interchange/build formats across 10 repositories  
**Status:** migration policy and inventory are introduced; per-language conversion and execution remain unimplemented until their evidence gates pass.

## Decision

All general application behavior, business rules, orchestration, validation, compiler-facing policy and new product logic converge on **Reaper**. The language is developed alongside the migration: when a real source example exposes a missing Reaper capability, implement the smallest versioned language/runtime feature, add a regression fixture, and only then use it in the migrated module.

This is a semantic migration, not a file-extension campaign. An unchanged source filename is not proof of conversion; a new `.rpr` wrapper is not proof that the wrapped foreign program has been migrated.

## Included surfaces

Python, C, C++, C#, JavaScript, TypeScript, Rust, Go, Java, Kotlin, Swift, PHP, Ruby, Lua, Zig, Haskell, Erlang, Elixir, SQL, Bash, PowerShell, Assembly, HTML, CSS, JSON, YAML, Markdown, Dockerfile and Malbolge are registered in:

- `language-fabric/v2/reaper-ecosystem-migration.v1.json`
- `language-fabric/v2/reaper-ecosystem-migration.v1.schema.json`

The registry records source extensions, source role, owning repositories, a migration strategy and the semantic properties that must survive. Every entry is currently `planned`, disabled and not executable through this migration surface. Cataloguing is not conversion.

## What “everything to Reaper” means

- **Executable application logic** is rewritten in Reaper, using Reaper's own types, functions, contracts, effects, modules and tests.
- **Language-specific behavior** is preserved, not guessed away. Examples include Rust ownership/drop behavior, Swift ARC, Go channel ordering, Haskell laziness, Erlang supervision, JavaScript coercion/prototypes, SQL NULL and transaction semantics, shell expansion, and C/C++ ABI and lifetime rules.
- **SQL** becomes a typed query/transaction contract owned by Reaper; database dialect, relational behavior and transaction guarantees remain explicit.
- **HTML/CSS** remain interoperable document and style formats. Reaper owns generators, validators, UI logic and application behavior; it does not replace the browser's DOM or CSS engine.
- **JSON/YAML** remain data-exchange formats. Reaper owns parsing policy, validation, schema contracts and transformation behavior; serialized data remains serializable.
- **Markdown** remains editorial and documentation content. Reaper owns documentation tooling and structured checks, not the human prose itself.
- **Dockerfile** remains a build/deployment descriptor until a compatible Reaper build planner can reproduce build stages and image behavior.
- **Assembly** remains a target artifact where the target ABI, boot path, interrupt entry or hardware boundary requires it. Reaper owns its generation and verification.
- **Malbolge** is handled as an isolated, deterministic compatibility VM with strict instruction and resource limits. It is never executed as ambient host code.

## Repository ownership

| Repository | Reaper migration responsibility | Retained boundary |
|---|---|---|
| Reaper | Canonical language, compiler, runtime, IR, standard library and orchestration | Python/C17 bootstrap stays until clean self-hosting and parity evidence |
| Pytyliki | Product policy moves to Reaper; native mechanisms are called through versioned contracts | Bounded memory, ABI, processor and device mechanisms |
| OPlague | Device/driver inspection policy, workflow and package rules | Explicit native Windows device and driver service boundary |
| VentuSample | Project, preset, sample and offline-render orchestration | DSP kernels until numerical and real-time parity is measured |
| DAK | Duck OS applications, user-space services and system policy | Kernel, boot, drivers and ISA-specific code until target parity |
| Kaskad | Research tooling, computation orchestration and report generation | Formulas, proof evidence, citations and source provenance |
| Ynifed | Decision and lifecycle workflows | Durable snapshots and audit data |
| MEMENTO | RIFT/application workflow and typed persistence contracts | Transactional database and native persistence boundaries |
| SAM | Adapter coordination and canonical conformance policy | Foreign samples retained as fixtures until their adapters pass |
| Kungen | Executable catalog transforms, validators and publishing workflows | Martial-arts methodology, lesson plans and editorial Markdown remain content |

## Execution and safety contract

The migration intake is **inspect-only**. It does not invoke discovered compilers, shells, package managers, foreign runtimes, database statements or native libraries. There is no implicit filesystem, network, process, device or hardware authority.

A source format may become executable only after all relevant gates pass:

1. Inventory the complete tracked surface, owner, build path, behavior and existing tests.
2. Build a bounded frontend with exact file identity, diagnostics and source spans.
3. Specify and implement types, evaluation order, numeric behavior, memory/lifetime rules, concurrency, errors and effects.
4. Lower into verified typed VHS IR with SourceMap, ownership/effect facts and resource bounds.
5. Use a qualified Reaper backend or a reviewed opaque ABI artifact. Unsupported constructs must fail closed or remain opaque.
6. Pass positive, negative, malformed-input, boundary, deterministic replay, fuzz and differential tests against the legacy baseline.
7. Retire the old implementation only after a clean checkout builds and verifies without it.

A language is not “migrated” merely because it has an extension entry, syntax highlighting, a parser, an installed compiler, a generated wrapper, or a successful compile of one sample.

## NEXT-10 execution horizon

1. Freeze the 29-language / 10-repository inventory and validate every entry against the schema.
2. Implement source intake and migration-surface diagnostics with stable codes, exact paths and source digests.
3. Add frontends incrementally, starting with the actual languages found in each repository; use compiler-native AST/IR APIs where available.
4. Complete typed VHS IR v2 verification for types, control flow, dominance, effects, ownership and resource bounds.
5. Migrate pure, deterministic modules first and compare their outputs with the legacy implementation.
6. Add managed/dynamic language semantics, including exceptions, coercions, garbage collection, ownership, async and actor scheduling.
7. Add SQL query/transaction contracts and effect-gated shell/process workflows.
8. Add HTML/CSS and JSON/YAML/Markdown/Dockerfile readers, validators and generators without destroying their interchange formats.
9. Build the bounded Malbolge compatibility VM and target-assembly emit/verify path.
10. Run cross-repository parity, packaging, clean-checkout and retirement checks; remove bootstrap code only when evidence allows it.

Each stage is refreshed from repository evidence. Work advances only on the owning repository's branch and through a reviewable change. No main-branch protection, independent review, required CI or license boundary is bypassed.

## Reaper-native migration surface

`language-fabric/v2/migration_surface.rpr` is the first executable intake catalogue written in Reaper. It lists all 29 requested surfaces, resolves a canonical extension/filename token to its source identity, preserves the explicit C/C++ ambiguity for `.h`, and returns disabled for every planned adapter. The conformance example exercises all 29 entries and the fail-closed cases.

The JSON registry remains the versioned interchange manifest; this .rpr catalogue is the executable language-side view. They must be reconciled by repository validation before adapters are promoted. The native C17 classifier is a read-only bootstrap view only.

## First executable policy

`language-fabric/v2/examples/reaper_migration_policy.rpr` codifies the migration admission rule in Reaper: a foreign source may execute only when its frontend, semantic bridge, IR verifier, backend, conformance evidence, explicit capability grant and resource budget are all present. Its negative cases are conformance examples, not an execution engine.

The C17 `migration_surface` module is deliberately limited to read-only suffix/filename classification for native intake tooling. It has no compiler invocation, filesystem traversal or foreign execution capability. It is a temporary bootstrap boundary; Reaper-native intake will replace it after the equivalent .rpr implementation and tests exist.
