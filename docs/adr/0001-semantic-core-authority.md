# ADR-0001: Semantic Core is the language authority

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** Reaper language and execution engines

## Context

The repository contains a compatibility/reference runtime, a bytecode VM, native C17 components and an evolving compiler pipeline. Treating any one implementation as normative would bind language meaning to an incomplete execution path.

## Decision

The versioned Semantic Core, grammar profile and conformance corpus define the meaning of Reaper source. Each implementation is an engine that must conform to this contract. The reference runtime is a compatibility/differential oracle; it is not semantic authority.

## Consequences

Grammar or semantic changes update the normative contract, conformance cases, diagnostics and supported-engine status together. A feature is not "complete" because only one runtime accepts it.

## Verification

Run the Semantic Core conformance suite and the relevant runtime/native checks. Report the exact language slice and revision.
