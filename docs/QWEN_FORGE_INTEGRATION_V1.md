# QWEN FORGE integration v1

**Maintainer:** Ivan-VHS  
**Engineering standard:** [Ivan-VHS Engineering Standard](IVAN_VHS_ENGINEERING_STANDARD.md)

## Status and ownership

QWEN FORGE is a standalone, local-first repository engineering utility that connects Qwen, Gemini and GitHub Copilot to controlled repository workflows. It is not part of the Reaper language, compiler, VM, reference runtime, LSP or DAP.

This PR adds the Reaper-specific advisory profile, its JSON Schema, profile-validation workflow and integration boundary documentation. **The Python source package itself is not vendored in this PR.** The runnable 0.1.0 source archive is distributed separately; tracking the full source tree under `tools/qwen-forge/` requires its own focused source-import PR and a fresh review of dependencies and tests.

## Provider and execution model

- Qwen: Chat Completions-compatible QwenCloud endpoint.
- Gemini: Google Interactions API.
- GitHub Copilot: official Copilot SDK/runtime.

Providers produce a typed JSON change plan. The local QWEN FORGE core validates paths and SHA-256 preconditions, applies approved operations only inside an isolated Git worktree, and keeps publishing as a separate explicit operation.

## Repository integration contract

The root `qwen-forge.project.json` conforms to `schemas/qwen-forge.project.v1.schema.json`. It records project identity, authoritative source locations, suggested validation commands and scope boundaries.

The profile is advisory model context, **not an authorization mechanism**. It does not replace local path/hash checks, GitHub permissions, branch rules, required checks or human review. Commands in the profile are descriptive recommendations and must never be executed automatically.

## Operating rules

1. Plan-only is the default.
2. Never send credentials, secret files, private keys or local environment files to a model provider.
3. Send selected source context only when repository data policy permits that provider transfer.
4. Apply changes only in a new isolated worktree after path and hash precondition validation.
5. Use one reviewable PR per repository. Cross-repository changes must be ordered by contract dependencies and linked in PR descriptions.
6. Never push directly to `main`, `master`, `production`, `release` or `develop`; never bypass branch rules.
7. Do not enable auto-merge unless the target branch has active protection, required CI checks and required review gates.
8. Never execute arbitrary shell commands returned by a model.

## Cross-repository boundary

DAK may use QWEN FORGE only as an external user-space repository-development tool. Pytyliki, OPlague and VentuSample remain independently versioned products with their own implementation language, build/tests and safety boundaries.

Kaskad is excluded: its repository contract defines a mathematics-first research corpus and explicitly excludes general-purpose software-product scope.

## Current maturity

This PR installs repository metadata and a validator workflow. It does not provision provider credentials, Copilot authentication or remote branch protections; it does not import the standalone Python package into this repository; and it does not activate auto-merge. Those are separate operational and source-integration steps.
