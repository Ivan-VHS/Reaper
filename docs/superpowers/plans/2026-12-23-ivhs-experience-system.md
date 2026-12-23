# IVHS Portfolio Experience System Implementation Plan

> **For agentic workers:** This plan is implemented through isolated repository branches and reviewable pull requests. Tasks use checkbox syntax for tracking.

**Goal:** Align the accessible Ivan-VHS repositories around one modern design and documentation grammar while preserving each product's identity, behavior and release boundaries.

**Architecture:** Reaper owns the canonical cross-portfolio design system. Each repository gets a short local experience profile that maps the shared tokens and component grammar to its own product. README entry points link to both; no shared runtime package or application refactor is introduced in this documentation-first pass.

**Tech Stack:** Markdown documentation; GitHub branches and pull requests; existing project UI toolkits and build/test workflows remain unchanged.

**Spec:** docs/IVHS_DESIGN_SYSTEM_2027.md

## Global Constraints

- Shared direction: Noir × Signal Yellow × Editorial Tech.
- Base spacing: 4 px; preferred steps 4, 8, 12, 16, 24, 32 and 48 px.
- Common interaction targets: 40 logical px for frequent desktop actions and 44 px minimum where practical for touch.
- Reduced motion must be respected; normal UI transitions are 120–180 ms and must not gate functionality.
- The OS is named Duck in user-facing copy; the existing DAK repository slug and stable technical identifiers remain compatibility locators only.
- Reaper retains its exact product spelling.
- Preserve OPlague's product-local palette, KUNGEN QUIET PRISM, all product semantics, all existing tests and the ownership of audio functionality by VentuSample.
- Do not change application behavior, dependencies, ABI, release configuration or security policy in this documentation-only pass.

## Review Focus

- A keyboard-only user must be able to identify active, disabled, error and pending states without color alone.
- A narrow or high-DPI viewport must retain readable controls and non-overlapping primary navigation.
- Measurement values, waveform levels, code syntax and proof/evidence status must not be recolored as decorative brand accents.
- Historical OS identifiers and filesystem/API paths must remain compatible while user-facing naming changes to Duck.
- Existing product-local palette contracts must not be silently overridden by the shared token reference.

---

### Task 1: Publish the canonical design authority

**Files:**
- Create: docs/IVHS_DESIGN_SYSTEM_2027.md
- Create: docs/superpowers/plans/2026-12-23-ivhs-experience-system.md

- [x] **Step 1:** Define shared tokens, component grammar, accessibility, motion, product profiles and adoption governance.
- [x] **Step 2:** Record explicit anti-goals: no forced visual cloning, runtime library, framework migration or code/ABI rewrite.

### Task 2: Add local product experience profiles

**Files:**
- Create: docs/IVHS_EXPERIENCE_PROFILE.md in each accessible repository.

- [ ] **Step 1:** Map each product's core task, layout, accent rules and non-negotiable domain semantics.
- [ ] **Step 2:** Link every profile to the canonical design system and existing local identity specifications.

### Task 3: Integrate the standard into product entry points

**Files:**
- Modify: each repository's README.md.
- Modify: Reaper's docs/PRODUCT_NAMING_STANDARD.md and docs/IVAN_VHS_PORTFOLIO_INDEX.md.
- Modify: Duck repository's README.md and docs/DAK_PRODUCT_IDENTITY_V1.md.

- [ ] **Step 1:** Add clear links to the shared design authority and local experience profile near the README title.
- [ ] **Step 2:** Align user-visible OS naming with Duck while leaving technical compatibility identifiers and the repository slug intact.
- [ ] **Step 3:** Preserve accurate implementation and release-status statements.

### Task 4: Validate and prepare review

- [ ] **Step 1:** Check that all eight available repositories have the profile and README links.
- [ ] **Step 2:** Check all internal and cross-repository links, headings, naming and product-specific exceptions.
- [ ] **Step 3:** Inspect every branch diff against the untouched main branch and open one reviewable PR per repository.
- [ ] **Step 4:** Report PRs and CI state without claiming checks have passed before GitHub reports their results.
