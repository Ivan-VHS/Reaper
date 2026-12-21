# VHS Language Society v1 — Общество живых языков

**Status:** first executable task-learning slice; federation ownership remains unchanged.  
**Coordinator:** Reaper.  
**Authority:** VHS Language Fabric v1 and Four-Language Federation v1.  
**Canonical journal:** .vhs/language-society/journal.v1.json.

## 1. The idea

A language is not a file extension and a federation is not a contest to make every project speak the same grammar. Each language has its own voice, history, tools and responsibility. The Society exists so those voices can collaborate, remember previous work and become more capable without losing their character.

Its central promise is **one shared memory, distinct languages, evidence before change**.

The Society is an engineering institution, not a new programming language, runtime, package manager or replacement for VHS Language Fabric. It gives the existing federation a durable memory and a repeatable learning loop.

## 2. Members and responsibilities

| Member | Repository | Voice and responsibility | What it must not absorb |
|---|---|---|---|
| Reaper | Ivan-VHS/Reaper | Coordination, general-purpose semantics, typed policy, analysis, task routing and shared evidence | Domain-owned audio DSP, hardware primitives and platform-manifest semantics |
| Pytyliki | Ivan-VHS/Pytyliki | Native mechanisms, C11 ABI, memory/CPU/SIMD and bounded host services | Reaper's general language semantics or Ventu's audio algorithms |
| VENTU | Ivan-VHS/VentuSample | Audio graphs, DSP algorithms, sound-domain language and offline rendering | Generic host/device mechanisms owned by Pytyliki |
| OPLAG | Ivan-VHS/OPlague | Declarative platform manifests and read-only platform inspection | Driver installation, privileged device mutation or foreign code execution |

The language federation keeps independent grammars, parsers, semantic models, runtimes, domain IRs and release cycles. A shared contract is a bridge, not a forced universal AST.

KA and МОСТ are Reaper syntax profiles, not separate federation members. Ynifed supplies decision context and durable rationale; it is not another executable language. Other repository languages remain valid where their local ownership and compatibility profiles require them.

## 3. The Society's constitution

1. **Distinct voices.** A language keeps its own syntax and domain semantics.
2. **Shared memory.** Every completed code task leaves a verifiable record of what changed and what was actually checked.
3. **No invented mastery.** Catalogue entries, plans and parser stubs never imply executable or production support.
4. **Evidence precedes evolution.** A repeated problem may create a proposal; only tests, compatibility checks, security review, rollback and maintainer approval can qualify a core change.
5. **One owner per capability.** Sharing an interface does not transfer ownership of the implementation.
6. **Bounded trust.** Unknown foreign code remains inspect-only. Execution still requires a verified adapter, compatible runtime, explicit consent, granted capabilities and a valid resource budget.
7. **History is append-only.** A new record extends the chain; it does not rewrite previous outcomes.
8. **A stable trend is not a promotion.** A sequence of green task runs can justify a conformance RFC, never an automatic maturity upgrade.
9. **Failures are useful.** Failed and blocked work is recorded with the same care as success, without hiding or relabeling it.
10. **The archive serves future work.** It exists to make the next task better, not to create paperwork for its own sake.

## 4. The learning cycle

    ROUTE
      -> SELECT OWNER AND LANGUAGES
      -> IMPLEMENT IN THE OWNING REPOSITORY
      -> RUN CHECKS AND CAPTURE REAL RESULTS
      -> RECORD THE TASK EVENT
      -> VERIFY THE HISTORY CHAIN
      -> REFLECT ON REPEATED FAILURES / STABLE OBSERVATIONS
      -> FORM A REVIEWABLE IMPROVEMENT PROPOSAL
      -> APPLY THE EXISTING EVOLUTION GATE
      -> HUMAN REVIEW AND CONTROLLED PROMOTION

The cycle runs after every task, not merely at release time. The journal accumulates source/result fingerprints, selected languages, check outcomes, revision identity and concise observations. Its derived insights identify recurring failed checks and repeated successful evidence. They are prompts for investigation, not a self-modifying language engine.

### Reaper's coordinating role

Reaper owns the routing contract, the shared schemas, the canonical task journal and the cross-language review policy. It does not parse or execute all source languages itself. Each project contributes through its own local compiler, tests and adapter contracts. Where a task spans projects, the task records the actual peer repositories and exact evidence; the owning project still controls its source.

## 5. Durable task evidence

A task plan uses the existing vhs.task-language-plan.v1 schema and .vhs/tasks/<task-id>.json path. A completed task produces a reaper.task-result.v1 document:

    {
      "schema": "reaper.task-result.v1",
      "outcome": "passed",
      "revision": "<verified-commit-or-revision>",
      "checks": [
        {"id": "python-tests", "status": "passed", "command": "python -m unittest discover -s tests -v"},
        {"id": "native-ctest", "status": "passed", "command": "ctest --test-dir build --output-on-failure"}
      ],
      "observations": ["No compatibility regression was observed in the checked scope."]
    }

Outcome is passed, failed, partial or blocked. Check states are passed, failed, skipped or unknown. Only record checks actually run. Do not write credentials, tokens, private data or secrets in commands and observations. Prefer stable check IDs over machine-specific paths.

The journal is a versioned JSON envelope containing an ordered event list and a SHA-256 hash chain. Each event binds the task manifest and result bytes by SHA-256, stores the previous event hash, and hashes its canonical JSON body. The writer uses an OS-level lock and an atomic replacement so concurrent writers do not silently overwrite one another. Verification checks the event order, previous hashes, content hashes and final journal head.

Default storage is the tracked canonical .vhs/language-society/journal.v1.json. This makes the common memory reviewable and portable across contributors. Keep the journal free of sensitive material; it is project history, not a private scratchpad.

## 6. Commands

After installing the package in the active environment (python -m pip install -e .), record the task result:

    reaper-task-evolve record \
      --manifest .vhs/tasks/<task-id>.json \
      --result .reaper/task-results/<task-id>.json

Inspect and validate the durable history:

    reaper-task-evolve verify
    reaper-task-evolve summary

Equivalent module invocation is available before installing the console entry point:

    python -m reaper.task_evolution verify

A successful record appends one event and prints its sequence, hash and current learning insights. Summary reports the observed outcome totals, per-language run counts and recurring failed checks. A repeated failure becomes a review suggestion; a stable series becomes a possible conformance RFC. Neither action changes language source, adapter trust, compiler maturity or branch state.

## 7. Relationship to existing Reaper systems

- **VHS Language Fabric** remains the registry, adapter, workspace, IR and execution-supervision architecture.
- **Four-Language Federation v1** remains the authoritative source for Reaper / Pytyliki / VENTU / OPLAG ownership and interface maturity.
- **OmniCore** observes foreign source and produces proposal-only semantic evidence. The task journal adds execution and verification history; it does not replace OmniCore's source-ingestion memory.
- **C17 Evolution Gate** evaluates specification, implementation, positive/negative tests, fuzzing, differential evidence, compatibility, security, rollback, performance claims and human approval required before a core change is eligible for manual merge.
- **Lineage** tracks artifact provenance. Society events provide a task-level chain across revisions; they do not replace source-level lineage or execution traces.
- **Ynifed** may preserve accepted decisions and rationale, but the executable contract and canonical journal remain owned by Reaper.

## 8. Current implementation boundary

The first slice provides a portable Python CLI for validating task plans/results, writing an append-only hash-chained journal, verifying it, and deriving conservative insights from the latest 50 records. The native C17 evolution library adds a bounded rolling-history assessment for insufficient evidence, repeated failures, stable observations and regressions. The C assessment never mutates source or approves a merge.

Not claimed by v1:

- automatic interception of every IDE/editor action or every external agent run;
- automatic creation of test results when no runner supplied evidence;
- remote journal replication or a distributed consensus protocol;
- automatic source translation, parser synthesis, grammar editing or runtime code loading;
- production qualification of every foreign adapter or sandbox;
- automatic promotion, merge, release or change to any peer repository.

The repository's mandatory task instructions make the record step part of the engineering workflow. A task is recorded only after its actual result is known. The command cannot prove that an omitted test was run; the reviewer still checks the result document and CI evidence.

## 9. Rolling development horizon

1. **Task journal and event contract** — delivered in this vertical slice; positive, negative and integrity tests pass locally.
2. **CI journal validation** — run hash-chain verification in the standard Reaper verification pipeline.
3. **Result ingestion from CI** — produce task-result documents from real GitHub Actions jobs without copying secrets into the journal.
4. **Peer profile mirrors** — add the Society contract to Pytyliki, VentuSample and OPlague using their local ownership rules.
5. **Cross-repository task envelopes** — identify one task spanning more than one owner and verify source/result provenance across peers.
6. **OmniCore linkage** — connect task insights to source fingerprints and deterministic proposal IDs without merging the two memory schemas.
7. **Native/Python parity** — feed the same rolling evidence fixtures to C17 and Python policy implementations.
8. **Adapter conformance history** — record real positive, negative, malformed-input and resource-boundary outcomes per adapter.
9. **Review workflow** — open a tracked RFC from repeated evidence, with compatibility matrix, security review and rollback plan.
10. **Controlled federation promotion** — only after peer CI and human approval, advance one verified capability and preserve backward compatibility.

## 10. Acceptance

- python -m unittest tests.test_task_evolution -v validates append, hash-chain integrity, recurring failure insights, invalid manifests, contradictory results and overwrite protection.
- reaper-task-evolve verify validates the canonical journal.
- Native reaper-evolution-tests validates trend classification and confirms that stable observations do not auto-promote.
- The full make verify-all and GitHub Actions results remain the authoritative repository-wide gate; a local targeted test is not a substitute.
