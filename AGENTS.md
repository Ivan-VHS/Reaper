# Repository-wide coding agreement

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

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.

## VHS three-workstream routing (mandatory)

Use the [VHS Language Work Router v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_WORK_ROUTER_V1.md) and its [machine-readable registry](https://github.com/Ivan-VHS/Reaper/blob/main/.vhs/language-work-router.v1.json) as the authoritative task selector across Pytyliki, OPlague, VentuSample, Reaper and Ynifed.
Read this repository's local `.vhs/workstream-map.v1.json` and validate it with the mirrored `.vhs/workstream-map.v1.schema.json`; local scope refines the central route but never overrides canonical language ownership.

- Classify every non-trivial task into exactly one primary stream: Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering. Add secondary streams only for concrete cross-repository interfaces.
- Reaper remains coordinator and owner of Reaper language semantics, general application policy and orchestration. For a broad “улучшить железо” request, route the primary native implementation to Pytyliki.
- Route OPL/OPLAG language and read-only device evidence to OPlague; offline audio language/DSP/rendering to VentuSample; decision snapshots and durable rationale to Ynifed.
- Ynifed is not a fifth executable language. Its host-side Python adapter remains a documented compatibility boundary; Reaper owns the source-level domain/workflow contracts.
- Do not merge grammars, move domain-owned source merely to centralize it, or promote a contract/parser/fake backend to an executable or hardware-support claim without repository-specific evidence.
- Use the registry's path anchors for discovery only. Preserve single-owner-per-module, ABI, source maps, effects, resource bounds and migration gates.

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- Reaper owns language semantics, compiler policy, typed IR, application/domain logic and orchestration. Delegate bounded native mechanisms and target-specific host services to Pytyliki through explicit versioned contracts.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## C + GitHub language task policy

For every task that adds or changes executable source, deliver a meaningful C implementation anchor in a changed `.c` file with regression coverage, while keeping the primary source language aligned with the canonical artifact owner and workstream. Preserve this repository's declared C17 standard.

Select the primary language from this repository's language profile and the VHS Language Work Router. Reaper remains canonical for language semantics, product policy and orchestration; Pytyliki remains canonical for bounded native mechanisms; specialist domains retain their source ownership. Add supporting languages only when the concrete implementation, tests, adapter or build boundary requires them.

Consult the target repository's `AGENTS.md`, language profile and local workstream map, then use GitHub's `/repos/{owner}/{repo}/languages` endpoint as a current Linguist inventory. Byte counts do not override ownership or prove executable support. Each code PR carries one `.vhs/tasks/<task-id>.json` manifest validated by the task-plan schema. Documentation, schema, configuration and static-data-only work is exempt: never add decorative C stubs or duplicate logic just to satisfy the rule.

## NEXT-10 Development Forecast (mandatory)

For every non-trivial coding, architecture, debugging, migration, research-tooling or release task, follow [NEXT-10 Development Forecast](NEXT10_DEVELOPMENT_FORECAST.md). Before writing, forecast ten evidence-backed, project-specific next stages; execute only ready work; refresh the rolling horizon after discoveries and milestones. Track dependencies, acceptance gates, confidence, risks and Known/Inferred/Unknown. Never present predictions as completed work or fabricate verification. Preserve this repository's existing domain, language, architecture and safety rules.

## NEXT-10 is an execution loop, not a prediction-only plan

For every requested substantial task, immediately execute the first ready forecast stage, verify it, inspect the resulting repository state, regenerate the next ten stages, and execute the newly ready work. Repeat this cycle in the same task until the requested outcome is delivered or a genuine blocker / safety boundary / execution limit is reached. Do not stop after writing a forecast or after one stage merely because the horizon was refreshed. Implement predicted work, run checks, repair failures and reforecast from evidence. Report implementation and verification truthfully. Ordinary reversible repo edits are within the user's requested work; destructive, release, deployment, publishing, credential-sensitive or risky hardware actions still require appropriate approval.

## Quality, clarity and diagnostic integrity

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to every non-trivial code, architecture, contract, documentation and UI change. Reproduce defects, fix root causes, add regression evidence and verify all affected runtime/backend boundaries. Diagnostic wording must identify the source, failure category, cause and actionable next step. Treat the proposed clarity/signal/edge/resolution operation names as architecture candidates, not APIs to add without a real owner, contract and tests.

## AutoForge compiler and runtime hardening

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


## Continuity Doctrine — mandatory

Before changing code, data, documentation, automation, CI or release behavior, read [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md).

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
