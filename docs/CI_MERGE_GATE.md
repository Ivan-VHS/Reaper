# Main branch merge gate

Policy: do not merge into main until every required status context has completed successfully for the exact PR head SHA.

## Required checks

The existing disabled ruleset named Reaper Main Auto-Merge Ruleset (ID 27642842) defines these required contexts:

- Python 3.10
- Python 3.11
- Python 3.12
- Native C

It requests strict status-check freshness and squash-only merging. Keep these context names aligned with .github/workflows/ci.yml and .github/workflows/native-c.yml.

## Repository state observed on 24 December 2026

The active ruleset Reaper Hyper-Velocity Main (ID 28516760) applies to branches but contains only a deletion restriction.

The ruleset Reaper Main Auto-Merge Ruleset (ID 27642842), which carries the required pull-request and status-check rules, is disabled. Therefore the active repository rules do not currently enforce the required green-CI gate.

Enabling the existing ruleset or an equivalent configuration is a repository-administration action. This document records the intended policy; it does not itself enforce branch protection.

## Merge criteria

1. The PR targets main and is not a draft.
2. Python 3.10, Python 3.11, Python 3.12 and Native C are successful on the exact head SHA. Pending, skipped, cancelled, missing or failed checks are not success.
3. The branch is up to date with main when strict checks are required.
4. The merge method is squash.
5. A workflow startup failure or a workflow with no jobs is not reported as a successful test run.
