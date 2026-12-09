# C + GitHub Language Bridge v1

**Status:** normative implementation and task-routing extension  
**Authority:** [VHS Language Work Router v1](LANGUAGE_WORK_ROUTER_V1.md) and [VHS Language Fabric v1](LANGUAGE_FABRIC_V1.md)  
**Machine policy:** [`.vhs/c-github-language-routing.v1.json`](../.vhs/c-github-language-routing.v1.json)  
**Task-plan schema:** [`vhs.task-language-plan.v1.schema.json`](../schemas/vhs.task-language-plan.v1.schema.json)

## 1. Rule

Every programming task that adds or changes executable source code is implemented as:

1. **C implementation anchor** — a real, bounded C component that participates in the delivered behavior or its native integration boundary;
2. **one canonical primary language** — selected from the owning repository and workstream rules;
3. **only the necessary supporting languages** — selected for the concrete source files, tests, adapters and build integration in that task.

A code pull request must change at least one meaningful `.c` implementation file, include regression coverage for that behavior, and carry one task manifest under `.vhs/tasks/`. A declaration-only header, empty stub, unused shim, or copied duplicate does not satisfy the C requirement.

This rule does not turn every repository into a C-first product language and does not move product semantics into C. The owning language remains authoritative for its domain.

## 2. What remains canonical

- **Reaper** remains the control and general product language for language semantics, application policy, typed contracts and orchestration.
- **Pytyliki** remains the canonical language for bounded native mechanisms, hardware-facing services and target-specific operations.
- **DAK** remains the owner of the operating system, kernel, boot, drivers, services, shells, installation and recovery. DAK-owned `.rpr` files remain in DAK.
- **OPlague / OPL / OPLAG**, **VentuSample / VENTU**, and **Ynifed** retain their existing domain ownership and execution/maturity boundaries.
- Existing C++, Python, JavaScript/TypeScript, shell and other compatibility surfaces are preserved until a separately verified migration is approved.

C is an implementation anchor and cross-language boundary language. It is not a third general-purpose product-policy language, and it does not replace Pytyliki's canonical native-language role.

## 3. Select languages from repository evidence

For each task:

1. Read the target repository's `AGENTS.md`, `.vhs/language-profile.v1.json`, local workstream map and the central router.
2. Select exactly one primary workstream and the repository that owns the artifact.
3. Query the GitHub Languages API for the target repository:
   `GET https://api.github.com/repos/{owner}/{repository}/languages`.
4. Use the returned language names and byte counts as a current repository-stack inventory. Select additional languages only when the task actually changes or integrates source in those languages.
5. Include canonical ecosystem language IDs such as `reaper`, `pytyliki`, `opl`, `oplag`, `ventu` or `ventu-audio-script` even when GitHub Linguist does not report them.
6. Record the selected stack and a short rationale in the task manifest.

GitHub byte counts are not a ranking of importance, module ownership, security, maturity or compiler support. A language appearing in the API response does not prove that its parser, compiler, runtime, adapter or ABI is usable. Conversely, a custom ecosystem language can remain the correct primary language even when it is absent from GitHub's statistics.

## 3.1. Domain DSL and polyglot extension coverage

The source map recognizes Ynifed's bounded declarative **YNI** files (`.yni`) as the language ID `yni`. YNI is a domain-specific manifest language owned by Ynifed, not a fifth general-purpose language and not permission to execute manifests.

The gate tracks `.ml` / `.mli` as OCaml, `.erl` / `.hrl` as Erlang, and `.wat` / `.wast` as textual WebAssembly. These mappings identify changed source surfaces only; they do not claim that a corresponding compiler, runtime or adapter is installed or verified. C++ header variants `.hh` and `.hxx` are treated as C++20 source boundaries.

## 4. C implementation quality

The C anchor must be meaningful and testable. Acceptable examples include:

- a bounded native implementation that is part of the requested feature;
- a C library or executable that owns the task's real native boundary;
- a C backend/runtime/compiler component when the primary task is language engineering;
- a C implementation of the domain's real, separable low-level algorithm;
- a C integration adapter with explicit ABI, ownership, failure and resource contracts.

Do not add C solely to satisfy a counter. The component must have a clear owner, public contract where applicable, resource bounds, failure behavior and positive/negative/boundary regression tests. Preserve the C standard declared by the target repository and module.

For tasks whose domain language is Reaper, Pytyliki or another federated language, the C anchor must stay within the native/runtime/integration responsibility. It must not duplicate or silently replace the owning language's semantic layer.

## 5. Task manifest

Every code PR has exactly one changed manifest at `.vhs/tasks/<task-id>.json`:

```json
{
  "schema": "vhs.task-language-plan.v1",
  "task_id": "example-feature-v1",
  "repository": "Ivan-VHS/Reaper",
  "task_kind": "code",
  "primary_workstream": "language-engineering",
  "primary_language": "reaper",
  "selected_languages": ["c", "reaper"],
  "rationale": "Reaper owns the source semantics; C implements the bounded native compiler integration."
}
```

The `selected_languages` array contains `c` plus the canonical primary language and any other language used by changed source files. The repository identity must match the actual GitHub repository. Documentation-only, schema-only, configuration-only and static-data-only PRs do not need a C source file or a code-task manifest.

## 6. Automated gate

The C17 utility in `tools/vhs_language_gate/` validates the task manifest against:

- the GitHub Languages API response for the repository;
- the changed source paths in the current pull request;
- the primary workstream and selected language set.

The pull-request workflow compiles the validator and its C regression tests, fetches the current language inventory, and rejects code changes without a C implementation file, a matching language selection, or a task manifest. It also rejects a manifest marked `non-code` when executable source files changed.

The validator intentionally does not infer repository ownership from GitHub byte counts. Ownership remains defined by the central router and repository-specific instructions.

## 7. Non-code work

A task limited to documentation, schemas, build configuration, workflow configuration or static data is not a programming task and is exempt from the mandatory C implementation artifact. Do not create meaningless C files for these changes. Once executable source is added or modified, the code-task rule applies to the entire PR.

## 8. Verification boundary

A passing language gate proves only that the task declared a coherent language stack, included a changed C implementation file and matched the source extensions covered by the registry. It does not prove semantic correctness, ABI safety, runtime parity, hardware support or production readiness. Those remain the responsibility of the owning repository's tests and evidence gates.
