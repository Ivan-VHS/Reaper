# Changelog

All notable changes to Reaper are documented here.

## [Unreleased]

### Added
- Normative `reaper.plan-ir/v1` contract for deterministic policy plans, dependency DAGs, effects, explicit budgets, compatibility requirements and lifecycle transition intent.
- Strict Plan IR JSON Schema and read-only bootstrap validator with stable `RPR-PLAN-0001..0008` diagnostics.
- Positive and negative Plan IR corpus, deterministic serialization/topological-order tests and CI integration.
- Reaper RFC template and independent SemVer/schema/ABI governance.

### Compatibility and maturity
- Existing `reaper.semantic-core/v1` and `reaper.flow-plan.v1` contracts remain separate and unchanged.
- The current `.rpr` parser does not yet emit Plan IR; native validator parity, Span/SourceMap propagation and backend integration remain release gates.
- This work is not yet a `Spec-Compliant v1.0` release. No `v1.0.0` tag has been created.
