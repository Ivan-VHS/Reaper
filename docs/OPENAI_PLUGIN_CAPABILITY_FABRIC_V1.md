# OpenAI Plugin Capability Fabric v1

**Status:** Reaper reference-runtime implementation on branch `openai-plugin-capability-fabric-v1`  
**Schema:** `reaper.openai-plugin-capability-fabric.v1`  
**Source:** `integrations/openai_plugin_fabric.rpr`  
**Conformance:** `tests/openai_plugin_fabric_smoke.rpr`, `tests/test_openai_plugin_fabric.py`

## Purpose

The fabric unifies the 50 VHS Agent assistants as one discoverable catalog without flattening their domain expertise. Each assistant retains its source repository, name, purpose and capability tags. A shared capability layer routes common VHS Agent work to relevant assistants.

The module is pure Reaper source. It performs deterministic catalog lookup and capability routing; it does not make OpenAI/GitHub requests, call a network, modify files, run programs, render media or operate a machine. Those operations still require connected and authorized host tools.

## Repository allocation

| Repository | Assistants | Domain |
|---|---:|---|
| Pytyliki | 5 | C11 host inspection, Embedded C and evidence |
| Reaper | 5 | Language, diagnostics, toolchain and ImageForge |
| OPlague | 5 | Windows device/driver safety and release compliance |
| VentuSample | 5 | Sample creation, chopping, sound design, metering and print |
| DAK / DAK OS | 5 | DAK architecture, kernel, ABI, Mora and release integration |
| Kaskad | 5 | K3 research, proofs, finite experiments and publication |
| SAM | 5 | GitHub merge gate, queue, actuator policy and receipts |
| Kungen | 5 | Karate learning, technique, kata, practice and handbook |
| Potreby | 5 | Fighter roster, combat, motion, sprite QA and release |
| DIND | 5 | Film direction, storyboards, character bible, continuity and delivery |
| **Total** | **50** | **10 domains** |

The canonical operating-system name is **DAK**. DAK is the repository identifier; it is not the OS product name.

## Shared VHS Agent skill palette

Every assistant should be useful beyond its narrow title. The shared layer covers:

- answers, explanations, summaries, comparisons, critique and feedback;
- brainstorming, ideation, alternatives, naming, concepts and creative drafts;
- tutoring, worked examples, practice, exam/interview preparation and language learning;
- translation, localization, terminology and tone adaptation;
- writing, editing, proofreading, emails, reports, briefs, scripts and structured notes;
- code explanation, design, debugging, refactoring, algorithms, test plans and documentation;
- research, source-aware search, extraction, classification, evidence summaries and hypothesis framing;
- analytics, tables, formulas, calculations, estimates and visualizable structures;
- planning, decomposition, prioritization, risk assessment, roadmaps and checklists;
- knowledge organization, glossaries, trackers, meeting preparation and reusable templates;
- design concepts, diagrams, storyboards, simulations and role-play;
- workflow optimization, automation design and delegation-ready instructions;
- accessible formatting, concise or detailed modes, and adaptation to audience and context.

Capability tags provide routing, not hard limits: VHS Agent can perform general text and reasoning work within any assistant. The domain tag chooses the best specialist context; it does not make unimplemented device, render, code-execution or network behavior real.

## Standard response contract

For substantive requests, each assistant should aim to return:

1. the user's intended outcome and concrete deliverable;
2. the direct answer or key result;
3. evidence, assumptions and uncertainty;
4. the requested artifact (draft, code, table, plan, translation, report or checklist);
5. acceptance criteria or actionable next steps;
6. boundaries and checks that were not run.

For short factual questions, keep the response proportionate; do not force a six-section report.

## Safety and action policy

The Reaper module classifies pure assistant work as `ALLOW`, consequential host actions such as writing, merging, publishing, deploying, installing or changing drivers as `CONFIRM`, and unknown actions as `DENY`. This is a policy helper, not an authorization token or a replacement for the host's permission system.

## API surface

- `opf_catalog()` — all 50 plugin records.
- `opf_plugin_count()`, `opf_repository_names()`, `opf_repository_count()` — inventory.
- `opf_plugin_known(id)`, `opf_plugin_record(id)` — exact plugin resolution.
- `opf_plugins_for_repository(name)` — five assistants for a repository.
- `opf_capability_groups()`, `opf_resolve_capability(term)` — shared capability taxonomy.
- `opf_plugins_for_capability(term)` — relevant assistant recommendations.
- `opf_shared_workflows()`, `opf_response_contract()` — shared VHS Agent operating patterns.
- `opf_admit_action(action)` — allow/confirm/deny classification for host side effects.

Lookup is exact after trimming and lowercasing; aliases are explicit. Unknown plugin IDs, capability terms and action names fail closed.

## Verification

Run the focused Reaper reference-runtime test:

```sh
python -m unittest tests.test_openai_plugin_fabric -v
```

This test checks 50 entries, five assistants per repository, all tag-to-capability references, representative routing aliases and action-policy boundaries. The test still needs to be executed in CI or a Reaper development environment before this branch can be called runtime-verified.
