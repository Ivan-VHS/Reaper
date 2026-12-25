# AXIOM Computational Reasoning — Reaper Implementation Plan

> **For agentic workers:** execute the tasks in order; retain each task's testable boundary and verify the repository suite before completion.

**Goal:** Add a Reaper-native, bounded first implementation of probabilistic value records, uncertainty propagation, typed intervals, constraints, Pareto filtering, drift candidates and precision-budget decisions.

**Architecture:** Preserve Semantic Core v1 and its keyboard-accessible syntax. Implement domain behavior in an imported `.rpr` standard-library module using existing list contracts and deterministic pure functions; exercise it through the existing versioned conformance manifest and an end-user example. Do not add third-language runtime logic or claim solver, Monte-Carlo or GUI capabilities that are not present.

**Tech Stack:** Reaper `.rpr`, existing tree-walk/VM conformance harness, JSON conformance manifest, Markdown contracts.

**Spec:** `docs/AXIOM_COMPUTATIONAL_RUNTIME_V1.md`.

## Global Constraints

- Existing `reaper.semantic-core/v1` remains normative and unchanged.
- New product logic and canonical test fixture source are Reaper-authored `.rpr`.
- Preserve exact source order, deterministic behavior, explicit units, covariance assumptions and provenance.
- No implicit clock, file, network, process or hardware effects.
- Native C17 AOT support remains false for list/import-based examples until demonstrated.
- Tests do not establish mathematical truth or full backend parity.

## Review Focus

- Negative variance, invalid units and invalid covariance assumptions must be rejected.
- Zero covariance must not be silently described as independence.
- Distribution shape must not be inferred from moments alone.
- Statistical intervals must not be mixed with engineering bounds.
- Equal or duplicate objective points must not falsely dominate one another.

---

### Task 1: Pin observable behavior in conformance

**Files:**
- Modify: `conformance/manifest.v1.json`

**Interfaces:**
- Consumes: existing Semantic Core v1 and module import behavior.
- Produces: fixture `axiom-probabilistic-reasoning-v1`, whose source calls the public `axiom_*` contract.

- [x] Add the positive, negative and boundary assertions to the conformance source.
- [x] Add the fixture before implementation as the RED contract; the module was then added against that contract. CI must still provide the final GREEN evidence.

### Task 2: Implement value and interval contracts

**Files:**
- Create: `stdlib/axiom_reasoning.rpr`
- Test: the Task 1 fixture.

**Interfaces:**
- Consumes: Task 1's calls `axiom_value`, `axiom_value_valid`, `axiom_add`, `axiom_scale`, `axiom_interval`, `axiom_interval_contains`, `axiom_interval_add_bound`.
- Produces: validated ten-slot value/provenance records and nine-slot unit-bearing interval records.

- [x] Reject malformed records, invalid families, negative variance, mismatched units and undeclared dependence; require stable IDs and source/model/time provenance.
- [x] Implement covariance-aware sum moments; preserve normal shape only for explicitly independent normal inputs.
- [x] Implement affine scaling, independent product moments (with `moment_only` result shape), and deterministic-bound interval addition.

### Task 3: Implement decision-space functions

**Files:**
- Modify: `stdlib/axiom_reasoning.rpr`
- Test: the Task 1 fixture.

**Interfaces:**
- Consumes: Task 2 record contracts.
- Produces: `axiom_constraints_satisfied`, `axiom_pareto_front`, `axiom_drift_check`, `axiom_scenario_valid`, `axiom_precision_decision`.

- [x] Verify strict Pareto dominance with objective directions and stable source ordering.
- [x] Return drift candidates without claiming a statistical drift diagnosis.
- [x] Return explicit escalation/blocked decisions; do not silently refine or consume compute.

### Task 4: Document interfaces and evidence limits

**Files:**
- Create: `examples/axiom_reasoning.rpr`
- Create: `docs/AXIOM_COMPUTATIONAL_RUNTIME_V1.md`
- Modify: `docs/README.md`
- Modify: `docs/ARCHITECTURE.md`

- [x] Document slot layouts, invariants, units, provenance, assumptions and unsupported operations.
- [ ] Run the example in the existing Reaper workflow.

### Task 5: Verify

- [ ] Run `python -m unittest tests.test_conformance -v`.
- [ ] Run `python -m unittest discover -s tests -v`.
- [ ] Run `python -m reaper --check examples/axiom_reasoning.rpr` and execute the example.
- [ ] Inspect the full Git diff and verify that Semantic Core v1 and unrelated runtimes remain unchanged.
