# IVHS Self-Evolving Ecosystem v1

**Implementation language:** Reaper (.rpr)  
**Registry:** ivhs.agent-registry/v1 (runtime envelope: ivhs.agent-registry.v1)  
**Router:** ivhs.route.v1  
**Task plan:** ivhs.task-plan.v1  
**Evidence ledger:** ivhs.evidence-ledger.v1  
**Improvement ledger:** ivhs.improvement-ledger.v1  
**Status:** Reaper-native registry, deterministic routing, state records, evidence ledger, improvement lifecycle and dispatch envelopes are implemented in the feature branch. Reaper CI execution and external host dispatch remain separate verification/integration gates.

## 1. Purpose

The IVHS orchestration kernel turns the 30 specialist profiles into a single Reaper-owned workflow. It solves four concrete problems:

1. A stable registry defines profile identity, responsibility, output contract and consultation edges.
2. A deterministic router selects the minimum required profiles for a task.
3. An evidence-backed evolution core tracks facts, measurements, hypotheses and improvement states without silently mutating caller-owned values.
4. A facade joins registry, routing, task lifecycle, evidence and improvement operations into one Reaper API.

The source files are the implementation. Start with `examples/ivhs_self_evolving.rpr`, then inspect the conformance fixtures. This document explains the contracts; it does not claim that an external multi-agent runtime is already connected.

## 2. Reaper authority and syntax compatibility

The implementation uses the existing Semantic Core v1 source forms: craft, make, vary, change, yield, when/otherwise, each, loop while, import, export, arrays, indexing and the existing assert/collection functions.

No new source keywords, operators, grammar productions or implicit effects are introduced. The task router is ordinary Reaper source and does not redefine the :: operator, evaluation order, type rules or the existing compiler pipeline.

Normative source-language behavior remains governed by:

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md)
- [Implemented Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md)
- [Machine-readable Semantic Core](../language/semantic_core.v1.json)
- [Conformance corpus](../conformance/README.md)

## 3. Reaper source modules

| Module | Responsibility |
|---|---|
| selfhost/ivhs_agent_registry.rpr | 30 canonical profiles, validation, ID/slug lookup and domain lookup |
| selfhost/ivhs_agent_specs.rpr | 30 detailed competency, method, invariant and acceptance contracts plus the common eight-stage protocol |
| selfhost/ivhs_task_router.rpr | Request validation, universal roles, domain/flag routing, deterministic unique selection and route verification |
| selfhost/ivhs_evolution_core.rpr | Evidence ledger, improvement ledger, lifecycle state transitions, blockers and task completion gates |
| selfhost/ivhs_orchestrator.rpr | Unified plan API, validation, profile handoff envelopes and task snapshots |
| federation/ivhs_repository_ownership.v1.rpr | Reaper-owned six-repository catalog, ownership boundaries and deterministic repository-scope plans |
| selfhost/ivhs_evolution_tests.rpr | Reaper-authored positive, negative, lifecycle and facade conformance cases |
| examples/ivhs_self_evolving.rpr | Minimal public API example: preflight, Pytyliki routing, repository plan, detailed specialist handoff and snapshot |

### Profile registry record

Each profile is an eight-field positional record:

~~~text
[id, slug, title, mode, domain, mandate, output_contract, handoff_ids]
~~~

IDs 1–30 are stable within v1. Modes distinguish participant, object, hybrid and governance. Handoff IDs describe possible consultation links; they do not recursively activate every linked profile. This avoids turning one request into uncontrolled fan-out.

Each profile also has a five-field Reaper execution specification:

~~~text
[profile_id, competencies, execution_method, invariants, acceptance_outputs]
~~~

The detailed catalog is validated independently and joined to the canonical profile by numeric identity. Every profile receives the same eight execution phases (INTENT, CONTRACT, EXECUTION, OBSERVATION, DIAGNOSIS, IMPROVEMENT, VERIFICATION, INTEGRATION) and the same non-negotiable evidence, safety, ownership and rollback invariants. Profile-specific competencies and acceptance outputs remain distinct.

## 4. Routing contract

A task request is:

~~~text
["ivhs.task-request.v1", task_id, domain, flags]
~~~

The router always includes four universal roles in fixed order:

1. Requirements and Intent Architect (16)
2. Execution Telemetry Reflector (2)
3. Contract and Anti-Fragile Reliability Engineer (10)
4. Quality Assurance and Test Architect (27)

It then appends the domain specialists and flag specialists, removing duplicates while preserving first appearance. The Ecosystem Evolution Governor (30) is always the final selected profile.

Domains include Reaper, DAK, Pytyliki, Kaskad, OPlague, VentuSample, HARW, translation, UI, repository, security, performance, migration, quality, documentation and ecosystem work. DAK routes to system architecture, ABI, security, performance, build/release and QA profiles, with repository scope limited to Reaper + DAK unless cross-repository work is explicitly requested. Optional flags add cross-cutting specialists such as security (22), performance (23), edge cases (14), interface/ABI (21), integration (15), repository forensics (19) and migration (26).

A route is:

~~~text
["ivhs.route.v1", task_id, domain, flags, ordered_profile_ids]
~~~

The route retains the original flags as provenance. Validation reconstructs the original task request and recomputes the profile list; a forged or stale profile list is rejected. Duplicate flags, duplicate profile IDs, unknown profiles, unknown domains and unknown flags are rejected.

## 5. Six-repository ownership and scope

The Reaper-native ownership contract covers the six canonical repositories: Reaper, DAK, Pytyliki, OPlague, VentuSample and Kaskad.

The repository plan is a separate, validated record:

~~~text
["ivhs.repository-plan.v1", task_id, domain, flags, repository_ids, "reaper", "reaper.ownership-contract.v1"]
~~~

The mapping deliberately preserves domain ownership:

- Reaper owns language semantics, orchestration, shared contracts and routing.
- Pytyliki owns native C11/Win32 hardware measurements and bounded low-level mechanisms.
- Kaskad owns mathematical definitions, derivations and proof authority.
- OPlague owns read-only Windows device/driver inventory.
- VentuSample owns C++20 DSP and audio-domain implementation.
- DAK owns kernel, boot, memory and OS-service implementation.

Ordinary domain tasks touch Reaper plus their relevant peer repository. Explicit cross-repository or repository-wide tasks include all six repositories. Reaper remains the canonical contract owner.

This is not a command to rewrite every native implementation in Reaper. Reaper owns orchestration and domain contracts; the native implementation remains in its owning repository. The ownership validator explicitly rejects unsafe operations such as driver installation, device writes, kernel mutation and blocking calls on the real-time audio path.

## 6. Specialist handoff boundary

ivhs_handoff_make creates a typed, source-owned handoff envelope:

~~~text
[
  "ivhs.agent-handoff.v2",
  task_id,
  profile_id,
  profile_slug,
  profile_title,
  [
    "ivhs.agent-context.v1",
    goal,
    constraints,
    evidence_ids,
    open_questions,
    task_phase
  ],
  output_contract,
  detailed_agent_runtime_contract
]
~~~

Only profiles present in the resolved route can receive a handoff. Evidence references must already exist in the task plan. The v2 envelope includes the canonical profile's detailed Reaper execution contract; validation checks its profile ID, competencies, method, invariants and acceptance outputs against the source catalog.

**Important boundary:** this module creates and validates dispatch data. It does not spawn model instances, call an external agent service or claim autonomous parallel execution. Those actions require a separately implemented and explicitly authorized host capability. A handoff record is not proof that a specialist ran or returned a result.

## 6. Evidence model

Evidence records are:

~~~text
[id, class, subject, claim, source_ref, method, limitations]
~~~

Allowed classes:

- FACT — directly supported by a named source or observation.
- MEASUREMENT — value captured using a stated method.
- INFERENCE — conclusion derived from evidence.
- HYPOTHESIS — explanation still requiring a test.

Every record requires a stable ID, subject, claim and source reference. A measurement must also state its method. The ledger rejects duplicate IDs and unknown classes. This core records provenance strings; it does not independently authenticate remote source material.

## 7. Improvement lifecycle

An improvement record is:

~~~text
[
  id,
  evidence_ids,
  affected_components,
  change_summary,
  verification_plan,
  rollback_condition,
  status,
  depends_on_ids,
  status_history
]
~~~

Every improvement must cite existing evidence and identify affected components, a verification plan and a rollback condition. A new record begins with status_history = [IDENTIFIED]. Each accepted transition appends the new status; the validator checks every adjacent transition and requires the final history entry to equal the current status. Dependencies must already exist in the append-only ledger, which prevents forward references and dependency cycles in v1.

Allowed status transitions:

~~~text
IDENTIFIED -> SPECIFIED -> IMPLEMENTED -> TESTED -> VERIFIED
      |            |             |           |
      v            v             v           +-> REJECTED
   REJECTED     REJECTED      ROLLED_BACK       ROLLED_BACK
~~~

Additional allowed transitions: TESTED -> ROLLED_BACK and VERIFIED -> ROLLED_BACK. Terminal statuses are VERIFIED, REJECTED and ROLLED_BACK. Skipping stages and reopening terminal decisions are rejected.

The lifecycle preserves the status transition history, but records claims about implementation and testing; it cannot prove that the underlying activity occurred. A producer must attach actual test evidence before recording VERIFIED.

## 8. Task lifecycle

A task state passes through:

~~~text
INTENT
  -> CONTRACT
  -> EXECUTION
  -> OBSERVATION
  -> DIAGNOSIS
  -> IMPROVEMENT
  -> VERIFICATION
  -> INTEGRATION
  -> COMPLETE
~~~

The kernel enforces the following gates:

- CONTRACT requires a validated route for the same task identity.
- OBSERVATION cannot advance without attached evidence.
- IMPROVEMENT must record an explicit evolution-review decision. A justified decision to make no change is permitted.
- VERIFICATION requires evidence and all attached improvements to be terminal.
- COMPLETE requires a result reference, evidence, an evolution review and zero open blockers.

Blockers are immutable state transitions: adding or resolving one returns a new task state. A completion attempt with open blockers fails.

## 9. Unified facade

Use selfhost/ivhs_orchestrator.rpr as the public entry point. A task plan now contains the task state, evidence ledger, improvement ledger and validated six-repository ownership plan.

Main operations:

| Function | Contract |
|---|---|
| ivhs_system_preflight() | Validate the profile registry and expose system version metadata |
| ivhs_plan_new(request) | Resolve a route and create a task plan in CONTRACT |
| ivhs_plan_validate(plan) | Validate route, state, evidence and improvement references |
| ivhs_plan_advance(plan) | Advance exactly one permitted lifecycle phase |
| ivhs_plan_add_evidence(plan, record) | Append evidence and attach it to the task |
| ivhs_plan_mark_evolution_reviewed(plan) | Record the evolution decision |
| ivhs_plan_add_improvement(plan, record) | Add an evidence-backed proposal during IMPROVEMENT |
| ivhs_plan_transition_improvement(plan, id, status) | Enforce the improvement state machine |
| ivhs_handoff_make(...) | Produce a checked specialist dispatch envelope |
| ivhs_plan_snapshot(plan) | Produce a compact task-state projection including repository scope |
| ivhs_plan_repositories(plan) | Read the validated repository ownership plan |
| ivhs_repo_action_allowed(repo, action) | Check whether an operation is owned and permitted at that repository boundary |

The APIs return new arrays. Callers must replace their prior plan/ledger with the returned value; the kernel does not mutate hidden global state.

## 10. Persistence and authority boundary

The current registries are in-memory Reaper values. Durable persistence is not silently implied. The next persistence adapter must use an approved, versioned HARW/host contract and define:

- atomic append or snapshot replacement;
- schema/version checks;
- integrity and provenance;
- bounded record sizes;
- interrupted-write recovery;
- replay and duplicate detection;
- access permissions and rollback.

Similarly, Reaper may describe an operation requiring filesystem, process, network, native or device authority, but the source-level plan does not grant that authority. Host capabilities must be explicitly supplied and checked.

## 11. Verification

The added Reaper test module exercises:

- all 30 profile records, detailed execution specifications and handoff references;
- all profile runtime contracts and the shared eight-phase protocol;
- deterministic routing and stable universal-role order;
- rejection of unknown IDs, domains, flags and duplicate route entries;
- evidence classes, duplicate IDs and measurement-method requirements;
- improvement evidence references, full status histories and legal/illegal transitions;
- task phase gates, blockers and completion rules;
- the integrated plan facade and specialist handoff validation;
- six-repository route resolution and repository ownership restrictions;
- the public Reaper orchestration example and its detailed handoff contract.

Run against the current compatibility/reference runner:

~~~sh
python -m reaper --check selfhost/ivhs_evolution_tests.rpr
python -m reaper selfhost/ivhs_evolution_tests.rpr
~~~

Expected test marker:

~~~text
IVHS_SELF_EVOLUTION_V1:PASS
~~~

The repository verification workflow is also updated to run this module. Passing the compatibility runner is evidence for the supported runtime path only; it does not establish Reaper-native self-hosted execution or native C17 parity.

## 12. Explicit non-claims and next gates

Not claimed as delivered:

- external model/agent dispatch;
- parallel agent execution, scheduling or cancellation;
- persistent storage adapter;
- remote evidence authentication;
- automatic Git mutation or merge;
- autonomous host/device/process actions;
- a complete self-hosted compiler/runtime.

Next gates:

1. Run the new .rpr suite and existing full verification on the feature branch.
2. Fix every source/runtime/conformance failure before claiming VERIFIED.
3. Add HARW persistence only after its atomicity and recovery contract is qualified.
4. Add a host dispatch adapter only with an explicit capability and auditable result envelopes.
5. Integrate the same ownership and compatibility policy into downstream repositories without replacing native Pytyliki mechanisms or other explicitly constrained low-level code.

Rollback the feature branch if the new modules alter existing Semantic Core behavior, break existing tests, or introduce unsupported grammar assumptions.
