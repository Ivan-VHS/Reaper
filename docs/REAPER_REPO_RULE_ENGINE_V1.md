# Reaper Repository Rule Engine v1

**Source:** `tools/repo_rule_engine/*.rpr`  
**Contract:** `reaper.repo-rule-engine/v1`  
**Execution:** Reaper reference runtime / VM for the supported source slice  
**Mode:** deterministic planning by default; privileged effects remain host-owned.

## Purpose

This is the Reaper-language replacement for the deterministic rule, condition, template and change-planning core of the uploaded `rpr.py`. The executable logic is Reaper source. The module does not hide filesystem, process, Git or network authority inside a language function.

The input rule-set is a versioned JSON snapshot containing five top-level arrays:

```json
[
  [ /* files */ ],
  [ /* rules */ ],
  [ /* templates */ ],
  [ /* repository context */ ],
  [ /* settings */ ]
]
```

A file record is:

`[path, decoded_text, is_binary, is_symlink, byte_size, git_mode]`

The adapter supplies `byte_size` for repository byte budgets. The `size-at-most` condition measures the decoded text length exposed by the virtual view, not UTF-8 byte length. The host adapter must also reject writes through symlinked parent directories and must never expose or modify the `.git` metadata tree.

A rule record is:

`[name, priority, enabled, condition_groups, actions, message]`

A condition is:

`[operation, argument_1, argument_2]`

A condition group is:

`["all" | "any", [conditions...]]`

An action is:

`[kind, path, argument_1, argument_2]`

Repository context is:

`[owner, repo, default_branch, branch, description, is_fork, is_archived, stale_branch_count]`

Settings are:

`[max_files, max_file_bytes, max_total_bytes, max_changes, skip_forks, skip_archived, allow_delete, allow_settings, mode, branch, pr_title]`

The separate repository branch is used for template expansion; it is deliberately not conflated with the default branch. Binary and symlink records stay in the input snapshot for accounting and path filtering, but edit actions targeting them are rejected. Resource limits must be positive numeric values and policy switches must be booleans.

Supported modes are `plan-only`, `local` and `pull-request`. The last two produce explicit host request envelopes; they do not perform privileged effects themselves.

## Twenty supporting modifications

1. **Versioned input contract** — malformed or incompatible input is rejected before planning.
2. **Strict record arity** — file, rule, context and settings records are checked for their expected shape.
3. **Stable rule priority** — rules execute in ascending priority; ties retain source order.
4. **Rule enable switch** — disabled rules are skipped without side effects.
5. **AND condition groups** — every condition in an `all` group must pass.
6. **OR condition groups** — at least one condition in an `any` group must pass.
7. **Repository identity filters** — owner and repository name conditions.
8. **Branch policy filters** — default-branch and stale-branch-count conditions.
9. **Repository trust filters** — fork and archived-repository exclusion.
10. **Path scope filters** — exact existence, prefix, suffix and extension checks.
11. **Traversal protection** — absolute paths, drive-qualified paths, backslashes and dot segments are rejected.
12. **Binary and symlink refusal** — non-text, binary and symlink targets are not edited.
13. **Finite input budgets** — maximum file count, per-file bytes and total repository bytes.
14. **Template context** — owner, repository, branch, default branch, description and rule placeholders.
15. **Unknown placeholder rejection** — unresolved `@@...@@` tokens stop template application.
16. **Virtual workspace** — later rules read the staged result of earlier rules.
17. **Core file actions** — create, append, ensure-line, literal replace, delete and final-newline.
18. **Text hygiene actions** — exact line removal and CRLF/CR-to-LF normalization.
19. **Mutation safeguards** — delete needs explicit approval; repository policy files and workflow files are protected; settings changes require a separate allow flag.
20. **Auditable plans** — no-op edits are not staged, changes retain rule/action provenance, issue titles are deduplicated, limits are enforced and the result is a deterministic versioned plan.

Additional safeguards include base-SHA requirements for a GitHub request, a reserved `rpr/` branch prefix, PR-only remote delivery and an explicit `force_push=false` contract.

## Condition operations

- `exists(path)`, `missing(path)`
- `contains(path, literal)`, `content-equals(path, literal)`
- `size-at-most(path, max_text_characters)`
- `path-safe(path)`
- `repo-is(name)`, `owner-is(name)`
- `default-branch(name)`, `stale-branches(minimum)`
- `is-fork`, `is-archived`
- `path-prefix(prefix)`, `path-suffix(suffix)`, `extension-is(suffix)`
- `change-exists(path)`

## Actions

- `create(path, template_name)`
- `append(path, template_name)`
- `ensure-line(path, line)`
- `replace(path, literal_search, literal_replacement)`
- `final-newline(path)`
- `normalize-newlines(path)`
- `remove-line(path, exact_line)`
- `delete(path)`
- `report(message)`
- `issue(title, body)`
- `setting(key, value)`

Regular-expression matching from the old Python tool is intentionally not presented as implemented. The current Reaper source API exposes literal string operations, not the old Python `re` engine. Regex rules need a separately versioned, explicitly capability-gated host adapter and their own fixtures.

## Native C17 host preflight

The C17 implementation in include/reaper/repo_rule_host_contract.h and src/repo_rule_host_contract.c validates the typed GitHub request envelope before a privileged host adapter can perform remote work. It checks repository identity, a full base SHA-1, branch policy, title/control bytes, hard resource ceilings, duplicate paths, path traversal, .git exclusion, binary/symlink targets, symlinked parent paths, protected deletions and content limits. Its tests live in tests/test_repo_rule_host_contract.c.

This C layer is an integration-boundary validator, not a second rules engine. Canonical rule, condition, template and plan semantics remain Reaper-owned. The validator performs no I/O, network request, Git operation or mutation; a host adapter must still enforce capabilities and compare the base SHA immediately before publication.

## Host boundary

The engine can prepare two envelopes:

- `reaper.repo-rule.local-transaction.v1` — staged changes, expected generation and an atomic stage/validate/commit-or-rollback request.
- `reaper.repo-rule.github-pr.v1` — repository, base SHA, base branch, reserved feature branch, PR title/body, changes, snapshot/resource budgets and `force_push=false`.

These are contracts for a trusted host adapter. The current Reaper source runtime has bounded JSON/file helpers but no built-in GitHub HTTP client or Git object transport. Therefore this module does **not** claim to download repositories, call GitHub REST, create branches, commit blobs or open PRs itself. Those operations must be implemented by an explicit host integration that receives the request envelope and checks caller-issued capabilities, expected branch SHA, quotas and repository permissions.

Remote changes must be delivered through a feature branch and Pull Request. Never write directly to the default branch. A host adapter must reject stale base SHAs, branch collisions, missing write permission and unsupported operations; it must not force-push.

## Migration from the uploaded Python implementation

- The rule engine and planner now live in Reaper source files.
- Rule files are represented as versioned JSON arrays instead of the Python script's custom line-oriented mini-language. This avoids confusing that old rules DSL with Reaper's own `.rpr` program syntax.
- `replace` is literal text replacement, not Python regular expressions.
- Repository enumeration, archive download/extraction, GitHub REST calls, local atomic file replacement, issue creation and PR transport remain host-adapter responsibilities.
- The original safety defaults are retained: dry-run planning, no direct default-branch writes, no force push, explicit delete/settings permissions, fork/archive filters and bounded inputs.

## Run and verify

From the repository root:

```sh
python -m reaper --check tools/repo_rule_engine/domain.rpr
python -m reaper --check tools/repo_rule_engine/main.rpr
python -m reaper --check tools/repo_rule_engine/checks.rpr
python -m reaper tools/repo_rule_engine/checks.rpr
python -m reaper --engine vm tools/repo_rule_engine/checks.rpr
cmake -S . -B build/repo-rule-host -DREAPER_BUILD_TESTS=ON
cmake --build build/repo-rule-host --target reaper-repo-rule-host-contract-tests
ctest --test-dir build/repo-rule-host --output-on-failure -R native-repo-rule-host-contract
```

Expected marker:

`REAPER_REPO_RULE_ENGINE_V1:PASS`

The reference language runtime is currently Python-backed, while the program logic in this module is Reaper. This does not claim native C17 compiler parity for every function.
