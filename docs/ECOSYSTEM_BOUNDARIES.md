# Reaper — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document defines ownership and integration rules; it does not claim that every planned adapter is implemented.

## Product responsibility

Reaper owns the Reaper language, source profiles, parser and semantic model, compiler pipeline, typed intermediate representation, diagnostics, code generation targets, standard library contracts, and language-facing developer tools.

## Reaper owns

- Canonical language semantics, including the `::` composition model and the `.rpr` source profile.
- Parsing, name/type/effect analysis, diagnostics, FlowIR verification, lowering, and target packaging.
- Compiler/toolchain APIs, conformance tests, LSP/DAP-facing language services, and Reaper Studio integration.
- Versioned language and toolchain contracts used by first-party applications.

## Reaper does not own

- The DAK kernel, device drivers, desktop session, or operating-system policy.
- Product-specific domain logic for Pytyliki, OPlague, VentuSample, Kaskad, MEMENTO, Ynifed, or Kungen.
- Audio DSP and music-production behavior — VentuSample owns that domain.
- Repository merge eligibility or GitHub queue actuation — SAM owns that domain.
- The canonical business records of other products merely because they use Reaper for implementation.

## Approved integration boundaries

| Peer | Permitted exchange | Ownership rule |
|---|---|---|
| DAK | Versioned target ABI, object format, loader and runtime contracts | DAK owns platform semantics; Reaper owns code generation and toolchain behavior |
| Pytyliki / OPlague | Reaper bindings or adapters for explicitly versioned domain contracts | The domain repository owns its data and behavior |
| VentuSample | Optional language bindings for stable audio APIs | VentuSample remains the only owner of audio/DSP |
| Ynifed | Query/compiler integration for YNI/YNQ where explicitly specified | Ynifed owns decision records; Reaper owns general language semantics |
| MEMENTO | Optional typed integration with RIFT records | MEMENTO owns task/memo/alert lifecycle |
| SAM | Reaper-authored policy contract consumed by adapters | SAM owns merge-policy operation and GitHub actuation |

These are architectural directions, not claims that all integrations are currently available.

## Contract rules

1. Every external target or domain adapter declares its owner, schema/API/ABI version, supported capability set, and compatibility policy.
2. Compiler semantics must not silently depend on a peer repository's private source files.
3. Platform capabilities and side effects are explicit; a compile-time or editor preview is not proof of runtime availability.
4. Diagnostics and errors retain stable codes and source locations where applicable.
5. Changes to language semantics update the specification, implementation, conformance corpus, examples, and migration notes together.
6. Unknown target versions or unsupported effects fail with a diagnostic rather than silently lowering to a weaker behavior.

## Change acceptance

A cross-repository change is ready only when its contract owner is explicit, compatibility tests cover supported versions, compiler conformance tests pass, generated artifacts are reproducible, security-sensitive effects are checked, and the README does not claim a backend or runtime that has not been verified.
