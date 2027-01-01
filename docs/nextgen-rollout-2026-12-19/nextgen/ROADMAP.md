# Reaper — NextGen roadmap

**Repository:** Ivan-VHS/Reaper  
**Domain:** Flow-first programming language, typed semantic core, compiler and tooling  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Make the compiler pipeline auditable: source spans survive lexing/parsing, diagnostics use stable RPR codes, Typed FlowIR carries explicit effects and source provenance, and verifier failures are structured. Add conformance fixtures for Result/Option, pattern matching, generics and :: composition without claiming unsupported features as implemented.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; stdlib validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Add versioned target packs and application-manifest emission. Reaper Studio, LSP and CLI consume the same compiler service contracts; native C17 and Python reference paths share golden fixtures. Add PytyRe processor-control behind a capability gate, not as implicit host access.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim the runtime adapter is shipped.

## Non-negotiable boundaries

Reaper is the canonical language spelling; .rpr and :: stay central. Effects are explicit. No audio modules outside VentuSample. Runtime/native parity requires evidence.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
