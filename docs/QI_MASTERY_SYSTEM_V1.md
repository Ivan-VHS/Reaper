# QI Mastery v1 — evidence-gated Reaper fluency

**Module:** frameworks/qi_mastery.rpr  
**Contract:** reaper.qi-mastery  
**Version:** 1.0.0  
**Source:** Reaper (.rpr)  
**Execution status:** reference-runtime module

## Purpose

QI Mastery converts the idea of a unified "inner force" into a measurable model of demonstrated Reaper programming mastery. Its domain is software engineering: composing transformations, preserving semantics, stating invariants, verifying outcomes, recovering from faults and using resources responsibly.

The words force, reserve, recovery and tier refer only to a software work-budget and competence model. They do not represent physical strength or combat ability. This module calculates scores and admission decisions; it does not execute privileged operations.

The model rewards tested quality, not line count.

## Seven mastery domains

Every domain score is in the range 0–100.

| Index | Domain | Meaning |
|---:|---|---|
| 0 | syntax | Accurate use of supported Reaper syntax |
| 1 | flow | Ordered transformations and composition with :: |
| 2 | semantics | Meaning, value behavior and program correctness |
| 3 | contracts | Preconditions, postconditions and invariants |
| 4 | verification | Tests, conformance cases and checked outcomes |
| 5 | recovery | Diagnosis, repair and regression prevention |
| 6 | stewardship | Bounded resources and explicit effects |

The raw score uses fixed weights:

    raw = 0.10*syntax + 0.15*flow + 0.20*semantics
        + 0.15*contracts + 0.20*verification
        + 0.10*recovery + 0.10*stewardship

Weights total 1.0.

## Evidence-gated score

The profile shape is:

    [domain_scores, [verified_artifacts, checks_passed, checks_failed, reviews]]

The evidence confidence is:

    coverage = min(verified_artifacts / 10, 1)
    test_ratio = checks_passed / (checks_passed + checks_failed)
    review_ratio = reviews / verified_artifacts
    confidence = coverage * (70*test_ratio + 30*review_ratio)
    effective_force = raw * confidence / 100

When a denominator is zero, its ratio is zero. The review count may not exceed the number of verified artifacts. Coverage is capped at ten artifacts.

This is an evidence-shaped input contract, not an attestation service: the module validates ranges but does not itself run tests, inspect Git history, authenticate reviewers or verify signatures. Those values must come from a trusted host.

## Tiers

| Effective score | Tier |
|---:|---|
| 0–19.999… | seed |
| 20–39.999… | syntax |
| 40–59.999… | craft |
| 60–79.999… | architect |
| 80–94.999… | master |
| 95–100 | sage |

Tiers are internal labels, not external qualifications.

## Reserve, cost and recovery

Reserve is a separate budget in the range 0–100. Every operation has a base cost multiplied by complexity (1–5):

| Action | Base cost |
|---|---:|
| inspect | 1 |
| compose | 2 |
| verify | 3 |
| refactor | 4 |
| synthesize | 5 |

A failed deduction leaves the reserve unchanged. Verified practice may restore two units per submitted verification unit, from one to ten units per call. The reserve is capped at 100. The host is responsible for ensuring that submitted units correspond to genuine completed practice.

## Mastery thresholds

| Action | Minimum effective mastery |
|---|---:|
| inspect | 0 |
| compose | 10 |
| verify | 25 |
| refactor | 40 |
| synthesize | 60 |

The gate computes a decision and remaining budget. It does not invoke an operating-system action, service or cloud provider.

## API

Import the module:

    import "../frameworks/qi_mastery.rpr" as qi

Exports:

- qi_profile_valid(profile)
- qi_balance_valid(balance)
- qi_derive_force(profile)
- qi_action_cost(action, complexity)
- qi_deduct_force(balance, action, complexity)
- qi_restore_force(balance, verified_units)
- qi_capability_gate(profile, action, complexity, balance)
- qi_domain_names()
- qi_profile_summary(profile)

Return shapes:

- derive: [ok, raw, confidence, effective, tier, status]
- action cost: [ok, cost, status]
- deduction: [ok, remaining, cost, status]
- recovery: [ok, remaining, credited, status]
- gate: [allowed, required, effective, cost, remaining, reason]

## Run

    python -m reaper --check frameworks/qi_mastery.rpr
    python -m reaper --check tests/qi_mastery_smoke.rpr
    python -m reaper tests/qi_mastery_smoke.rpr

Expected marker:

    REAPER_QI_MASTERY_V1:PASS
