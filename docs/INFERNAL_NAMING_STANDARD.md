# Architectural Naming Standard — Infernal Style

**Status:** required engineering standard  
**Version:** 1.0  
**Scope:** source identifiers, public interfaces, modules, file and directory names, configuration keys, schemas, tests, diagnostics, generated-name templates and cross-repository contracts.

## Purpose

Every name should communicate a precise domain concept, operation, result, state or invariant. The target is semantic density: remove vague placeholders, accidental ambiguity and redundant words without making code theatrical, verbose or unnatural.

**The domain contract outranks the aesthetic.** Infernal vocabulary is an optional naming register, not a requirement to decorate every symbol.

## 1. Naming hierarchy

Apply these priorities in order:

1. Preserve language idioms, established repository conventions and domain terminology.
2. Make the real responsibility, meaning, unit, state or invariant clear.
3. Preserve public compatibility and cross-repository contracts.
4. Prefer concise, pronounceable names over verbose explanations.
5. Use Infernal vocabulary only when it adds exact semantics.

A familiar short name may be correct when its meaning is unambiguous in the local scope. Do not expand conventional mathematical indices, loop indices or well-defined domain abbreviations merely to satisfy a style rule.

## 2. Naming rules by element

### Functions and operations

Use a specific verb and the domain object or result. Prefer verbs that distinguish the contract: `parse_expression`, `resolve_driver_candidate`, `verify_manifest_signature`, `admit_request`, `lower_expression_to_ir`.

Avoid generic placeholders such as `get_data`, `process_info`, `handle_event` or `do_stuff` when the actual operation can be named.

Do not choose a strong verb that promises more than the implementation does. `verify` must actually verify; `seal` must establish a defined finality or integrity property; `purge` must actually remove the specified residue; `adjudicate` must make a policy decision.

### Types, classes and structured values

Use nouns representing domain entities, boundaries or meaningful value objects. Names such as `ExecutionFrame`, `SignalVault`, `BusTopology` or `PactResult` are appropriate only when those names match the actual responsibilities.

Avoid catch-all types such as `DataObject`, `Helper`, `Utils` and `Manager` when a real domain concept can replace them. Do not remove a suffix when it distinguishes a genuine architectural role.

### Boolean fields and options

Make the logical meaning explicit and distinguish three kinds of boolean:

- **State fact:** `is_sealed`, `has_fault`, `is_read_only`.
- **Capability or policy:** `allow_fallback`, `require_signature`, `deny_untrusted_input`.
- **Command or requested behavior:** `force_purge`, `enable_replay`.

Do not make a command flag sound like an observed fact, or a capability sound like proof that an action has already occurred. Avoid ambiguous negation and double negatives.

### Constants and limits

Include a unit, dimension, semantic quantity or clearly named bound where applicable: `TIMEOUT_MS`, `READ_BUFFER_BYTES`, `MAX_QUEUE_DEPTH`, `PEAK_CEILING_DBTP`.

Do not append meaningless units to dimensionless values. Keep the quantity and its unit consistent with the actual representation.

### Modules, files and namespaces

Name the domain and responsibility. Avoid dumping unrelated concepts into `common`, `misc`, `helpers` or `utils`. Keep established directory layout and import paths stable unless the task includes a migration plan.

### Redundancy and abbreviations

Remove type prefixes such as `str_` or `int_` when the type system and context already make the type clear. Remove `Manager`, `Helper` or `Utils` only when the remaining name communicates the actual role better. Retain established domain abbreviations, protocol names and units where they improve precision.

## 3. Infernal vocabulary: semantic gate

Words such as `Seal`, `Pact`, `Forge`, `Vault`, `Adjudicate`, `Bind`, `Manifest` and `Purge` may be used when their ordinary technical meaning matches the operation.

Examples:

- `adjudicate_access`: make an explicit access-policy decision.
- `seal_artifact`: finalize an artifact under a defined integrity or immutability contract.
- `forge_artifact`: construct a new artifact from specified inputs.
- `purge_residue`: remove a precisely defined class of residual data.

Do not use these terms to imply cryptographic protection, immutability, authorization, deletion, safety or completion unless the implementation guarantees that property. Avoid ornamental naming and invented vocabulary that new contributors cannot infer.

## 4. Mandatory three-option review

For **every candidate that is actually considered for renaming**, present three alternatives before selecting the canonical name:

| Option | Meaning | Rule |
|---|---|---|
| **A — Minimalist** | Short and exact | Remove noise without losing domain meaning |
| **B — Infernal** | Contract- or authority-oriented | Use Infernal vocabulary only when it adds a true semantic guarantee or decision |
| **C — Domain** | Strict subject terminology | Use the established vocabulary of the relevant engineering or scientific domain |

The review record must include:

| Field | Required content |
|---|---|
| Existing name | Exact current identifier or path |
| A / B / C | Three concrete candidate names |
| Selected name | One canonical choice, or **retain existing** |
| Rationale | Meaning gained and ambiguity removed |
| Risk/invariant | Contract, failure mode or invariant made clearer |
| Compatibility | Callers, exports, serialized fields, schemas, files, tooling and dependent repositories affected |

Do not manufacture alternatives for every untouched identifier in a large repository. The three-option rule applies to each item in the reviewed naming batch. If the existing name is already the most accurate, record **retain existing** and explain why.

## 5. Compatibility and migration rules

Before changing a name, search all callers, imports, references, tests, documentation, examples, build files, scripts, generated-source definitions and dependent repositories.

Treat these as potentially stable contracts:

- public APIs, exported symbols, C/host ABI, FFI and plugin entry points;
- wire formats, IPC, database columns, serialized fields and configuration keys;
- CLI flags, environment variables, file extensions and manifest/schema properties;
- diagnostic codes, opcode identities, stable IDs and externally referenced paths.

A naming-only change must not silently change behavior, data shape, ordering, precision, ownership, timing, effects or failure behavior.

For a required breaking rename, provide an explicit versioned migration: compatibility alias or adapter where possible, deprecation period where appropriate, consumer updates, migration notes and regression tests. Update both ends of shared contracts. Do not change generated or vendored files without updating their source of truth.

## 6. Execution workflow

1. **Inventory:** identify the relevant symbols and paths, their ownership, call sites and domain.
2. **Classify:** mark each name as local, internal module-level, public, persisted, generated or cross-repository.
3. **Propose:** provide A/B/C alternatives and the semantic/compatibility analysis.
4. **Select:** choose one canonical name or retain the existing one. Record the decision.
5. **Migrate:** rename in a focused batch; update every reference and the source of generated artifacts.
6. **Verify:** run search-based stale-reference checks, format/lint, relevant unit and integration tests, ABI/schema/serialization checks and cross-repository contract checks as applicable.
7. **Review:** inspect the full diff and report exact commands, results and unverified surfaces.

Keep naming-only changes separate from behavioral changes when that makes review and regression diagnosis safer. Use a dedicated branch and focused PR. Never claim a repository-wide naming cleanup after inspecting only a sample.

## 7. Acceptance criteria

A naming change is accepted only when:

- the selected name is more precise than the existing name;
- its meaning matches actual behavior and domain semantics;
- A/B/C alternatives and the decision rationale are recorded;
- no public or persisted contract is broken silently;
- all known references and dependent repositories are considered;
- tests and static checks relevant to the change pass, or remaining gaps are disclosed;
- no unrelated reformatting, abstraction or behavioral change is bundled into the batch.

**Decision rule:** if the Infernal alternative is less precise than the minimalist or domain alternative, do not select it. If renaming adds no meaningful clarity, retain the existing name.

## Reaper-specific boundaries

- Follow canonical Reaper language conventions and existing idioms; names must explain semantic role without altering grammar or inventing reserved tokens.
- Preserve public module names, standard-library contracts, diagnostics, opcode/bytecode identities, IR semantics, source spans, SourceMap behavior and host ABI names unless versioned migration is explicitly designed.
- Compiler and runtime names should expose the semantic stage or invariant (for example, parse, resolve, validate, lower, emit, execute) rather than obscure implementation details.
- Preserve cross-repository Reaper↔Pytyliki contract names and update both sides when a shared contract changes.
