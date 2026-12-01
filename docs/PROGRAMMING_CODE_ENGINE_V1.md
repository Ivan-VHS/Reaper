# Programming Code Engine v1

**Concept:** `programming-code-engine`  
**Registry:** `reaper.programming-code-engine/v1`  
**Canonical source language:** Reaper (`.rpr`)  
**Status:** shared capability model; several compiler stages are intentionally partial.

## 1. Purpose

Programming Code Engine (PCE) is the common name for the work of designing, authoring, validating, transforming and producing software. The twenty supplied descriptions are capability labels for one lifecycle, not twenty language keywords and not twenty independent runtimes.

PCE separates four things that must never be conflated:

1. **Intent and design** — describe a problem, algorithm, target and constraints.
2. **Source language** — author source and parse it into a source-located representation.
3. **Compiler representation** — resolve names and types, validate effects, construct and verify typed IR, then lower it.
4. **Artifact production** — generate target code, assemble/link/package and verify outputs.

A stage is available only to the maturity supported by source, contract and CI evidence. A document, registry entry or reserved token does not by itself implement a feature.

## 2. The twenty capability labels

| ID | User-supplied label | Canonical capability | Primary owner |
|---|---|---|---|
| PCE-001 | Programming Source Code Device | source workspace and source identity | Reaper |
| PCE-002 | Software Development Program Code Apparatus | project/module development model | Reaper |
| PCE-003 | Code Writing Programming Code Mechanism | source authoring and editing services | Reaper |
| PCE-004 | Computer Programming Computer Code Engine | language execution and compiler coordination | Reaper |
| PCE-005 | Software Engineering Software Code Equipment | engineering contracts and verification gates | Reaper |
| PCE-006 | Program Authoring Codebase Machinery | project/module authoring and dependency graph | Reaper |
| PCE-007 | Code Generation Script Automaton | deterministic source/code generation | Reaper |
| PCE-008 | Code Implementation Instructions Robot | checked implementation plans and code transforms | Reaper |
| PCE-009 | Algorithm Design Commands Computer | algorithm/domain design and typed expressions | Reaper |
| PCE-010 | Scriptwriting Syntax Processor | lexer, parser, grammar and syntax diagnostics | Reaper |
| PCE-011 | Source Coding Program Instructions Hardware | target-aware hardware and resource descriptions | Pytyliki |
| PCE-012 | Application Development Machine Code System | application compilation and target lowering | Reaper + Pytyliki |
| PCE-013 | Program Development Assembly Code Instrument | assembly/object backend boundary | Pytyliki |
| PCE-014 | Software Construction Binary Code Appliance | object, executable and package production | Pytyliki |
| PCE-015 | Code Crafting Executable Code Contraption | verified executable artifact construction | Reaper + Pytyliki |
| PCE-016 | System Programming Code Structure Construct | systems types, effects, memory and ABI contracts | Reaper + Pytyliki |
| PCE-017 | Algorithmic Programming Code Syntax Machine Unit | typed syntax/IR transformations | Reaper |
| PCE-018 | Code Creation Programming Script Computing Device | source-to-IR and script synthesis | Reaper |
| PCE-019 | Program Synthesis Software Instructions Processing Unit | constrained program synthesis and deterministic emitters | Reaper |
| PCE-020 | Software Implementation Algorithmic Instructions Mechanical System | end-to-end, evidence-backed build pipeline | Reaper + Pytyliki |

The labels are retained exactly for traceability. Their canonical IDs and capabilities are stable machine identifiers; the labels do not change Reaper grammar.

## 3. Ownership and interfaces

### Reaper

Reaper owns the general source language, normative language semantics, source spans and diagnostics, name/type/effect analysis, canonical compiler contracts, IR verification, optimization policy, compiler orchestration and application/domain-level code authoring.

The current language surface is `.rpr`: `craft`, `make`, `vary`, `change`, `yield`, `emit`, `when/otherwise`, `each`, `loop while` and `::`. Reserved words are not executable syntax unless a grammar production and conformance tests exist.

### Pytyliki

Pytyliki owns native mechanisms and target-specific concerns: fixed-width and physical types, dimensions, memory maps, register contracts, ABI/resource limits, hardware effects, and constrained native backends. Reaper hands off typed, versioned requests; Pytyliki does not redefine Reaper semantics or gain implicit hardware authority.

### VentuSample

VentuSample owns its domain-specific offline audio script surface and DSP domain. It may consume a Reaper/Pytyliki-produced validated plan through a versioned adapter, but does not embed a second general-purpose compiler and does not run source-language parsing in an audio callback.

## 4. Current compiler route and maturity

The native compiler work on the stacked native-IR branch establishes this bounded route:

```text
Reaper expression AST
  -> typed HIR
  -> IR verification
  -> MIR
  -> LIR / target metadata
  -> deterministic C17 instruction-table source
  -> host C17 toolchain
```

The currently covered expression subset includes integer and finite decimal literals, decoded text, booleans, unary signs and same-type numeric `+`, `-`, `*`, `/`. Mixed numeric types, general identifier resolution, modules, complete function/call semantics, collections, complete control-flow, effects/ownership and complete SourceMap integration remain outside that frontend slice.

**Not claimed as implemented:** complete .rpr-to-native compilation, self-hosting bootstrap parity, direct assembly emission, a native assembler/linker, direct ELF/PE/Mach-O writer, arbitrary machine-code generation, firmware image production or privileged hardware execution. The host compiler owns final object/executable production in the current AOT path.

## 5. Safety and determinism

- Compilation and inspection are separate from execution.
- No implicit filesystem, network, process, shell, device or physical-memory authority is added.
- Target identity, ABI, memory map, endianness, effects and resource budgets are explicit and versioned.
- Generated output must be deterministic for identical source, contracts, target and toolchain inputs.
- Every lowering/backend boundary preserves source provenance and reports bounded, source-located diagnostics.
- Native FFI remains explicit, version checked and capability gated.
- A verified plan does not authorize MMIO, DMA, IRQ installation, firmware writes or driver loading.

## 6. Acceptance path

PCE advances one verified stage at a time: freeze the registry and contracts; produce complete source spans; resolve names/types/effects; verify canonical typed IR; make VM and native backends consume the same IR; add target-specific lowering; only then add assembly/object/linker backends and prove them with independent golden/conformance vectors.

The companion machine-readable registry is [`language/programming_code_engine.v1.json`](../language/programming_code_engine.v1.json). Its schema is [`schemas/programming-code-engine.v1.schema.json`](../schemas/programming-code-engine.v1.schema.json). Evidence paths are relative to Reaper unless prefixed with an explicit `owner/repository:` source path.
