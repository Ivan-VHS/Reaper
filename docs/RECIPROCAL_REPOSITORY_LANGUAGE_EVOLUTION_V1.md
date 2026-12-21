# Reciprocal Repository-Language Evolution v1

**Status:** mandatory engineering standard for the Ivan-VHS repository set  
**Authority:** this document; local profiles refine scope but cannot override ownership or safety boundaries  
**Canonical implementation:** `selfhost/reciprocal_evolution.rpr`  
**Conformance tests:** `selfhost/reciprocal_evolution_tests.rpr`

## 1. Core rule

Every repository and its native language must develop together in both directions:

1. **Repository → language.** Distill durable repository capabilities into native language features: domain types, operators, standard-library modules, diagnostics, compiler passes, adapters, build support, tests, and tooling.
2. **Language → repository.** Turn mature language capabilities into native repository functionality: product modules, workflows, automation, validation, data models, applications, and maintainable domain services.

Both directions are assessed for every non-trivial task. A transfer is implemented only when it improves the receiving system's real work. A direction that does not apply is recorded with a concrete reason; it is not filled with decorative abstractions.

## 2. Adaptive distillation, not copying

A candidate capability is transferred only after its purpose, ownership, maturity, compatibility, cost, risks and evidence have been checked.

- Keep one canonical owner for every domain algorithm, ABI, source module and data contract.
- Extract the invariant, not the donor's file tree or naming. Re-express it in the receiving language and architecture.
- Preserve language grammar, type rules, runtime semantics, numerical behavior, provenance, resource bounds, public APIs and ABI.
- Use a versioned peer contract for cross-repository calls. A copied function, schema, parser or registry row is not an adapter.
- Foreign source is inspect-only until its frontend, semantics, backend, source mapping, diagnostics, sandbox, capability policy and conformance suite are verified.
- Do not promote a proposal, stub, manifest, mock backend or syntax checker into an execution claim.
- When two projects have similar features, compare their invariants and assign one owner; expose the other project's use through a narrow adapter.

## 3. Mandatory task loop

For each non-trivial coding, architecture, migration, debugging, testing or release task:

1. **Read the local agreement.** Inspect `AGENTS.md`, `.vhs/reciprocal-evolution.v1.json`, the language profile, owner modules, callers and tests.
2. **Identify the repository's durable capabilities.** Select only functions, models, evidence, constraints or workflows that are genuinely part of this project's domain.
3. **Inspect language maturity.** Verify the syntax, compiler, semantics, IR, runtime, standard library, tooling and test support that actually exist today.
4. **Assess both directions.** Record candidates for repository → language and language → repository, including explicit no-transfer reasons.
5. **Distill and assign ownership.** Choose native implementation, adapter, contract-only, hold or reject. Never duplicate ownership.
6. **Evolve the language in the same task when it is the blocker.** Implement the smallest coherent language feature in its owning repository, add Reaper-native or language-native positive/negative/boundary tests, then use it in the product work. If the feature is unsafe, too broad or outside the current task's compatibility envelope, record the blocker and a precise follow-up gate instead of faking it.
7. **Integrate the repository.** Add the reciprocal capability as a real module, tool, workflow, application feature or validation path. Keep host effects explicit and capability-gated.
8. **Verify both sides.** Test language semantics and repository behavior; test malformed input, bounds, determinism, negative permissions, migration parity and peer-contract compatibility as appropriate.
9. **Record the result.** Update local implementation maps and maturity only when evidence changes. State what remains partial, specified-only or blocked.

## 4. Language ownership

This standard does not merge grammars or force every repository to use the same syntax.

| Owner | Native responsibility | Reciprocal enrichment examples |
|---|---|---|
| Reaper | General application semantics, workflow policy, compiler semantics and cross-project orchestration | Repository domain models become Reaper types/modules; mature Reaper policy, diagnostics and workflow modules become product functionality |
| Pytyliki | Bounded native mechanisms, fixed-width values, memory, CPU/SIMD, ABI and target-specific host services | Native constraints become language types and contracts; mature language primitives become reusable native services |
| OPlague / OPLAG | Read-only platform, package, driver and native-library inspection; declarative manifests | Inspection findings enrich OPLAG declarations and diagnostics; OPLAG validation and manifest contracts enrich the inspection workbench |
| VentuSample / VENTU | Audio graph meaning, audio-domain DSP, offline rendering, provenance and audio budgets | DSP invariants enrich VENTU types/graphs; mature VENTU graph and render semantics become first-class product workflows |
| Kaskad | Mathematics-first models, proof claims and computational evidence | Exact mathematical structures inform Reaper-facing formal models; bounded native computation and independent verification strengthen Kaskad evidence |
| Ynifed | Decision snapshots, durable rationale and temporal context | Decision/evidence models inform Reaper contracts; Reaper's typed snapshots, lineage and reconciliation improve the archive without making Ynifed a fifth executable language |
| MEMENTO | Preservation, chronology, capsule and memory-domain behavior | Preservation invariants inform Reaper data contracts; verified Reaper pipelines provide repeatable capture, validation and retrieval |
| SAM | Merge policy, queue coordination and project-specific adapters | Merge-state and risk invariants inform Reaper policy; mature Reaper contracts and diagnostics become the native coordination surface |
| DAK | OS application policy and services through Reaper; bounded hardware/kernel mechanisms through Pytyliki | OS/service invariants enrich Reaper; mature Reaper modules drive native system workflows through explicit Pytyliki contracts |
| Kungen | Domain curriculum, method, pedagogy and governance; no standalone executable language is currently declared | Structured method constraints may inform Reaper validation/tools; do not invent a Kungen DSL or turn instructional prose into executable code |

Repository-local profiles refine this table. Existing C/C++/Rust/Go/Swift/JavaScript/Python or other sources remain only within their documented ownership and migration boundary; this standard alone does not authorize a rewrite.

## 5. Reaper's 500,000-character production gate

The aggregate Reaper target is **500,000 qualified source characters** in first-party, maintained, reachable, tested `.rpr` production implementation. This is an evidence gate, not a request to pad files. It supplements rather than replaces the repository's existing per-subsystem native Reaper expansion objectives.

A source record qualifies only when all of these are true:

- canonical owner and language are both `reaper`;
- path ends in `.rpr`;
- role is production, not test, example, documentation, registry, fixture or generated output;
- module is reachable from an owned module/API surface;
- behavior is covered by current positive and negative tests;
- source is first-party and not duplicated or vendored;
- source text passes the deterministic quote/comment-aware counter in `reciprocal_evolution.rpr`.

The counter excludes whitespace outside strings and `#` comments outside strings; it includes string payload and source delimiters. The inventory tool rejects malformed strings, duplicate paths and malformed qualification flags. The 500,000 gate reports both the qualified total and the remaining gap; it never changes maturity automatically.

**Baseline note:** the inspected Git tree contained 604 non-test/example `.rpr` blobs with 2,262,832 raw bytes. Raw blob size is not qualified source count; no target attainment is claimed from that measurement alone.

## 6. Required change record

Every cross-boundary change records:

- donor capability and receiving capability;
- canonical owner before and after;
- direction: repository → language, language → repository, or peer contract;
- adaptation performed and why direct reuse was rejected;
- language/compiler/runtime maturity before and after;
- source anchors, tests, benchmark or parity evidence;
- effects, privileges, resource bounds and rollback/migration plan;
- any no-transfer decision and its reason.

## 7. Acceptance gate

A change is accepted only when ownership is unambiguous, the receiving implementation is native or behind an explicit versioned adapter, semantic and compatibility claims match the code, failure paths are bounded, evidence is reproducible, and tests cover both directions. The Reaper-native validator in `selfhost/reciprocal_evolution.rpr` enforces profile shape, ownership, compatibility, transfer decisions, plan consistency and the qualified 500,000-character inventory gate.

## 8. Non-negotiable rule

Do not stop at a plan when the implementation is feasible. Do not write product logic in a foreign language merely because the local language is missing a feature: first improve the owning language where the task can safely carry that work. Do not force language work where no executable language exists. Preserve scope, prove behavior, and keep the repository and its language growing as one system.
