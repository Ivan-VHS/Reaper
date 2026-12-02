# AXIOM Computational Runtime v1

**Contract:** axiom.computational-runtime/v1  
**Implementation:** stdlib/axiom_reasoning.rpr  
**Language authority:** Reaper Semantic Core v1  
**Status:** Reaper-native bounded implementation; no general-purpose optimization solver or stochastic sampler is claimed.

## 1. Ownership and guarantees

This module is the Reaper-facing computation contract for the AXIOM profile. It uses existing .rpr syntax and deterministic, side-effect-free list functions. Kaskad owns mathematical definitions and evidence taxonomy; Reaper owns language-level record construction, validation, finite constraint evaluation, Pareto filtering and policy decisions; Pytyliki remains the owner for native numerical kernels once a versioned kernel contract exists.

The module never reads a clock, filesystem, network, process or device. Timestamps, source revisions, measured inputs, seeds and model versions must be supplied by the caller. This implementation does not modify Semantic Core v1.

## 2. Record layouts

### 2.1. Probabilistic value

A value is a ten-slot list:

| Slot | Meaning | Invariant |
|---:|---|---|
| 0 | schema | axiom.probabilistic-value.v1 |
| 1 | distribution family | normal, uniform, empirical, discrete, convolution, moment_only, degenerate or unknown |
| 2 | mean | Number or nothing |
| 3 | variance | Number or nothing; nonnegative |
| 4 | unit | non-empty Text |
| 5 | source ID | non-empty Text |
| 6 | source revision | non-empty Text |
| 7 | epistemic status | measured, estimated, assumed, simulated, derived or unknown |
| 8 | parent value IDs | List of source@revision strings |
| 9 | parameters | List of explicit family/operation parameters |

The validator checks record shape and declared invariants; it does not validate the source, calibration, physical dimensionality or correctness of a probability law. A family label is an explicit caller assertion. Moments alone never imply normality.

### 2.2. Sum propagation

axiom_add(left, right, covariance, dependence, source_id, source_revision) computes:

\[
\mu_{X+Y}=\mu_X+\mu_Y,
\qquad
\sigma^2_{X+Y}=\sigma_X^2+\sigma_Y^2+2\operatorname{Cov}(X,Y).
\]

Allowed dependence declarations:

- independent: covariance must be zero; if both inputs are normal, result family is normal, otherwise convolution;
- joint-normal: both inputs must be normal and the 2×2 covariance matrix must satisfy the nonnegative determinant bound;
- declared-covariance: only the first two output moments are claimed; result family is moment_only.

Independence is an explicit assumption and is not inferred from covariance = 0. Addition requires identical unit strings; no implicit unit conversion exists.

### 2.3. Affine scaling

axiom_scale(value, factor, output_unit, source_id, source_revision) applies:

\[
\mu_{aX}=a\mu_X,\qquad \sigma^2_{aX}=a^2\sigma_X^2.
\]

The output unit is explicit. A zero scale produces a degenerate family.

### 2.4. Interval evidence

An interval is an eight-slot list:

| Slot | Meaning |
|---:|---|
| 0 | axiom.interval-evidence.v1 |
| 1–2 | lower and upper bounds |
| 3 | level: in (0,1) for statistical intervals; 0 for deterministic bounds |
| 4 | confidence, credible, prediction, coverage, engineering-bound or deterministic-bound |
| 5 | non-empty method ID |
| 6–7 | source ID and source revision |

The module does not estimate quantiles or generate confidence/credible/prediction intervals. It can check membership and add only deterministic engineering bounds by Minkowski interval addition; the result is labelled deterministic-bound. Statistical interval coverage is never silently propagated.

## 3. Constraints and decision-space operations

### 3.1. Constraints

A constraint is [name, relation, numeric_threshold], where relation is lt, le, eq, ne, ge or gt. Values are [name, numeric_value] pairs. Unknown names, malformed constraints and missing values fail closed. Equality is the Reaper runtime's numeric equality; no hidden tolerance is applied.

### 3.2. Pareto front

Each candidate is [stable_id, objective_vector]. Directions are min or max for each objective. axiom_pareto_front returns non-dominated candidates in original source order. It rejects duplicate IDs, malformed vectors and direction mismatches. The function is a finite filter over the supplied list, not an optimizer and not a search over an unbounded feasible region.

### 3.3. What-If scenarios

A scenario stores [schema, id, frozen_values, varied_names, constraints, model_id, model_revision, status]. Its status is always prepared-not-solved. Preparing a scenario does not imply a solver exists, that a feasible point exists, or that an optimum was found.

## 4. Drift and precision policy

axiom_drift_check compares named observations with caller-declared bounds and returns within-bound or drift-candidate. A candidate is a screening signal, not proof of drift cause, statistical change or a faulty model.

axiom_precision_decision returns a deterministic tier decision. It moves rough → standard → critical when the declared error exceeds target or the decision is near a boundary. A critical-tier breach is blocked for review; the function does not launch more iterations or silently spend resources.

## 5. Public functions

| Function | Contract |
|---|---|
| axiom_value_valid | Validate ten-slot probability record |
| axiom_value | Construct value or return nothing |
| axiom_add | Covariance-aware sum moments |
| axiom_scale | Affine scale moments and provenance |
| axiom_interval_valid | Validate typed interval evidence |
| axiom_interval | Construct interval or return nothing |
| axiom_interval_contains | Check scalar membership |
| axiom_interval_add_bound | Exact addition of deterministic bounds only |
| axiom_constraints_satisfied | Evaluate a finite set of named scalar constraints |
| axiom_pareto_dominates | Strict Pareto dominance predicate |
| axiom_pareto_front | Stable finite non-dominated filter |
| axiom_drift_check | Compare observations with declared bounds |
| axiom_scenario_valid / axiom_scenario | Validate or prepare a What-If scenario |
| axiom_precision_decision | Return a tier/escalation decision |

## 6. Explicitly not implemented

- General distribution convolution, product distribution or arbitrary nonlinear propagation.
- Product moments without the higher-moment/dependence data required by the mathematical contract.
- Monte-Carlo generation, sampling, Bayesian inference or universal interval quantiles.
- Nonlinear constraint solving, global optimization, proof of Pareto completeness or solver optimality.
- Live sensor subscription, automatic cache invalidation or background recomputation.
- Graphical uncertainty bands, interactive conflict springs or a complete AXIOM IDE.
- Native AOT support for the list/import-based module.

These capabilities require additional typed IR/VM support or bounded Pytyliki kernels, a versioned numerical ABI, deterministic replay fixtures, resource budgets and independent evidence. This v1 module is an executable contract slice, not a complete engineering solver.
