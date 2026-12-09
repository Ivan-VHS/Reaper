# Executable LCO and Digital Estate policy v1

**State:** Python policy evaluator and native Reaper-language contracts are committed to the integration branch. Passing CI and runtime integration are acceptance gates.

## Implemented

- `reaper/digital_estate.py` — fail-closed policy evaluation for purpose, modality, directive expiry/revocation, third-party data and derivative-persona capabilities.
- `backend/digital_estate.v1.rpr` — executable Reaper contract for estate directives and persona least privilege.
- `backend/life_continuity.v1.rpr` — executable Reaper contract for environmental domains, measurement quality, ordered LCO stages and SASV verdict invariants.
- Tests execute the `.rpr` modules through the current Reaper interpreter, rather than checking the files as inert text.

Persona defaults prohibit root, host filesystem and device access, network egress, external actions and recursive spawning. Continuity is always `not_claimed`.

## Verification

```sh
python -m unittest tests.test_digital_estate_policy tests.test_digital_estate_language_contract tests.test_life_continuity_language_contract -v
```

## Ownership boundary

Reaper owns semantic policy and workflow decisions. DAK owns archive persistence and local APIs. Pytyliki supplies bounded native computations. OPlague supplies read-only hardware evidence. VentuSample supplies offline media operations. Kaskad owns research claims and their evidence.

## Application Forge materialization

The existing `application_forge` remains the requirements, architecture-gap, dependency-plan and bounded scaffold generator. Its output is now consumable by the registered `workspace_apply` app:

1. Generate a scaffold with `run_app("application_forge", {"task":"scaffold", ...})`.
2. Review the plan and generated files.
3. Supply a caller-asserted approval bound to the exact `plan_id`, with scope `create-only` and an explicit risk acknowledgement.
4. Run `run_app("workspace_apply", ...)` against an existing workspace.

The materializer validates every file hash, rejects traversal and repository metadata paths, checks symlinked parents, refuses all existing destinations, uses exclusive file creation, verifies the written bytes and removes files it created if a write fails. It does not execute build tools, scripts, package managers, tests or arbitrary commands. The approval record is not cryptographically authenticated; the user must trust the local caller and workspace.

Verification also covers the materializer:

```sh
python -m unittest tests.test_workspace_apply tests.test_apps tests.test_application_forge -v
```

The new contracts do not add language syntax, replace the Python reference runtime, create hardware authority or implement a new compiler backend. Device, medical, legal, financial and civic actions remain denied by this baseline.
