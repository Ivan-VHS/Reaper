# tools — Reaper

> Developer utilities for validation, auditing, building, packaging, release preparation, and repository maintenance.

**Project:** Reaper language, compiler, runtime, and developer tooling.

## How this area is used

This is one of the five standard entry areas for **Reaper**: `docs/`, `src/`, `tests/`, `examples/`, and `tools/`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Use explicit arguments and actionable error messages.
- Destructive operations should default to safe behavior and provide a dry-run mode when practical.
- Do not embed credentials, tokens, or machine-specific paths.

## Navigation

- Start with the [repository overview](../README.md).
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.
\n## Portfolio style audit\n\nRun the profile and semantic-palette contract check from a repository checkout:\n\n```sh\npython tools/ivan_vhs_style_audit.py --repo-root .\n```\n\nRun the unit tests with the standard Reaper test suite:\n\n```sh\npython -m unittest tests.test_ivan_vhs_style_audit -v\n```\n