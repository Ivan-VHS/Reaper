# Reaper — search visibility, growth and reputation playbook

**Scope:** public product discovery, developer onboarding, support reputation and evidence-based growth. This guide does not claim that traffic, conversion or revenue has already increased.

## Product and audience
Flow-first programming language and toolchain with a Python reference runtime, explicit modules, developer tools and an evolving native C17 implementation.

**Audience:** Reaper language users, compiler and runtime engineers, application developers, editor/tooling integrators and technical evaluators.

**Search intent:** learn Reaper syntax, install the reference runtime, run and check .rpr programs, understand module boundaries and compare implemented backend capabilities.

**Topic cluster:** Reaper programming language; flow-first language; Python reference runtime; C17 native language tooling; Reaper diagnostics and modules.

**Positioning guardrail:** Describe the Python reference runtime as the primary executable implementation. Label native C17 work as evolving; do not imply full native compiler parity, self-hosting or universal AOT support.

## SEO and Google visibility
- Keep `README.md`, `LANGUAGE.md`, the quick-start guides and the public `site/index.html` consistent in naming, installation steps, runtime requirements and capability status.
- Build content around real developer tasks: create a first .rpr program, run `--check`, understand module imports, interpret diagnostics, configure editors and compare backend maturity.
- Add a technical example or tested guide only when it reproduces against the current branch. Include version, prerequisites, command, expected output and known limitations.
- Give each public page a unique descriptive title and summary; use semantic headings, one clear H1, useful internal links, accessible code examples and meaningful alt text for diagrams.
- Preserve Open Graph/Twitter previews that match the visible page. Add structured data only for facts actually shown. Do not invent performance claims, adoption counts, certification, reviews or paid plans.
- Set canonical URLs and generate a sitemap only after the production hostname, base path, redirects and deployment ownership are confirmed. Then verify the property and sitemap in Google Search Console.
- Monitor impressions, clicks, query intent, CTR, indexed pages and the canonical selected by Google; do not promise rankings or indexing.

## Search bots and index boundaries
Allow legitimate crawlers on public documentation, tutorials and release notes. Keep development dashboards, preview editors, API consoles, internal build reports, test fixtures and private artifacts out of the public index. Use page-level `noindex` for an accidentally hosted private surface; `robots.txt` is a crawl policy, not a reliable de-indexing control. Keep render-critical CSS and JS crawlable.

## AMP
AMP is not required for a programming language site and is not a ranking shortcut. Keep interactive playgrounds and editor surfaces on the canonical implementation. Consider AMP only for a future editorial tutorial if there is a genuine delivery need, equivalent content/actions and a maintained canonical relationship.

## SERM and developer trust
Treat GitHub issues, discussions, release notes, changelog entries and verified bug reports as the public record. For a reported defect, publish a reproducible example, affected version, expected/actual behavior, workaround and linked fix or test. Correct inaccurate claims about the runtime and backend maturity. Do not fabricate testimonials, benchmarks, reviews or community activity.

## SMM and technical distribution
Share actual language examples, diagnostics walkthroughs, editor integration demos, release changes and reproducible engineering notes. Adapt one verified release into a short demo, a code sample, a technical discussion and a community post. Link to the specific guide or release and tag campaign URLs with consistent UTM parameters. Avoid mass posting and unsolicited promotion.

## CRM and contributor lifecycle
Do not require an account to read documentation or run the local runtime. Capture contact details only for explicit opt-in workflows such as release announcements, beta access, support or collaboration. Use a pseudonymous lead ID in the workbook; keep email and other contact details in an approved system with purpose limitation, consent, access controls and retention rules.

## ROI and useful KPIs
For an open language/toolchain, track successful first runs, repeat use, documentation task completion, qualified contributors, issue resolution time and support burden alongside any attributable revenue.
- CTR = clicks / impressions.
- Activation rate = successful first runs / eligible onboarding sessions.
- Lead rate = opted-in leads / relevant sessions.
- CAC = attributable marketing and sales cost / new customers.
- ROAS = attributed revenue / ad spend.
- ROI = (attributed gross profit − attributable campaign cost) / attributable campaign cost.
Do not equate stars, clones or downloads with active adoption or revenue. Define an attribution window and report unknown attribution honestly.

## Google Sheets workbook
Copy `growth/google_sheets_dashboard.gs` into **Extensions → Apps Script** in a new Google Sheet and run `setupGrowthWorkbook()`. It creates Campaigns, CRM, Reputation, Content and Dashboard tabs with CTR, lead-rate, CAC, ROAS and gross-profit ROI formulas. It only uses the active spreadsheet and does not transmit data to an external service. Use consistent `utm_source`, `utm_medium`, `utm_campaign` and optional `utm_content` values. Keep credentials and personal contact data out of the workbook.

## Audit and rollout
Run `python growth/search_visibility_audit.py` from the repository root; use `--strict` in a release check. Confirm live canonicals and sitemap only after the production URL is known.

1. Validate claims and onboarding instructions against the actual runtime.
2. Improve the public entry page and publish a tested language tutorial.
3. Verify domain ownership, canonical URLs, sitemap and Search Console.
4. Distribute an evidence-led release/demo and tag campaign links.
5. Review onboarding and support friction monthly before increasing promotional spend.

**Primary conversion:** A developer follows the quick start, checks a .rpr file, runs a small program and consults diagnostics or a reproducible issue.
