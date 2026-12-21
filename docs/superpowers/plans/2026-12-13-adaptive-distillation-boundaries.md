# Adaptive Distillation and Domain Boundaries Implementation Plan

> **For agentic workers:** Execute repository-by-repository. Keep every repository on its own branch and open a reviewable pull request; do not merge or write directly to `main`.

**Goal:** Establish one canonical owner per product domain across the ten accessible repositories and prevent undocumented, all-to-all dependencies and duplicated implementations.

**Architecture:** Reaper stores the normative ADP policy and machine-readable ownership catalogue. Each repository stores one small local boundary map and points its agent instructions to the canonical standard. Ynifed continues to own YNI graph semantics and the existing six-member/30-edge federation; this plan does not expand that graph.

**Tech Stack:** Markdown policy docs, JSON registry, JSON Schema 2020-12, GitHub branches and pull requests.

**Spec:** [`docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md`](../ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md)

## Global Constraints

- One canonical owner per domain artifact.
- Default repository relationship is `none`.
- No direct peer source-tree copying or undocumented runtime dependency.
- No shared mutable databases across repository boundaries.
- Kaskad mathematical definitions and truth-status records remain authoritative in Kaskad.
- Audio-domain implementation remains exclusively in VentuSample.
- Duck OS owns the MORA shell/session/compositor.
- SAM owns automated GitHub fleet auto-merge side effects.
- The six-member YNI manifest and thirty directed non-self pairs remain unchanged.
- All changes are documentation/governance-only; no runtime modules are moved or deleted in this adoption.

## Review Focus

- A listed flow may be only specified or evidence-only; consumers must not mistake it for a runtime dependency.
- Repository names and local boundary docs can drift; every local row must match the canonical registry.
- The current YNI graph may be incorrectly expanded because the ADP catalogue has ten projects.
- Existing duplicated directories may contain live assets; this change must not delete them.
- The Duck OS repository slug is a hosting identifier; the operating-system name in prose remains Duck.

---

### Task 1: Canonical policy and registry

**Files:**
- Create: `docs/ADAPTIVE_DISTILLATION_AND_DOMAIN_OWNERSHIP_V1.md`
- Create: `.vhs/adaptive-distillation-ownership.v1.json`
- Create: `schemas/adaptive-distillation-ownership.v1.schema.json`

- [ ] Add normative ownership, default-deny, single-writer, contract, directory and exception rules.
- [ ] Add ten repository ownership rows and explicit sparse permitted flows.
- [ ] Validate JSON syntax, ten unique repository IDs, ten unique repository paths, unique flow IDs and schema-required fields.
- [ ] Confirm no YNI membership or edge count changes are proposed.

### Task 2: Local boundary maps

**Files:**
- Create: `docs/REPOSITORY_BOUNDARIES_ADP_V1.md` in each of the ten repositories.

- [ ] Record the local repository's owned domain.
- [ ] Record what the repository explicitly does not own.
- [ ] Record only approved inbound/outbound contracts.
- [ ] State local prohibitions and the default-deny rule.
- [ ] Link to the canonical Reaper policy and Ynifed manifest authority.

### Task 3: Enforcement hooks

**Files:**
- Modify: `AGENTS.md` in each repository with existing agent rules.
- Create: `AGENTS.md` for SAM and Kungen.
- Modify: `docs/LANGUAGE_WORK_ROUTER_V1.md` in Reaper with a narrow link to ADP.

- [ ] Preserve existing repository-specific instructions and append ADP enforcement.
- [ ] Do not broaden the language router into a general dependency graph.
- [ ] Keep Kungen outside the runtime federation by default.

### Task 4: Reviewable delivery

- [ ] Open one PR per repository from `adp/domain-boundaries-20261213`.
- [ ] Keep PRs unmerged pending owner review and confirmation.
- [ ] Report exact commit/PR URLs and any failed writes.
- [ ] Do not claim code-level audits or test/build success; this adoption is a governance layer only.

## Acceptance

- One canonical policy document and one registry exist in Reaper.
- Ten local boundary documents match the ten registry entries.
- Eight existing AGENTS files link the new boundary rules; SAM and Kungen have new domain-specific AGENTS files.
- The Reaper language router links to ADP without changing its five-language/project scope.
- No source code, YNI manifest, runtime graph, or existing project directories are changed.
