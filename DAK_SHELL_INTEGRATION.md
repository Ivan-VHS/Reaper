# DAK Shell integration contract

**Repository:** `Ivan-VHS/Reaper`
**Status:** scoped integration contract added on the DAK Shell cross-platform feature branch; runtime adapter acceptance remains tied to the evidence listed below.

## Contribution

**Role:** typed-workflow-and-policy.

**Surface:** DAK Shell theme validation and release workflow policy.

## Exposed capability scope

- Versioned .rpr task contracts for theme/release orchestration
- Typed validation plans and evidence receipts
- Policy checks before packaging and publishing

**Platform scope:** Windows, Linux, macOS, Android CI.

**Authority model:** no shell escape; explicit bounded host adapters only.

## Verification commands

```sh
reaper --check path/to/dak-shell-contract.rpr
reaper path/to/dak-shell-contract-tests.rpr
```

## Explicit non-goals

- The contract does not grant arbitrary process execution
- The bounded C17 backend is not full .rpr runtime parity
- GitHub writes remain owned by SAM/CI release adapters

## Integration rule

DAK Shell consumes only a versioned public contract and a host adapter that has passed its own tests. This document does not claim that an unfinished adapter, platform port, runtime integration or release artifact already exists. Update this contract together with implementation and test evidence when the exposed scope changes.