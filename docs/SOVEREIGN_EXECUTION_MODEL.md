# Sovereign execution model

**Canonical policy:** Reaper sovereign roadmap engine v1  
**Machine contract:** evolution/sovereign_execution_host_contract.v1.json  
**Current state:** local Reaper evolution agent available; signed remote multi-repository host adapter not yet implemented.

## Local operator sequence

From a trusted Reaper checkout:

1. Install the compatibility host and Reaper package: `python -m pip install -e .`
2. Validate the canonical task registry: `python -m reaper scripts/validate_sovereign_roadmap.rpr`
3. Run planner regressions: `python -m reaper tests/test_sovereign_roadmap_engine.rpr`
4. Inspect local Reaper tasks without changing files: `reaper-evolve-agent . --cycles 1`
5. A local proposal may be applied only on a clean non-main topic branch after an explicit operator choice: `reaper-evolve-agent . --apply --cycles 1`

The existing agent pins whole-file changes to SHA-256, limits paths and patch sizes, reruns registered checks, and performs compensating rollback on failed verification. It does not commit, push, approve or merge.

## Portfolio execution boundary

The sovereign planner validates all repository tasks, computes a stable dependency order and accepts only signed, fresh receipts pinned to the tested commit. A host adapter must supply repository checkout, scoped writes, registered checks, artifact storage, Git commit and GitHub PR capabilities. It must deny protected-branch writes, require a clean topic branch, verify path containment, limit runtime/output/patch sizes, and record rollback references.

Remote execution is intentionally blocked until the signed host adapter is implemented and tested. The JSON contract defines the exact boundary; a contract is not evidence that the adapter exists. Do not enable remote writes merely by setting a mode flag.
