# REPO-LANG-SYMBIOSIS v1 Implementation Plan

> **For agentic workers:** Execute this plan task-by-task. Each change is a small, reviewable contract or configuration update.

**Goal:** Establish a truthful, versioned reciprocal language/repository contract across the ten connected Ivan-VHS repositories.

**Architecture:** Extend VHS Language Fabric with a portfolio graph of explicit directed contracts and one local profile per repository. Reaper remains the control-language coordinator, Pytyliki remains the native-mechanism owner, and domain languages and documentation-only repositories retain their own scope.

**Tech Stack:** JSON Schema 2020-12, JSON manifests, GitHub Actions and jq.

**Spec:** docs/REPO_LANGUAGE_SYMBIOSIS_V1.md

## Global Constraints

- Do not merge independent language grammars or force all repositories into all-to-all synchronization.
- Do not enable live runtime grammar mutation or arbitrary dynamic code registration.
- Keep unknown adapters inspect-only and require versioned contracts, explicit effects and conformance evidence.
- Preserve local language owners, public interfaces, ABIs, formats, source provenance and domain semantics.
- Keep Duck OS naming distinct from the repository identifier Ivan-VHS/DAK.
- Preserve Kaskad mathematical claims, Kungen documentation scope, MEMENTO RIFT data semantics, SAM's single canonical policy and Ynifed's six-repository YNI v1 graph.
- Do not promote partial, specified-only or source-pinned integrations without tests.

## Review Focus

- Stale peer profiles or missing repository identities must fail the scheduled portfolio check.
- A provider/consumer mismatch must fail validation rather than create a one-sided interface.
- A specified-only or source-pinned edge must never be interpreted as executable.
- New grammar proposals must not mutate the active runtime or enable implicit native loading.
- Documentation-only repositories must remain valid with no executable language surface.

---

### Task 1: Central registry and schema

**Files:**
- Create: .vhs/repo-language-symbiosis.portfolio.v1.json
- Create: schemas/repo-language-symbiosis.v1.schema.json

**Interfaces:** The central registry defines ten repositories and explicit contract IDs. Local profiles reference those exact IDs.

- [ ] Define repository records with scoped language/domain surfaces.
- [ ] Define only evidence-backed directed interfaces and explicit promotion gates.
- [ ] Validate JSON syntax; reject duplicate contract identifiers and unknown endpoints.

### Task 2: Reaper local profile and documentation

**Files:**
- Create: .vhs/repo-language-symbiosis.v1.json
- Create: docs/REPO_LANGUAGE_SYMBIOSIS_V1.md
- Create: docs/superpowers/plans/2026-12-13-repo-language-symbiosis.md
- Modify: docs/README.md

- [ ] Record Reaper's provides/consumes contract IDs.
- [ ] Document mutual enrichment as staged source-controlled evolution, not live grammar mutation.
- [ ] Link the standard from the Reaper documentation index.

### Task 3: Peer repository profiles

**Files:** Create .vhs/repo-language-symbiosis.v1.json in Pytyliki, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO, SAM and Kungen.

- [ ] Record each repository's true role, workstream, owned surfaces, interfaces and preservation rules.
- [ ] Keep Kungen valid with a documentation-only surface and no runtime dependency.
- [ ] Keep local DSLs distinct and preserve the existing six-repository YNI graph and four-language compiler federation.

### Task 4: CI contract gates

**Files:**
- Create: .github/workflows/repo-language-symbiosis-contract.yml

- [ ] Validate the central registry and Reaper local profile on pull requests and main updates.
- [ ] Provide a scheduled/manual check that downloads peer profiles from default branches and compares provider/consumer declarations with the central registry.
- [ ] Require schema validation, repository identity, known contract IDs and symmetric edge declarations.

### Task 5: Review and delivery

- [ ] Confirm exactly ten repository profiles are registered and no unowned all-to-all edges exist.
- [ ] Confirm every status matches the inspected source evidence.
- [ ] Open topic-branch pull requests; do not merge or push directly to main.
- [ ] Report all branch names, PR URLs and verification actually performed.
