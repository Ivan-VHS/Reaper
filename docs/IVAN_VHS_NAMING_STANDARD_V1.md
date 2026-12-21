# Ivan-VHS Naming Standard v1

**Status:** normative portfolio standard  
**Owner:** Ivan-VHS  
**Applies to:** repositories, source identifiers, public interfaces, schemas, configuration, tests, diagnostics, documentation and generated artifacts.

## 1. Identity

- Write the portfolio wordmark exactly as **Ivan-VHS**.
- Preserve each repository's product identity. The parent brand is an endorsement and ownership marker, not a reason to rename a product.
- Use **Reaper** for the programming language and **DAK** for the operating-system project.
- Use established domain terminology for domain concepts. Never invent historical, scientific, cultural or standards-body authority for a project-authored name.
- Naming is part of an interface. A name must describe what the artifact actually does today, not its intended future capability.

## 2. Naming priorities

Apply these rules in order:

1. Correct domain meaning and factual scope.
2. Existing language idioms and repository conventions.
3. Stable public API, ABI, file-format and data compatibility.
4. Readability, searchability and concise responsibility.
5. Ivan-VHS portfolio styling, only where it clarifies ownership or a shared contract.

A clear existing name wins over a more branded alternative. Do not rename for decoration.

## 3. Canonical form by artifact

| Artifact | Preferred form | Example |
|---|---|---|
| Repository and product | Existing product name; Ivan-VHS as parent brand | Ivan-VHS/Reaper |
| Shared portfolio contract | VHS prefix plus an exact domain noun | VHS Module Call v1 |
| Versioned interchange artifact | lower-case, domain-first, versioned | hardware-profile.v1 |
| Directory | lower-case kebab-case, unless the repository already has a stable convention | design-system/ |
| File | lower-case kebab-case or the language's conventional extension | repository-architecture.v1.json |
| Types | idiomatic PascalCase or the language's established type form | CompileSession, SampleRateHz |
| Functions and variables | idiomatic language style; action + domain object | validate_manifest, render_receipt |
| Constants and bounds | semantic quantity with units where applicable | MAX_QUEUE_DEPTH, TIMEOUT_MS |
| Events | typed domain event, not an unstructured string | DriverPlanApproved |
| Diagnostics | stable project-owned code plus a precise description | existing repository diagnostic registry |

The examples are patterns, not instructions to rename existing public symbols.

## 4. Portfolio prefix policy

Reserve VHS / vhs_ for artifacts that genuinely cross repository boundaries: shared schemas, interchange records, ABI contracts, portfolio policy and generated bindings. Do not prefix every local module, class, function, test or screen with IvanVhs or Vhs.

Within a repository, keep its domain vocabulary: examples include FlowIR, Crate, DriverPlan, DecisionRecord, RIFT Record, Merge Gate, Kaskad claim identifiers and Kungen curriculum terms. Retain these names when their responsibility is accurate.

Avoid abstract or theatrical labels when a direct name is clearer. Prefer resource_pool to ontological_core, event_bus to nervous_system, and build_orchestrator to genesis_engine. A repository's established domain name may remain when it carries precise, documented meaning.

## 5. Naming review for a real rename

For each candidate actually considered for renaming, record three options:

- **A — Clear:** the shortest accurate technical name.
- **B — Ivan-VHS:** a portfolio-branded name, only when the component is genuinely shared.
- **C — Domain:** the established name from the product's engineering, scientific or cultural domain.

Record the existing name, A/B/C alternatives, selected name (or retain existing), rationale, semantic invariant, compatibility impact, affected callers and verification. Do not manufacture rename candidates for untouched identifiers.

## 6. Compatibility and migration

Before changing a name, search callers, imports, exported symbols, generated sources, docs, examples, workflows and dependent repositories. Treat the following as versioned contracts:

- public APIs, ABI, FFI and plugin entry points;
- serialized fields, schema properties, IPC and database columns;
- CLI flags, environment variables and package identifiers;
- file extensions, manifest keys, diagnostic codes and external links.

For a breaking change, add a versioned replacement, migration path and compatibility window. Never silently rename a persistent key or public symbol. Keep aliases only for a documented migration period, then remove them with explicit evidence.

## 7. Repository-specific guardrails

- Reaper owns general language semantics and compiler behavior.
- Pytyliki owns bounded native mechanisms and hardware characterization.
- OPlague owns its declared device and package inspection domain; preserve its operation and authorization limits.
- VentuSample owns audio and DSP semantics.
- DAK owns its kernel, boot and operating-system contracts.
- Kaskad owns mathematical definitions, claims and proof status.
- Ynifed owns decision records and its declared federation contracts.
- MEMENTO owns task, memo and alert lifecycle.
- SAM owns merge eligibility and auto-merge request policy; the hosting platform performs the merge.
- Kungen owns its authored curriculum, technical method and educational records.

These boundaries take precedence over naming symmetry. A shared word does not create shared ownership.

## 8. Review checklist

- Does the name describe behavior that exists?
- Is the domain owner clear?
- Does the name match local language conventions?
- Does it collide with an established public or serialized name?
- Does the Ivan-VHS prefix identify a real cross-repository contract?
- Are migrations, callers, tests and documentation covered?

**Decision rule:** choose the clearest domain-accurate name. Add portfolio branding only when the artifact is actually shared.