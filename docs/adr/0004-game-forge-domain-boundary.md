# ADR-0004: Reaper-owned Game Forge domain boundary

- **Status:** Accepted
- **Date:** 2026-12-05
- **Scope:** game-development domain contracts, Reaper source modules and backend ownership

## Context

The proposed game_forge sample describes a broad game-engine surface, but uses declarations and types that are not part of the implemented Reaper grammar. It also mixes language semantics, simulation policy, native mechanisms, operating-system authority and editor/runtime claims. Treating the sample as an executable first-class module would overstate the current compiler and backend maturity.

Reaper already has narrow game-related evidence: a read-only game performance recommendation and an external game-launch task descriptor. Neither is a full game runtime.

## Decision

Create a Reaper-authored reaper.game-forge/v1 domain registry in backend/game_forge.rpr. Reaper owns canonical game-domain meaning, dependency order, effect declarations and bounded pure policy validation. Pytyliki owns target-specific native mechanisms. A trusted platform host owns privileged device, process, network and durable-storage operations.

The registry uses only the implemented .rpr syntax. It is metadata and policy code, not a second runtime and not proof that a named subsystem is implemented. Maturity is explicit: reference_policy, partial, specified or delegated.

The Semantic Core, grammar, parser, typed IR, public ABI and native backend remain unchanged in this increment. Future executable bindings require separate versioned contracts and conformance evidence.

## Consequences

- Game capabilities are discoverable and ordered without adding unsupported syntax or ambient effects.
- Fixed-tick budgets, profile capacities and sequence admission have executable Reaper-source checks.
- Render/audio/physics/network/persistence/UI mechanisms cannot be inferred from catalog presence.
- Authentication, durable commit ordering, resource generations, numeric determinism and host-issued capabilities are explicit acceptance requirements.
- Tree-walk and VM behavior must match; native support remains false until a separate AOT implementation passes the same cases.

## Verification

- tests/test_game_forge.py
- conformance/manifest.v1.json case game-forge-domain-registry
- python -m unittest tests.test_game_forge tests.test_conformance -v
