# Repository-wide coding agreement
> **Shared engineering baseline:** Read [SYSTEM_CONTEXT.prompt](SYSTEM_CONTEXT.prompt) and [IVAN_VHS_STYLE_MANIFESTO.md](IVAN_VHS_STYLE_MANIFESTO.md) alongside this file. This file contains repository-specific rules; the shared context supplies the portfolio-wide workflow and ownership contracts. Preserve this repository's product role, local safety boundaries and authoritative APIs. Where a shared preference conflicts with a local safety, architecture, licensing or compatibility contract, the local contract takes precedence.


Write code that reads like careful, idiomatic work maintained by a person.

- Choose names that explain a value's role and a function's responsibility.
- Prefer direct control flow and small, cohesive functions over clever compression.
- Add an abstraction only when it removes real duplication or gives a concept a clear home.
- Keep comments for intent, constraints, trade-offs, and non-obvious decisions; do not narrate each line.
- Keep error handling explicit and close to the operation that can fail.
- Follow the conventions of the surrounding module instead of imposing a broad rewrite.
- Preserve observable behavior, public APIs, ABI, serialized formats, ordering, timing, numeric precision, threading, and UI behavior unless a task explicitly requires a change.
- Inspect callers and tests before changing a function or data shape.
- Do not mass-rename symbols, split files, or introduce generic frameworks merely to make code look different.
- Do not hand-edit generated, vendored, or fixture files unless their source of truth is also updated.
- Make focused changes, review the complete diff, and run the narrowest relevant tests plus the project test suite when practical.
- Format changed files with the repository's formatter; apply repository-wide formatting only in reviewed batches with a clean baseline and test coverage.

## Verification and delivery

- Add positive, negative, malformed-input, boundary and deterministic replay tests for each behavior change.
- Prefer Reaper-native test fixtures; use Pytyliki for native mechanism and ABI tests.
- During migration, compare replacement behavior against the legacy baseline; do not treat legacy-only tests as migration evidence.
- Run the narrowest affected checks, the repository suite and cross-repository contract checks when available. Report commands and results exactly.
- Keep changes small and reviewable. Do not mass-rename, bulk-format or change generated files without updating their source of truth.
- Never claim self-hosting, backend parity, real hardware access or completion without fresh build/test evidence.
- Keep main protected. Use focused branches and reviewable pull requests; do not bypass required checks or approvals.

## Architectural naming

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. Apply [Ivan-VHS Product Naming Standard](docs/PRODUCT_NAMING_STANDARD.md) to user-facing product names and cross-repository references; DAK and Reaper spellings are mandatory. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.

Apply the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md) to code and repository structure. For each candidate rename, record A/B/C alternatives, the selected name, rationale, semantic invariant, compatibility impact, affected callers and verification. Preserve established language idioms, domain terminology, public contracts and repository-specific boundaries; do not rename for decoration.
## VHS three-workstream routing (mandatory)

Use the [VHS Language Work Router v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md), its machine-readable registry and each target repository's `.vhs/workstream-map.v1.json` as the authoritative task selector. Validate the local map with its mirrored schema.

- The five canonical language tracks are Pytyliki (low-level systems), Oplag (cloud-oriented), Ventu (syntax-oriented), Reaper (general-purpose systems) and Ynifed (decision-context). The four-project compiler federation remains an implementation/interchange subset; it does not erase the fifth track or declare every track executable.
- Classify every non-trivial task into exactly one primary stream: Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering. Add secondary streams only for a concrete versioned boundary.
- For a broad “улучшить железо” request, route generic native implementation to Pytyliki. Route DAK kernel/boot/device integration to DAK, read-only inventory to OPlague/OPL, cloud resource modelling to Oplag, Ventu syntax/audio-domain work to Ventu, and decision history to Ynifed.
- Reaper remains coordinator and owns `.rpr` semantics, general application policy, shared contracts and cross-domain orchestration. It must not absorb domain-owned implementation sources.
- OPlague OPL (.opl) and Oplag (.oplag) are distinct. Ventu `.vnt`, Ventu Audio Script `.vas` and Sonic metadata are distinct. Preserve their individual source formats and maturity.
- For a generic language task, inspect all five tracks and select the earliest relevant verified blocker in the source-to-conformance pipeline. Do not invent language features or promote specifications, parser slices, manifests or fake backends to runtime claims.
- Ynifed is a first-class decision-context language track in the routing catalog, but its current project does not ship a dedicated parser/runtime; Reaper `.rpr` contracts remain Reaper-owned and the Python host adapter remains compatibility-only.
- Preserve single-owner-per-artifact, ABI, source maps, effects, resource bounds, provenance, security boundaries and migration gates.
## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- Reaper owns language semantics, compiler policy, typed IR, application/domain logic and orchestration. Delegate bounded native mechanisms and target-specific host services to Pytyliki through explicit versioned contracts.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Inspection and ingestion never auto-run imported source. An operator may separately launch user-mode foreign-language code as a child process through an explicitly selected, locally installed matching toolchain and a qualified supervisor with resource limits; this external-process path does not require a Reaper language adapter. A versioned adapter, semantic/source-map bridge and conformance evidence remain required for semantic import, IR lowering, cross-language calls or in-process execution.
- A language catalogue entry, syntax parser, installed compiler or metadata validation does not by itself establish Reaper-native or integrated execution support. External-process execution, semantic integration and native Reaper execution are reported as separate capabilities with separate evidence.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## Ivan-VHS Engineering Operating Profile (2026-12-04)

This section translates the owner's durable engineering preferences into repository behavior. It supplements—not replaces—this repository's architecture, safety policy, language profile, contribution guide, and release gates. Local contracts take precedence whenever a general ecosystem ambition conflicts with verified repository reality.

### Design intent

- Think in systems and interfaces: optimize the whole ecosystem while keeping each repository a bounded, independently testable component.
- Favor depth, precision, craftsmanship, useful originality and durable capability over superficial feature count, code volume, branding changes or inflated claims.
- Treat ambitious goals as a sequence of small, complete vertical slices. Every slice must have a concrete user/developer outcome, an owner, explicit inputs/outputs, a contract and an executable acceptance check.
- Preserve context without bloating it: maintain concise architecture maps, decision records, current-state/evidence ledgers and next-action notes. Read the smallest authoritative sources needed for the task; do not reconstruct architecture from stale chat or assumptions.
- Prefer automation, reproducible tooling, strong diagnostics, tests and documentation that reduce future cognitive load and make progress inspectable.

### Execution and prioritization

1. Inspect the real repository, working state, ownership map, dependency graph, contracts, tests and CI before editing.
2. Rank work by user value, risk reduction, dependency leverage, maintainability and evidence—not by novelty or apparent size.
3. Make the smallest semantically complete change that advances the larger roadmap. Avoid unrelated refactors, speculative frameworks and parallel edits to shared contracts.
4. Complete a vertical slice end-to-end where feasible: implementation, negative/boundary tests, integration, docs and automated verification.
5. When a broader capability is not yet supportable, implement and verify the strongest bounded slice; document the precise gap and next dependency rather than simulating completion.
6. Use parallel contributors only for genuinely independent work with frozen interfaces, separate file ownership and an integration test. The coordinator owns contract reconciliation and final verification.
7. Repair failures by root cause. After repeated attempts reveal an external or architectural blocker, stop looping, preserve logs and report the reproducible blocker and recovery path.

### Quality and completion invariants

- Every change must preserve or improve architectural clarity, reliability, security, reproducibility, modularity or developer efficiency; explain the trade-off when it cannot.
- Keep public API/ABI, syscall, file-format, numerical, timing and hardware contracts versioned and regression-tested.
- Distinguish implemented, tested, experimental, simulated, host-dependent and planned capabilities. Never infer production readiness from a manifest, mock, UI preview or successful metadata check.
- No fake tests, empty handlers, unverified success claims, silent error swallowing, needless mass renames or generated-file edits without updating their source of truth.
- Keep user data and existing repository changes safe; review the full diff and verify the resulting branch/PR/CI state before reporting.
- A task is complete only when its stated acceptance criteria pass or the remaining blocker is precisely documented with evidence, impact and a concrete next step.

### Ecosystem coherence

The ecosystem roadmap (DAK, Pytyliki, Kaskad, OPlague/Oplag, Reaper and Ventu/VentuSample) is a strategic direction, not proof that every proposed subsystem or product name is already implemented. Follow the checked-in federation, language profile, ADRs and repository-specific ownership as the current source of truth. Cross-repository changes require explicit versioned contracts, compatibility evidence and coordinated tests; do not force a migration merely to make repositories look uniform.

### Required completion note

Use the [VHS AutoForge Ecosystem Hardening Standard](docs/AUTOFORGE_ECOSYSTEM_HARDENING_V1.md) as the normative adoption map for compiler/backend work. Apply the Reaper section only; the roadmap is not a feature-status declaration.

- Every compiler pass must declare preconditions, preserved invariants, typed failure behavior and a post-verifier that is actually executed.
- Preserve the Semantic Core and conformance corpus as normative. Validate IR, CFG/SSA, target lowering, allocation, ABI, relocation and object output against executable target-specific fixtures.
- Build integrity must cover canonical compilation inputs and outputs. Seed determinism must never change program semantics or verifier acceptance.
- Do not translate the supplied `auto_forge_core` pseudocode as production code while its transform execution, post-verification, full-state integrity and helper implementations remain incomplete.
- Keep native parity, self-hosting, runtime and target support claims gated by fresh end-to-end evidence.


## Every user message is a repository implementation task (mandatory)

Treat every incoming user message as actionable repository work, not as a chat-only exchange. Do not stop at acknowledgement, analysis, architecture commentary, a roadmap or a proposed patch in the conversation. Inspect the relevant repository state and make the smallest meaningful, reviewable implementation change in the authoritative repository during the same task.

- A request for a feature or behavior must change executable source and add or update regression tests.
- A request for a bug explanation or diagnosis must reproduce the issue where possible, add a failing regression test, fix the cause in source, and verify the fix.
- A request for an explanation, comparison, recommendation or status must be answered by implementing or improving the repository-side diagnostic, query, validation, reporting or test code needed to produce that answer; include the evidence in the response.
- A request about architecture must result in executable code that exercises or enforces the relevant contract, with tests. Architecture prose alone is not completion.
- Requests about documentation, configuration, CI or release automation must still include the supporting executable checker, test, script or workflow logic that makes the requested behavior real. Do not add meaningless source stubs or duplicate logic just to manufacture a code change.
- Select the correct repository and module from the user's request, repository ownership map, existing code and contracts. Do not default every task to this Reaper language repository or confuse the Reaper language with REAPER DAW.
- Prefer direct, focused commits/branches and preserve existing public APIs, ABI, formats, licenses, naming, safety boundaries and ownership. Do not overwrite unrelated work.
- Run relevant build, tests, static checks and integration verification. Report exact changed paths, commit/PR reference where available, commands, actual outcomes and any unverified boundary.
- If access, missing source, permissions, safety constraints or a genuine technical blocker prevents a code change, inspect as far as possible, produce the most useful executable artifact that can be grounded in available evidence, and state the exact blocker. Never pretend that a repository was changed.
- A chat response without a repository-side implementation is not a completed engineering task. Keep commentary brief; let the code and verification be the main deliverables.

## Portfolio alignment v1

This repository participates in the Ivan-VHS portfolio under the [Reaper Ecosystem Repository Integration v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md) and the [machine-readable repository registry](https://github.com/Ivan-VHS/Reaper/blob/main/.architecture/ecosystem-repository-registry.v1.json).

Apply the shared [Ivan-VHS Code Style v1.1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_CODE_STYLE.md) together with this repository's existing language, domain, ABI, security and documentation standards. Local rules may refine the baseline but must not weaken it.

- Treat its ten laws and all 100 controls (C001–C100) as normative repository rules.
- Each control must have a stack-native executable tool, validator, test, CI gate, runtime guard or equivalent verifiable mechanism, with owner and evidence. No empty controls, waivers or inapplicable status.
- Preserve existing repository-specific architecture, ownership, security, product and AutoForge rules. The doctrine supplements them; it does not authorize cross-repository ownership changes or generic rewrites.
- Do not use names, characters, factions, places, slogans, symbols, distinctive iconography or copied text from another fictional setting. Keep all terminology original and neutral.
- Do not claim implementation or production readiness from a policy, roadmap, mock, manifest, catalog or unrun check. Report exact evidence and remaining gaps.
- For every change, preserve contracts, use bounded resources, test failure paths, keep rollback possible and update the evidence ledger.


## VHS Language Society — task learning loop

The Reaper-coordinated Society of Living Languages adds shared memory to the existing VHS Language Fabric and Four-Language Federation. It does not merge grammars or change repository ownership. Reaper coordinates; Pytyliki, VENTU and OPLAG retain their declared domains.

For every substantial code task:
1. Route the task using the existing language profile, workstream map and federation registry. Keep exactly one primary owner and record only languages that the implementation, tests or build boundary actually uses.
2. After running the checks, write one reaper.task-result.v1 JSON result with the real outcome (passed, failed, partial or blocked), verified revision, stable check IDs/statuses and concise observations. Never report a check that was not run.
3. Record the result in the canonical .vhs/language-society/journal.v1.json using reaper-task-evolve record --manifest .vhs/tasks/<task-id>.json --result <result-file>. Documentation-only work may use a non-code observation manifest and remains exempt from the C anchor rule.
4. Run reaper-task-evolve verify and reaper-task-evolve summary; carry recurring failures and stable observations into the next task forecast. Record failed/blocked tasks too.
5. Never put credentials, tokens, private data, secrets or sensitive machine-specific paths in the result or journal. The journal is tracked project history.
6. A repeated failure creates an investigation suggestion. A stable history can justify a conformance RFC only. Do not automatically alter grammars, compiler behavior, adapter trust, maturity labels, branches or releases.
7. Core-language evolution still requires the existing C17 Evolution Gate, complete compatibility/security/rollback evidence and explicit maintainer approval. No journal entry substitutes for those gates.

The canonical schema is schemas/reaper.language-society-journal.v1.schema.json; task results use schemas/reaper.task-result.v1.schema.json. The CLI implementation is reaper/task_evolution.py, with C17 trend assessment in include/reaper/evolution.h and src/evolution.c.


## Reaper APEX — universal engineering evolution contract

The normative protocol is [docs/REAPER_APEX_UNIVERSAL_EVOLUTION_SYSTEM_V1.md](docs/REAPER_APEX_UNIVERSAL_EVOLUTION_SYSTEM_V1.md), with machine-readable policy at .architecture/reaper-apex.policy.v1.json.

For every engineering task in this repository or an integrating repository:

1. Inspect the canonical Reaper repository at a depth proportional to risk and scope, plus the destination repository's ownership map, instructions, source, tests, build graph and CI.
2. Choose exactly one primary workstream: Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering. Keep domain ownership and the existing VHS Language Work Router authoritative.
3. Identify a meaningful Reaper contribution before implementation: .rpr logic, semantic/compiler/IR/verifier/runtime/stdlib/backend/ABI capability, policy, adapter, tooling, build integration, conformance or tests. A technically justified no-op must cite the inspected contracts and explain why a source change would duplicate ownership or break compatibility.
4. Build missing enabling layers in the smallest complete vertical slice. Do not stop at parser acceptance, hide missing semantics behind a host shim, or claim backend/runtime/loader parity without evidence.
5. Preserve the host stack and domain owner. Reaper participation is universal; replacement of C/C++, Python, Rust, JavaScript, platform SDKs, kernel/driver implementations, DSP or product frameworks is not. Use explicit, versioned contracts at boundaries.
6. Add positive, negative, malformed, boundary, deterministic, differential, integration and target tests as applicable. Run the repository's real checks and report exact commands and outcomes.
7. Update contracts, docs, schemas, manifests, PR metadata and CI together. Use the existing task-evolution journal; do not create a competing memory system.
8. Record maturity precisely: specified, planned, scaffolded, partial, implemented, verified, qualified, deprecated or retired. Governance CI is not runtime/compiler/backend evidence.

The complete feature gate spans specification, lexing, parsing, resolution, typing, effects/capabilities, semantic model, canonical typed IR, verification, optimization, execution, native lowering, ABI/runtime calls, tooling, conformance and migration. Add or change only the layers required by the actual feature, but never bypass a missing layer and then label the feature Reaper-native.

The compounding-evolution objective is reusable capability, not unmeasured exponential claims. Prefer one shared semantic authority, one source of truth per artifact, verified interfaces, bounded resources, explicit authority, deterministic behavior and reviewable migration. Never weaken protected branches, required checks, human review, security policy or release gates to satisfy APEX.
