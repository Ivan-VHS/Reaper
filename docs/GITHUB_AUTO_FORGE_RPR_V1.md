# GitHub Auto-Forge for Reaper v1

**Schema:** reaper.github-auto-forge.v1  
**Primary source:** domains/github_auto_forge/*.rpr  
**Native gate:** include/reaper/github_auto_forge.h and src/github_auto_forge.c  
**Status:** Reaper-native planning and policy implemented; GitHub transport and transactional host adapter remain separate gates.

## Purpose

GitHub Auto-Forge models create/fix/propose workflows for repository files, workflows, tests, documentation, issues and pull requests. It uses Reaper as the canonical orchestration and policy language.

The Reaper modules are real source files within the implemented grammar profile. They use exported craft functions and positional list records; they do not introduce unsupported enum, struct, Result, Vec, match or implicit host APIs.

## Modules

| File | Responsibility |
|---|---|
| domains/github_auto_forge/target_router.rpr | Known target registry and host-operation contracts |
| domains/github_auto_forge/plan.rpr | Plan validation, check-state summary and next-action decision |
| domains/github_auto_forge/patch_guard.rpr | Normalized path-segment policy, patch-size limits and risk classification |
| domains/github_auto_forge/release_gate.rpr | Fail-closed evidence and manual-promotion eligibility |
| domains/github_auto_forge/github_auto_forge.rpr | Public composition module and immutable report shape |
| tests/github_auto_forge_conformance.rpr | Reaper-language positive and negative conformance |

## Plan wire shape

A plan is a 12-field list:

1. reaper.github-auto-forge.plan.v1
2. Repository slug (owner/name)
3. Base branch
4. Target: repository, workflow, codebase, tests, docs, issue, pull-request, or everything
5. Mode: observe, propose, create, fix, or create-and-fix
6. Goal
7. Maximum healing rounds (integer 1–5)
8. Dry-run flag
9. Auto-push intent
10. Open-PR intent
11. Human approval required (must be true)
12. Explicit permission to create a repository (defaults false)

Dry-run and auto-push cannot be enabled together. PR creation requires explicit auto-push intent. A repository-creation permission is only valid for the repository/everything target; the plan itself still performs no creation.

## Check-state semantics

Each check is [check_id, state, required]. States are:

- passed
- failed
- skipped
- not-available
- timed-out
- infrastructure-error
- unknown

An empty check set and a suite with no required checks are invalid. Required skipped/unavailable/timed-out/infrastructure-error/failed checks block progress. Unknown states always block. Optional skipped and unavailable checks remain separately counted and are never reported as passed. A healthy fix baseline produces no-op, not an unnecessary AI patch.

## Patch and release policy

Paths are supplied as normalized path-segment lists. Empty, dot, dot-dot, separator-bearing segments and .git metadata are rejected. .github, AGENTS.md, SECURITY.md and CODEOWNERS require review. Patch count and aggregate bytes are bounded.

The release gate requires verified base and final revisions, a valid zero-blocker check summary, completed/passing CI when required, successful patch guard, successful secret scan and rollback availability. Without trusted independent maintainer approval, the result is review-required. With approval, the result is eligible-for-manual-promotion; this is not an instruction or API to merge.

The C17 evaluator independently enforces the same fail-closed principles for native callers. It performs no GitHub, filesystem, shell, process or network operation.

## Critical host boundary

The Reaper language runtime currently does not grant ambient filesystem, process, shell, network or GitHub authority. This package therefore creates and validates plans; it does not pretend that a Reaper function can call git, gh, an LLM provider or GitHub REST.

Real source mutation must be provided by a reviewed host adapter using the existing native transactional contract:

- include/reaper/evolution_apply.h
- src/evolution_apply.c
- docs/REAPER_AUTONOMOUS_EVOLUTION.md

That contract requires a signed repository grant, pinned base revision, isolated workspace, path-scoped authorization, content hashes, allowlisted sandbox checks, conditional topic-branch creation, durable audit and rollback. The repository currently has no concrete Windows/POSIX Git workspace adapter or Reaper binding for that callback table. Apply is consequently blocked rather than simulated.

## Verification

Run from repository root:

    python -m reaper tests/github_auto_forge_conformance.rpr
    cmake -S . -B build -DREAPER_BUILD_TESTS=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

The Reaper fixture checks plan validity, dry-run/push conflicts, PR intent, unknown targets, green-baseline no-op, failed/skip/unavailable checks, path traversal, protected workflow paths and human approval. The native C17 test checks the same release-gate boundaries.
