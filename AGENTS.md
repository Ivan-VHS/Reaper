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

## VHS Language Fabric v1

The authoritative ecosystem language contract is [VHS Language Fabric](https://github.com/Ivan-VHS/Reaper/blob/main/docs/LANGUAGE_FABRIC_V1.md); this repository's exact ownership and compatibility inventory is `.vhs/language-profile.v1.json`.

- Reaper is the canonical language for new general product logic, domain policy, applications, workflow orchestration and canonical tests.
- Pytyliki is the canonical language for bounded native mechanisms, target-specific operations, native host supervision and low-level execution services.
- Reaper owns language semantics, compiler policy, typed IR, application/domain logic and orchestration. Delegate bounded native mechanisms and target-specific host services to Pytyliki through explicit versioned contracts.
- Existing bootstrap and compatibility sources may remain only under the repository's declared migration boundary. Do not add new third-language product logic or retire existing implementations without parity evidence.
- Imported or newly registered foreign-language code is inspect-only until a versioned adapter, compatible runtime, source-map/diagnostic bridge, conformance suite, sandbox and explicit capability policy are verified.
- A language catalogue entry, syntax parser, installed compiler or successful metadata validation does not by itself establish executable support.
- Preserve public interfaces, ABI, file formats, numeric semantics, resource bounds, provenance and existing evidence. Any migration must be incremental and independently verifiable.

## Operating-system repository ownership

Reaper is the programming language and its toolchain repository. It is not the owner or implementation repository for DAK or any other operating system.

- The OS project owns its kernel, boot protocol, drivers, devices, system services, filesystem, networking, security policy, desktop/mobile shell, OS-specific examples, tests, target/service manifests and release/image tooling, regardless of whether those files use Reaper syntax.
- DAK is the canonical owner of DAK/DuckOS OS behavior and source. DAK-specific `.rpr` files belong in the DAK repository and are compiled, checked or executed using the DAK-pinned Reaper toolchain.
- Reaper may own reusable language/compiler mechanisms and generic target-lowering implementation. A DAK-specific ABI definition, service catalogue, boot contract or OS policy remains DAK-owned; Reaper consumes it only through an explicit versioned interface.
- Do not add DAK-specific kernel, service, desktop/mobile or OS policy source to this repository. Do not use a language source extension or compiler backend as a reason to move OS ownership into Reaper.
- A language/compiler feature required by an OS project belongs here only when it is a reusable capability of the language/toolchain. Keep the feature request, OS acceptance fixtures, native provider and OS documentation in the owning OS repository.

## NEXT-10 Development Forecast (mandatory)

For every non-trivial coding, architecture, debugging, migration, research-tooling or release task, follow [NEXT-10 Development Forecast](NEXT10_DEVELOPMENT_FORECAST.md). Before writing, forecast ten evidence-backed, project-specific next stages; execute only ready work; refresh the rolling horizon after discoveries and milestones. Track dependencies, acceptance gates, confidence, risks and Known/Inferred/Unknown. Never present predictions as completed work or fabricate verification. Preserve this repository's existing domain, language, architecture and safety rules.

## NEXT-10 is an execution loop, not a prediction-only plan

For every requested substantial task, immediately execute the first ready forecast stage, verify it, inspect the resulting repository state, regenerate the next ten stages, and execute the newly ready work. Repeat this cycle in the same task until the requested outcome is delivered or a genuine blocker / safety boundary / execution limit is reached. Do not stop after writing a forecast or after one stage merely because the horizon was refreshed. Implement predicted work, run checks, repair failures and reforecast from evidence. Report implementation and verification truthfully. Ordinary reversible repo edits are within the user's requested work; destructive, release, deployment, publishing, credential-sensitive or risky hardware actions still require appropriate approval.

## Quality, clarity and diagnostic integrity

Apply [Quality and Clarity Assurance](docs/QUALITY_AND_CLARITY_ASSURANCE.md) to every non-trivial code, architecture, contract, documentation and UI change. Reproduce defects, fix root causes, add regression evidence and verify all affected runtime/backend boundaries. Diagnostic wording must identify the source, failure category, cause and actionable next step. Treat the proposed clarity/signal/edge/resolution operation names as architecture candidates, not APIs to add without a real owner, contract and tests.
