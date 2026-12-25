# Probabilistic computation semantics v1

**Contract:** reaper.uncertainty/v1  
**Status:** interval arithmetic is implemented in Reaper source; probability-distribution execution, Monte Carlo, global sensitivity and Pareto solving are specified but not implemented by this change.  
**Ownership:** Reaper owns typed orchestration and report semantics. Pytyliki owns future bounded native numeric kernels.

## 1. Purpose and semantic boundary

This contract applies uncertainty and decision-space principles to Reaper. It does not replace scalar semantics, silently coerce ordinary numbers into random variables, or make a probability distribution the universal primitive value.

The executable slice is bounded interval arithmetic in stdlib/uncertainty.rpr. Its record is a four-element list: [schema tag, lower bound, upper bound, unit label]. It is not yet a compiler primitive or dedicated IR opcode. It does not perform unit conversion or certify outward floating-point rounding.

## 2. Core objects

| Object | Meaning | v1 status |
|---|---|---|
| Exact scalar | Existing Reaper integer or finite float | Existing core value |
| Bounded interval | Closed enclosure [lower, upper] and unit label | Executable library |
| Probability distribution | Named law, parameters, support, assumptions and dependence | Contract-only |
| Measured value | Quantity, unit, dimension and source | Contract-only |
| Propagated result | Enclosure or induced probability law | Interval arithmetic only |
| Evidence envelope | Result, method, precision and provenance | Schema/registry only |

A bounded interval is closed: a value belongs to [a,b] iff a <= value <= b. Width is b-a; midpoint is (a+b)/2. The midpoint is not automatically an expected value. The module rejects reversed endpoints and empty unit labels. Add, subtract and intersection require identical unit labels. Multiplication and division preserve a composite unit string without dimensional simplification.

## 3. Executable interval API

All operations return an explicit result tuple: ["OK", value] or ["ERR", code].

| Function | Meaning | Stable errors |
|---|---|---|
| interval(lower, upper, unit) | Construct interval | RPR-UNC-001 reversed bounds; RPR-UNC-006 empty unit |
| interval_valid(value) | Check tag, shape and ordered bounds | false for invalid shape or bounds |
| interval_add(left, right) | [a,b]+[c,d]=[a+c,b+d] | RPR-UNC-002 malformed; RPR-UNC-003 unit mismatch |
| interval_subtract(left, right) | [a,b]-[c,d]=[a-d,b-c] | RPR-UNC-002; RPR-UNC-003 |
| interval_scale(value, factor) | Multiply by scalar and reverse endpoints for negative factor | RPR-UNC-002 |
| interval_multiply(left, right) | Enclose min/max of four endpoint products | RPR-UNC-002 |
| interval_divide(left, right) | Multiply by reciprocal if divisor excludes zero | RPR-UNC-002; RPR-UNC-004 divisor contains zero |
| interval_intersection(left, right) | Closed intersection | RPR-UNC-002; RPR-UNC-003; RPR-UNC-005 disjoint |
| interval_width(value) | upper-lower | RPR-UNC-002 |
| interval_midpoint(value) | Arithmetic midpoint | RPR-UNC-002 |
| interval_contains(value, candidate) | Inclusive membership | RPR-UNC-002 |

Addition and subtraction use classical interval bounds. Multiplication computes the min/max of all four endpoint products. Division rejects any divisor containing zero and otherwise multiplies by the reciprocal enclosure. All operations rely on the caller to pass finite Reaper numbers and structurally valid list values; the current implementation is not a general-purpose hostile-input decoder.

## 4. Probability and dependence semantics

A distribution record identifies its family, parameters, optional support, assumptions and dependence. A parameter map alone cannot infer units, source quality or dependence.

For Z=g(X,Y), the result law is induced by the joint law of X and Y. Independent convolution is legal only when independence is explicit or a verified property of the model. Correlation alone does not determine a joint distribution. Unknown dependence remains unknown.

The vocabulary is normative: guaranteed bound, confidence interval, Bayesian credible interval, prediction interval and tolerance interval are different statements. An ordinary interval must not be labelled confidence interval without a justified statistical procedure and assumptions.

No distribution constructor, convolution, sampler, quantile engine, Monte Carlo runner or posterior updater is exported in this change.

## 5. Sensitivity, constraints and Pareto analysis

Local sensitivity is described by derivatives at a named operating point. Covariance propagation using a Jacobian is first-order approximation. Global variance-based sensitivity requires declared input distributions and dependence assumptions.

A decision model separates feasibility from uncertainty and declares hard constraints, risk thresholds, units, objective directions and whether the decision is nominal, robust or probabilistic. The Pareto set contains non-dominated feasible solutions; it does not select a unique winner or certify safety.

Constraint solvers, scenario sweeps, global sensitivity indices and Pareto construction remain contract-only.

## 6. Precision budget and numerical honesty

Rough, Standard and Critical are scheduling profiles, not universal accuracy guarantees. A budget names tolerances, method, maximum evaluations, resource limits and stopping rule. Monte Carlo error depends on estimator, variance, confidence level and effective sample size; a large sample count alone is not a certificate.

A report distinguishes an estimated error from a certified upper bound and records convergence, certification, budget exhaustion or failure. Approximation, truncation, linearization and discretization are explicitly marked. The interval library does not select floating-point precision or certify outward rounding; rigorous enclosures require a separate native implementation.

## 7. Provenance, hypotheses and drift

A computed node should identify input IDs, source revision, data checksum when available, model and algorithm versions, timestamp and, for stochastic work, PRNG and seed. Re-evaluation creates a new immutable run rather than overwriting history.

Model drift requires a registered predictive model, calibration protocol, sample count, threshold and false-alarm policy. A single observation outside an interval is not proof that the model is false. Provenance graphs, immutable scenario revisions and drift detection are not runtime services in this change.

## 8. Conformance and maturity

The conformance case uncertainty-interval-arithmetic exercises construction, validation, all implemented operations, negative scaling, unit mismatch, disjoint intersection and a zero-containing divisor. It is marked unsupported by native AOT because imported modules and list-valued records are outside the current native subset.

| Capability | v1 status |
|---|---|
| Closed interval record and arithmetic | Implemented in Reaper stdlib |
| Interval division guard and intersection | Implemented in Reaper stdlib |
| Probability distributions and propagation | Not implemented |
| Monte Carlo and Bayesian inference | Not implemented |
| Sensitivity and Pareto solver | Not implemented |
| Provenance graph, history and drift | Not implemented |
| Dedicated compiler value/type and IR operations | Not implemented |
| Native Pytyliki numerical backend | Not implemented by this change |

## 9. Required next gates

1. Add a Pytyliki C11 ABI for bounded distribution primitives and resource limits.
2. Add exact/reference vectors, deterministic PRNG identity, seed replay and statistical validation tolerances.
3. Introduce typed AST/IR records for measured values, intervals, distributions, units, effects and provenance.
4. Implement propagation for independent and dependent inputs without implicit independence.
5. Add sensitivity, constraints and Pareto algorithms with bounded execution.
6. Add provenance DAG, immutable scenario revisions and calibrated drift tests.
7. Verify differential behavior across the Reaper runtime, VM and each backend claiming support.
8. Only then promote catalog entries from specified to implemented.
