# Reaper Application Forge v1

**Contract:** `reaper.application-forge.* / v1`  
**Runtime:** Reaper Python reference application suite, callable through the `.rpr` `app_run` front-end  
**Mode:** local-first, offline, deterministic, no implicit host effects  
**Maturity:** bounded analysis/planning/scaffolding service; not an autonomous arbitrary-code writer or proof of product completeness.

## Purpose

Application Forge is the requirement-to-evidence engineering service for Reaper-governed applications, including DAK ANTHEM application workbenches. It converts a structured project request into:

1. normalized requirements with stable IDs and explicit acceptance criteria;
2. a dependency graph with cycle rejection and deterministic topological order;
3. a gap report comparing each requirement with contract/source/test/documentation artifacts and current-commit verification records;
4. a repair DAG that distinguishes scaffoldable assets, registered bounded adapters, missing domain engines, runner work and independent review;
5. a bounded project scaffold (manifest, normalized requirements, requirements documentation, acceptance matrix, repair plan and eligible adapter wrappers).

The five domain identifiers `publish`, `visual`, `audio`, `motion` and `foundry` align with the Reaper offline content-suite taxonomy. The `audio` row is an ownership/catalogue classification, not a Reaper implementation claim; VentuSample owns audio generation and DSP. The versioned `offline_content_catalog.v1.json` contains 50 source-tool profiles and 200 capability statements derived from the user-supplied Autarky encyclopedia, including separate Blender 3D and Grease Pencil profiles and an Audacity effects-stack profile. Application Forge records this catalog's SHA-256 in every decomposition result and preserves source-tool/feature IDs in downstream requirements.

## Request and operations

The JSON entry point is `reaper.apps.run_app("application_forge", payload)`:

- `catalog`: list domain ownership, registered bounded Content Foundry recipes and the full offline-source functional catalog.
- `decompose`: convert all or selected source-tool profiles in a domain into stable feature requirements, each linked to its source tool and capability ID; returns a follow-on `analyze` request.
- `analyze`: validate the project/requirements/inventory and return missing implementation and evidence components.
- `plan`: produce a deterministic repair DAG and topological execution order.
- `scaffold`: return project manifest, requirements, docs, acceptance matrix, repair plan and adapters for registered recipes only.

Each requirement has a stable ID, title, description, optional registered `capability_id`, optional `source_tool_id` / `source_feature_id`, acceptance criteria, dependencies, priority, target scope and required evidence. The minimum gate cannot be weakened by input: every requirement needs contract, source, test and documentation artifacts plus current-commit test, build and security checks. Every required check must cover every applicable target.

## Evidence semantics

An inventory artifact is a caller-reported relative path, kind, requirement mapping and optional SHA-256 digest. A check is eligible only when it reports `passed`, names the current head commit, names an applicable target and is linked to the requirement. Stale checks, failed checks and missing target coverage do not count.

**Trust boundary:** this reference service does not read project files, recompute their hashes, execute tests, inspect CI or verify an attestation signature. Its output therefore uses `caller-reported-unattested` evidence and never sets an `implemented` maturity or a release decision. A complete evidence matrix becomes only `candidate-for-independent-review`. A trusted DAK/Reaper workspace scanner and CI attestation verifier are required before any evidence can be promoted to verified/implemented.

## Generation and repair behavior

Scaffolding returns file contents and SHA-256 hashes in memory; it never writes files. Every new scaffold includes an initially empty `.reaper/application-forge-evidence.json` map defined by `schemas/reaper.application-forge-evidence.v1.schema.json`. As features are implemented, link each contract/source/test/docs artifact to its stable requirement ID. Add check records with exact commit SHA and every applicable target; DAK's local scanner recomputes the file digests but does not attest the claimed check outcomes. The receiving host must validate paths under a user-selected workspace root, reject symlink/path traversal and reserved locations, show a review diff, and ask for explicit approval before any write.

The generator emits `.rpr` adapters only for task-level operations already implemented in Reaper Content Foundry: font CSS/coverage manifests, Markdown and CSV serialization, primitive SVG, procedural PNG, FFmpeg argument plans, read-only local-tool inventory and local neural invocation plans. Audio is recognized as a separate content domain whose canonical owner is VentuSample; Application Forge may preserve audio requirements in its plans, but it registers no local audio renderer or WAV-generation adapter. Its owner-aware route is metadata only and does not itself dispatch. A separate `RPR-FED-005 / ventusample.audio` backend path exists with specified maturity and a narrow tested path; it is governed independently and does not transfer audio implementation ownership to Reaper. These adapters do not replace FontForge, LibreOffice, Scribus, GIMP, Krita, Blender, CAD systems, a DAW, an NLE, local model inference, a password vault or an encrypted-volume implementation.

If a feature has no registered executable recipe, the plan requests a real domain engine or a separately qualified generator. It does not create a fake success function, no-op source file, placeholder codec or untested stub. If its description or acceptance criteria are missing, implementation is explicitly deferred.

## Reaper and DAK responsibilities

- **Reaper language/toolchain:** canonical source semantics, `.rpr` entry point, typed request/result contracts, deterministic planning, bounded reference services and language conformance.
- **DAK ANTHEM host:** user-selected workspace, native project UI, local file scanning, confined/transactional writes, user consent, capability enforcement, durable job state, process/tool execution, OS services and signed CI/build provenance.
- **Domain engines:** real format readers/writers, DSP/audio-device integration, image/RAW/CAD/video engines and other computationally heavy components, each with a feature-level acceptance corpus and licensing review.

A Reaper manifest or `.rpr` program cannot grant DAK capabilities. OS, filesystem, process, device, container, encryption-key and network effects stay behind explicit host adapters and permissions.

## Current limits and next increments

Implemented in this bounded increment: requirement validation, dependency-cycle detection, evidence-gap classification, current-commit/target check matching, deterministic repair DAG, bounded scaffold generation and adapters over existing Content Foundry tasks.

Not implemented here: local repository scanning, hash recomputation, signed attestations, arbitrary domain-specific source generation, build/test execution, autonomous repair application, transactional DAK writes, a native DAK GUI or full feature parity across the content suite. The audio row remains VentuSample-owned and is not implemented by Reaper.

Next increments:

1. **Workspace inventory adapter:** combine Reaper source analyzers with DAK's explicit workspace-root capability; collect files, manifests, tests, CI configuration and current Git state; recompute hashes locally.
2. **Attestation verifier:** accept CI records tied to exact commit, workflow identity, target and artifact digests; preserve runner provenance and revocation.
3. **PlanIR adapter:** bridge the repair DAG to existing `Prossee`/`Dropaul` planning without duplicating schedulers; retain preconditions, postconditions, budgets, cancellation and audit.
4. **Generation providers:** connect approved local model/template providers behind deterministic interfaces, output sandboxing, policy checks and compiler/test gates; no remote API is assumed.
5. **DAK workbench:** present requirements, gaps, repair plan, file diffs and approval gates in the native application shell; stage approved writes transactionally.
6. **Content-suite vertical slices:** route audio implementation to VentuSample; implement other features only within their named canonical owners and prove one feature at a time against documented workflows, formats and target-specific acceptance fixtures. No suite-wide parity claim before all required owner-specific features pass.

## Verification

```sh
python -m unittest tests.test_application_forge -v
python -m unittest tests.test_apps -v
python -m unittest discover -s tests -v
python -m reaper --check examples/apps/application_forge.rpr
```

The dedicated CI workflow runs the wrapper against the reference tree-walk runtime and bytecode VM. A passing contract catalog or scaffold test is not feature-parity evidence.


## Source-catalog decomposition

To derive requirements for every visual tool profile in the supplied encyclopedia:

```json
{
  "task": "decompose",
  "project": {
    "id": "visual-suite",
    "name": "Offline Visual Suite",
    "domain": "visual",
    "version": "0.1.0",
    "targets": ["windows-x86_64", "linux-x86_64"]
  }
}
```

Set `source_tool_ids` to a unique subset to focus the request. When omitted, every profile in the selected domain is expanded. Each capability becomes one requirement with a stable `tool-id.feature-id`, acceptance starter set, source provenance, and a ready-to-submit follow-on `analyze` request. The initial acceptance statements are scaffolding: each feature still needs product-specific fixtures, file-format conformance tests, interaction tests and a parity decision before implementation can be certified.

The catalog is a functional target map, not a dependency recommendation list. Licensing, edition availability, supported file formats and platform compatibility require independent review; no upstream code, assets, installers, model weights or proprietary content are copied. The JetBrains row intentionally preserves the source document's grouped entry while requiring edition/licensing verification for each IDE.


## DAK local workspace scanning

The DAK host can scan a project without network access using `dakos reaper forge --input request.json --workspace-root ./project`. It reads the local Git HEAD and the workspace evidence map, rejects symlinks and unsafe paths, and recomputes SHA-256 for every listed artifact before replacing any caller-provided inventory. The scanner returns an empty inventory when the evidence map is absent rather than inferring completeness from filenames.

The scanner can verify file existence, paths and hashes. Check records remain caller-reported metadata; signed runner identity, GitHub Actions attestation verification and revocation are separate trust services. A successful inventory analysis is never release certification by itself.
