# Environment Modifier+ v1

**Schema:** `reaper.environment-modifier-plus.v1`  
**Implementation:** `frameworks/environment_modifier_plus.rpr`  
**Status:** additive, executable Reaper-source planning layer  
**Native backend parity:** not claimed  
**Host reconfiguration:** not implemented by this source module

## Purpose

The request "write the Reaper code and load it, while improving Reaper itself during the task until it fits" is modeled as a controlled environment-adaptation cycle.

The modifier does not create a second interpreter or silently rewrite the language. It sits above the existing Environment foundation in `frameworks/foundation.rpr` and evaluates an explicit task contract against a versioned execution state.

Its cycle is:

`task contract → requirement assessment → modifier plan → host approval → pure preview → candidate verification → host commit → audit / rollback`

A task contract is explicit input. The planner does not guess missing permissions or compiler features by scanning arbitrary source text.

## What the module does

- Resolves current execution profiles through the foundational Environment registry.
- Records required host capabilities and identifies missing grants.
- Compares six resource budgets: steps, call depth, collection items, text length, heap accounting and open resources.
- Distinguishes implemented, partial, opt-in and planned compiler/runtime features.
- Produces a deterministic plan with source revision, target state, operations, pending decisions and blockers.
- Requires an explicit approval envelope for capability grants, profile switches, budget growth and partial/opt-in feature acceptance.
- Previews a candidate state without performing host I/O.
- Verifies the candidate against the original task contract.
- Rejects stale plans and supports revision-checked rollback.
- Emits machine-readable plan summaries and audit metadata.

## Positional contracts

The v1 source uses positional lists because the implemented grammar profile does not yet include canonical typed-record declarations.

**Environment state**

`[schema, profile_id, granted_capabilities, limits, revision, policy_flags, status]`

**Task**

`[task_id, required_capabilities, preferred_profile, required_features, requested_limits, summary]`

**Approval**

`[approved_capabilities, approved_profiles, budget_ceiling, approval_flags, authority_label]`

The authority label is descriptive metadata, not authentication. The trusted host must independently authenticate the approver and bind approval to a user, session, task and exact plan digest.

**Plan**

`[schema, plan_id, base_revision, task_id, status, operations, pending, blocked, target_profile, target_capabilities, target_limits, origin_profile, origin_capabilities, origin_limits, origin_flags, accepted_features]`

Plan statuses are `no_change`, `ready`, `approval_required` and `blocked`. A plan with a blocker cannot be applied. A plan with pending approval cannot be previewed.

## Example

Run the checked-in example through the reference runtime:

```sh
python -m reaper --check examples/environment_modifier_plus.rpr
python -m reaper examples/environment_modifier_plus.rpr
```

The example prepares a read-only source-inspection plan. It does not itself read files; `cap.filesystem.read` is a declaration for a host adapter, not an active permission.

## Safety and integration boundary

This module is a pure planner. It does not open files, spawn processes, access the network, load native libraries, install packages, write device registers, map physical memory or change the actual host environment.

A production integration must:

1. Authenticate approval outside the Reaper source program.
2. Confirm the requested adapter exists, is trusted and is healthy.
3. Re-check the base revision using compare-and-swap before committing.
4. Apply each host effect through the owning session/workspace service.
5. Verify the real host result and persist an audit record.
6. Roll back the host transaction if verification fails.

The generic capability `cap.device.physical` is deliberately non-grantable. Simulated devices remain separate from real hardware. A planned feature such as native ELF object writing or a freestanding runtime stays blocked; approval cannot turn a missing implementation into a working compiler feature.

The heap figure is an accounting limit, not an OS-enforced process-memory sandbox. Runtime quotas remain guardrails and do not replace operating-system isolation.

## Reaper evolution policy

"Improve Reaper as the task proceeds" is implemented as an evidence-backed development loop, not live self-modification of the active interpreter:

- identify a concrete missing Reaper capability;
- classify it as implemented, partial, opt-in or planned;
- implement language/compiler/runtime changes on a feature branch;
- add positive, negative and boundary conformance tests;
- run the reference runtime, VM and applicable native checks;
- update the canonical language contracts and feature registry;
- review and merge only after the relevant evidence passes.

Environment Modifier+ can identify a feature gap and prepare a reviewed plan. It does not claim that it can compile new code, patch the running interpreter, load arbitrary plugins or promote a feature status without implementation evidence.

## Verification

The focused regression suite is:

```sh
python -m unittest discover -s tests -p "test_environment_modifier_plus.py" -v
```

The suite covers default state validation, missing-grant approval, preview/verification/rollback, physical-device denial, planned-feature rejection, partial and opt-in feature acceptance, resource ceilings, profile selection, stale plans and workflow ordering.

The implementation file contains exactly **654 physical lines**. This is a source-size constraint, not a correctness metric; behavior is established by the conformance tests and repository CI.
