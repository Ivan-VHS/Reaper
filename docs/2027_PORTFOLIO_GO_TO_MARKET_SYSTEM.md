# Portfolio Go-to-Market System — 2027

## Purpose
Turn the twelve active Ivan-VHS repositories into discoverable, understandable and measurable product entries with a consistent public conversion path and a product-specific commercial story.

## Scope
Repositories: Reaper, Pytyliki, OPlague, VentuSample, DAK (public OS name: Duck), Kaskad, SAM, Kungen, Potreby, DIND, Noi and Builder-UPT.

Each repository receives:
1. A static, responsive, accessible public landing page in `product-site/index.html`.
2. A product-specific go-to-market playbook covering positioning, audience, competitor frame, honest package/pricing hypotheses, enterprise offer, SaaS fit, demo workflow, content distribution, SEO clusters, funnel metrics and proof gates.
3. A pseudonymous CRM import template that matches the existing Google Sheets Campaigns/CRM/Content/Reputation/Dashboard workbook.
4. A site quality validator and tests for page metadata, structured data, headings, internal anchors and missing assets.
5. A GitHub Pages workflow that validates on pull request and can deploy the static site from the default branch after Pages is configured to use GitHub Actions.
6. Root README links to the page and operating playbook.

## Portfolio positioning map
- Reaper: flow-first programming language and inspectable developer toolchain; current Python reference runtime and evolving native C17 work must remain distinct.
- Pytyliki: reproducible processor diagnostics and bounded hardware evidence for engineering teams.
- OPlague: Windows device and driver package evidence with controlled lifecycle operations; do not imply a qualified fleet deployment backend.
- VentuSample: native hip-hop sample creation, chopping and multitrack production; do not claim mature DAW feature parity.
- Duck (repository DAK): experimental x86_64 OS foundation, DABI64 and Mora; do not claim daily-driver or enterprise OS readiness.
- Kaskad: exact K3 finite base-1000 research corpus and reference implementation; distinguish definitions, conjectures, proofs and finite computational evidence.
- SAM: policy-first GitHub merge control, auditable eligibility and remote-state reconciliation; GitHub branch protection remains authoritative.
- Kungen: authored karate curriculum and instructor methodology; do not imply external accreditation or ancient lineage.
- Potreby: tactical fighting-game prototype around simultaneous eight-slot Hand/Foot/Guard plans; do not claim finished roster, online PvP or release readiness.
- DIND: provider-neutral video/animation production orchestration; plans, provider dispatch, media receipt and QC remain separate states.
- Noi: offline-first video review and look-development workstation; no hosted media service or default footage upload.
- Builder-UPT: local build orchestration with reviewed plans, explicit execution, receipts and artifact verification; not hosted CI or arbitrary-code sandboxing.

## Design and copy requirements
- Use the portfolio black/white/yellow design language with an editorial layout, strong type hierarchy, responsive cards, clear CTAs and reduced motion support.
- Use plain HTML/CSS and local assets only; no tracking pixels, third-party scripts, external font dependency or client-side personal-data collection.
- Every page has a unique title, concise meta description, one H1, Open Graph/Twitter metadata, valid JSON-LD, meaningful internal navigation and explicit current-product status.
- No fabricated customers, testimonials, review scores, market share, benchmark improvements, revenue, prices, certifications, adoption counts or guarantees.
- No canonical URL, sitemap, custom-domain URL or public sales email is invented. Add them only after a production hostname and owner are confirmed.
- Commercial tiers are labeled as current only where implemented; proposals remain marked future, pilot or evaluation.
- Local/offline products remain useful without registration. SaaS is proposed only where recurring hosted value is credible.
- No CRM template may contain personal contact data. Use pseudonymous lead IDs and explicit consent status; keep actual contact data in a separately approved CRM system.
- Existing Google Apps Script workbook remains the shared measurement foundation; do not fork another analytics workbook.

## CRM lifecycle
Visitor -> opted-in lead -> qualified evaluator -> pilot/evaluation -> active user/team -> customer/partner or closed-lost.
Store only lead ID, product, acquisition channel, UTM campaign, landing page, consent state/date, lifecycle stage, owner, next-action date, qualification reason and outcome. Never put emails, phone numbers, personal notes or sensitive data in the repository CSV or public spreadsheets.

## Publishing boundary
The workflow validates pages on pull requests. On push to the default branch it can deploy via GitHub Pages. The repository Pages setting must be configured for GitHub Actions; the production URL must be verified before adding canonicals/sitemaps or advertising a live URL. The current branch/PR is not a live website publication.

## Success measures
Use per-product activation events rather than vanity metrics:
- Reaper: first successful check/run and repeat example use.
- Pytyliki: first reproducible report export.
- OPlague: first valid package/device evidence report.
- VentuSample: first generated/imported sample and successful WAV export.
- Duck: reproducible build/contract test or documented boot evidence.
- Kaskad: reproducible calculation and independent technical review/citation.
- SAM: first policy evaluation and reconciled merge-state record.
- Kungen: handbook completion, instructor feedback and lesson reuse.
- Potreby: first completed tactical round and repeat playtest session.
- DIND: first valid scene/shot plan and verified media/QC receipt.
- Noi: first clip opened and completed review workflow.
- Builder-UPT: first approved build and verified package.
Track search impressions/clicks, CTA clicks, first activation, repeat use, qualified evaluation requests, response time and attributable commercial outcomes separately. Do not infer sales from stars, downloads or traffic.

## Rollout
1. Build and validate the twelve pages and their product-specific operating materials.
2. Add repository-local site validation and Pages workflows.
3. Update each README with the public product-site source, go-to-market playbook and CRM template.
4. Review PR checks and correct any failures.
5. After merge and Pages configuration, verify each published URL and only then configure canonical metadata/Search Console.
