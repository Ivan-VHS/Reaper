# OmniRepo: Mandatory Portfolio Execution

OmniRepo is the Reaper-owned task planning contract for the complete Ivan-VHS repository portfolio.

## Fixed invariants

- The live roster contains 13 repositories.
- Every incoming engineering task produces exactly 13 repository-specific work packages.
- Every repository must produce a substantive local artifact, a versioned integration contract, verification, an evidence record, and documentation.
- The outcomes not applicable, skip, and out of scope are forbidden.
- Each repository keeps ownership of its native implementation and runtime.
- Reaper plans; SAM performs GitHub issue dispatch; local repository CI validates the package and completion receipt.
- Auto-merge eligibility is independent of task participation.

## Validate and generate

    python tools/omni_repo.py validate

    python tools/omni_repo.py plan \
      --title "Shared task title" \
      --summary "Describe the requested outcome" \
      --acceptance "Define a measurable acceptance condition" \
      --output omni_repo_task_plan.json

A successful plan contains one package for every roster entry and fails closed when a repository or its task adapter is missing.

## Dispatch

The manual workflow is .github/workflows/omni-repo-dispatch.yml. It requires the Actions secret OMNI_REPO_GH_TOKEN. The token needs read access to the SAM checkout and Issues read/write access across all 13 repositories.

The workflow creates a complete task plan first, then calls the SAM dispatcher. The dispatcher searches for an existing task issue before creating one, so repeating the same task ID is idempotent.

## Local execution and completion

Each repository contains:

- .omni-repo/manifest.json — the repository's permanent task translation and owned capabilities.
- .omni-repo/validate.py — a dependency-free validator for task packages and completion evidence.
- .github/workflows/omni-repo-portfolio.yml — local issue and pull-request gate.

The issue carries the machine-readable package. The implementation PR copies the exact task marker into its description. The repository then adds .omni-repo/evidence/<task-id>.json with changed artifact paths, passed verification, and evidence links.

A repository may be deferred from auto-merge until its CI/protection checks qualify it. It may not be deferred from receiving or implementing tasks.
