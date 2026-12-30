# Portfolio Go-to-Market System Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox syntax.

**Goal:** Create and integrate a working product-discovery, commercial-information, CRM-ready and content-distribution foundation for all twelve active Ivan-VHS repositories.

**Architecture:** Each repository owns its product page and product-specific go-to-market material. A consistent, dependency-free HTML/CSS design and validator are repeated across repositories; existing Google Apps Script measurement workbooks are reused. GitHub Pages deployment is prepared behind the repository setting and default-branch merge gate.

**Tech Stack:** HTML5, CSS3, JSON-LD, Python 3 standard library, GitHub Actions, Markdown, CSV and the existing Google Apps Script workbook.

**Spec:** `docs/2027_PORTFOLIO_GO_TO_MARKET_SYSTEM.md`

## Global Constraints
- Preserve product truth and distinguish shipped, partial, prototype and future capabilities.
- Use Duck as the operating-system product name; DAK is the repository slug.
- Use Reaper as the programming language name.
- Do not invent domains, pricing, testimonials, customers, performance results, certifications or revenue.
- No personal contact information in tracked CRM templates.
- Do not introduce analytics scripts, tracking pixels, external fonts or external runtime dependencies.
- Preserve local/offline product operation and GitHub as the public source of truth.
- Work only on `growth/market-overhaul-2027`; do not merge or write to `main`.

## Review Focus
- Product pages with unsupported or overly broad claims must state the exact maturity boundary.
- Relative links and in-page anchors must resolve from the published `product-site/` path.
- Invalid/missing JSON-LD must fail validation.
- CRM CSV must remain pseudonymous and must not request contact data.
- Pages deploy must not run from the feature branch or publish until a default-branch merge and Pages configuration exist.

---

### Task 1: Portfolio master specification

**Files:**
- Create: `docs/2027_PORTFOLIO_GO_TO_MARKET_SYSTEM.md`
- Create: `docs/superpowers/plans/2026-12-30-portfolio-go-to-market.md`

- [ ] Record the twelve product-specific positioning and proof gates.
- [ ] Record public-site, CRM, deployment and measurement constraints.
- [ ] Review the scope against the previous twelve growth playbooks.

### Task 2: Product-site contract and failing validation tests

**Files:**
- Create: `marketing/tests/test_product_site.py`
- Create: `marketing/validate_product_site.py`

**Interfaces:**
- Validator CLI: `python marketing/validate_product_site.py`
- Validator must return exit code 0 only when the product page has one title, one meta description, one H1, valid JSON-LD, resolvable local anchors and non-empty image alt text; errors return non-zero.

- [ ] Write tests for missing title, missing description, duplicate H1, invalid JSON-LD, unresolved anchor and missing image alt.
- [ ] Run tests before implementation and confirm they fail for missing validator behavior.
- [ ] Implement the standard-library HTML validator.
- [ ] Run tests against a known-good fixture and malformed fixtures.

### Task 3: Product landing pages

**Files:**
- Create: `product-site/index.html` in each of the twelve repositories.

- [ ] Write twelve distinct product pages using real implementation facts from each README.
- [ ] Include search metadata, JSON-LD, clear conversion CTAs, status labels, audience/use cases, feature explanation, enterprise evaluation path and FAQ.
- [ ] Do not add fake canonical URLs, site maps, prices or image references.
- [ ] Run the validator on all twelve pages.

### Task 4: Product-specific market operating materials

**Files:**
- Create: `marketing/GO_TO_MARKET_SYSTEM.md` in each repository.
- Create: `marketing/crm/lead-import-template.csv` in each repository.

- [ ] Include enterprise one-page offer, sales qualification, demo script, objection handling, 90-day content calendar, SEO cluster, partner/community distribution and KPIs.
- [ ] Define CRM lifecycle and pseudonymous field schema; align it with the existing Google Apps Script workbook.
- [ ] Keep pricing as an evaluation/quote placeholder until authorized and validated.

### Task 5: Automated checks and publishing path

**Files:**
- Create: `.github/workflows/product-site.yml` in each repository.
- Modify: root `README.md` in each repository.

- [ ] Add pull-request validation for product-site HTML and local links.
- [ ] Add default-branch GitHub Pages deployment with least-privilege permissions.
- [ ] Document the one-time Pages setting and production-domain follow-up.
- [ ] Link the landing page source, go-to-market system and CRM template from each README.

### Task 6: Portfolio verification

- [ ] Check all twelve PRs and changed-file lists.
- [ ] Run the new validator on all page sources in a local fixture or CI.
- [ ] Confirm PR workflows are queued/completed and report exact states.
- [ ] Confirm no default-branch merge or live publication was performed.
