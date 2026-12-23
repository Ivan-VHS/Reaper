# Reaper — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md`, language profile and compiler graph  
**Product boundary:** the Reaper language, semantic model, compiler and developer tooling.

## Target shape

One compiler service and one semantic pipeline serve every frontend:

```text
CLI | Studio | LSP | DAP | Build API
                 |
          Compiler Facade
                 |
Source → Frontend → Meaning → Typed FlowIR
                 → Effect Gate → Verifier
                 → Lowering → Target Pack → Artifact
                 |
      Shared diagnostics + build receipts
```

A frontend may present a different workflow, but it cannot fork parsing, type checking, effect analysis, diagnostics or lowering semantics.

## Module ownership

- **Frontend:** lexer, parser, source maps and syntax profiles.
- **Meaning:** names, types, overloads, effects and semantic diagnostics.
- **FlowIR:** the single typed intermediate representation.
- **Effect Gate:** explicit capability/effect validation.
- **Verifier:** IR invariants, target constraints and bounds.
- **Lowering:** verified transformations only.
- **Target Packs:** ABI, object format, runtime and linker integration.
- **Developer Services:** shared compiler sessions, incremental analysis and diagnostics.
- **Adapters:** CLI, Studio, LSP, DAP and build-system integrations.

## Monolithization rules

1. One grammar and semantic definition for each language construct.
2. One canonical FlowIR and one verifier boundary.
3. All frontends call the same compiler services; no parallel mini-compilers.
4. Targets are plug-in packs behind a stable target interface, not forks of the compiler.
5. Diagnostics have stable codes, source spans and machine-readable payloads.
6. Effects are declared and checked; no ambient authority.
7. AOT remains the default. Any JIT mode is separately gated and sandboxed.
8. The exact language name is **Reaper**.

## Repository consolidation sequence

1. Inventory duplicate parser, type-checker, diagnostic and code-generation paths.
2. Select the canonical frontend and FlowIR implementation from the current working compiler path.
3. Route CLI, Studio, LSP and DAP through the shared compiler facade.
4. Consolidate target metadata and ABI declarations into versioned target packs.
5. Unify build graph, standard-library packaging and reproducibility receipts.
6. Retire duplicate implementations only after conformance fixtures pass.

## Ownership boundaries

Reaper owns language and compiler semantics. Duck OS (in the DAK repository) owns kernel and OS policy; Pytyliki owns host characterization; VentuSample owns all audio/DSP; OPlague owns supported device/driver lifecycle; Kaskad owns K3 mathematical authority. Integrations use documented versioned contracts, never private source imports.

## Acceptance gates

- One frontend-to-artifact pipeline.
- One FlowIR verifier and stable diagnostic registry.
- All tooling shares the same incremental compiler service.
- Positive, negative, fuzz and conformance suites cover every compiler stage.
- Target builds carry ABI and toolchain version evidence.
- Documentation examples compile in CI.

## Safety of migration

Do not merge the compiler, runtime and OS into one privileged process. “Monolith” means one cohesive compiler product with internal module boundaries—not removal of sandbox, ABI or process isolation.
