# Reaper documentation

The root [README](../README.md) describes the language, current implementation maturity, build entry point and engineering boundaries. The [Reaper Studio screenshot](../assets/screenshots/reaper-studio.png) shows the editor/workbench UI; terminal and toolchain illustrations remain supplementary previews, not proof of backend completeness.

## Language authority

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative behavior for the currently supported `.rpr` language slice.
- [Language grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — lexer profile and accepted grammar.
- [Features and maturity](FEATURES.md) — implemented, partial, experimental and planned language surfaces.
- [Conformance corpus](../conformance/README.md) — versioned positive/negative cases, expected behavior and stable diagnostics.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — staged acceptance gates for compiler and runtime work.
- [Spec v1.0](SPEC-REAPER-v1.0.md) and [Plan IR schema](../spec/reaper-plan-ir.v1.schema.json) — versioned language/IR interchange boundary.

The Python tree-walk runtime is a temporary compatibility implementation and differential oracle. It is not the semantic authority. Native C17, typed IR, VM and self-hosting milestones remain independently gated.

## Compiler and runtime

- [Architecture](ARCHITECTURE.md) — ownership and dependency direction.
- [Reaper IR v1](REAPER_IR_V1.md) — current basic-block representation and verifier boundary.
- [Typed compiler IR](NATIVE_IR_EXECUTION.md) — HIR/MIR/LIR contracts and native-emission limits.
- [Execution Trace v1](REAPER_EXECUTION_TRACE_V1.md) — bounded source-mapped evidence stream; backend emission hooks remain incomplete.
- [Reaper System Features](REAPER_SYSTEM_FEATURES_V1.md) — bounded systems-language contracts and maturity.
- [DABI64 Desktop Host](DABI64_DESKTOP_HOST_V1.md) — desktop ABI and host-provider boundary.

## Developer experience

- [Studio and IDE](REAPER_IDE.md) — current LSP/DAP transport and supported protocol slice.
- [Examples](../examples/README.md) — runnable and illustrative language examples with implementation boundaries.
- [Applications](../applications/README.md) — application-layer source and build guidance.
- [Frameworks](../frameworks/README.md) — framework catalogue and maturity.
- [Kontexa](../kontexa/README.md) — documentation translation subsystem.
- [PLAGUE](PLAGUE.md) — repository evolution framework and bounded automation policy.

## Verification and governance

- [Conformance suite](../conformance/README.md) — the compatibility gate for every backend claim.
- [Architecture Decision Records](adr/README.md) — accepted changes to ownership and public contracts.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native compiler/runtime work.
- [Documentation information architecture](INFORMATION_ARCHITECTURE.md) — complete subject map.
- [Contribution guide](../CONTRIBUTING.md) · [Security policy](../SECURITY.md).

## Documentation rule

A specification is not an implementation. A passing test proves only the cases it executes. A reference-runtime policy decision does not establish native code generation, privilege, hardware access or kernel enforcement. Every capability claim must link to source, a versioned contract and the relevant verification evidence.
