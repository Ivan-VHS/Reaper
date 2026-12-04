# Product Portfolio Backend v1

## Purpose

The Product Portfolio Backend turns the repository ecosystem's existing project-quality and market-development records into an executable, evidence-driven portfolio view.

It is designed to make projects more complete and valuable: identify missing product controls, expose unfinished quality and delivery work, decompose declared project areas, connect real capabilities to audiences, and show the next engineering or commercialization action.

The backend does **not** create artificial costs, invent customer demand, assign unsupported valuations, publish arbitrary prices, or claim that a planned feature is implemented.

## Architecture

1. **Reaper domain engine** — \`backend/product_portfolio.v1.rpr\` owns scoring, gap classification, stage selection, proposed offer eligibility and cost-derived pricing math.
2. **Python host adapter** — \`reaper/portfolio_backend.py\` performs bounded local manifest discovery, normalization, JSON serialization and loopback HTTP transport. It does not execute inspected repository code.
3. **Project evidence** — each repository remains the source of truth for its own \`quality-commercial.v1.json\`, \`market-development.v1.json\`, \`project-hierarchy.v1.json\` and \`project-contract.json\`.
4. **Federation** — workspace discovery can inspect repositories checked out side-by-side or under common \`projects/\`, \`ecosystem/\`, \`federation/\` and \`repositories/\` directories.

Business policy is not duplicated in Python. The adapter passes normalized rows into Reaper and converts the result into the public report shape.

## CLI

From the Reaper repository:

\`\`\`sh
python -m reaper portfolio report --workspace /path/to/ivan-vhs-workspace
python -m reaper portfolio project ventusample --workspace /path/to/ivan-vhs-workspace
python -m reaper portfolio target-price --unit-cost 12.50 --gross-margin 0.60
python -m reaper portfolio unit-economics --unit-cost 12.50 --fixed-costs 800 --quantity 100 --selling-price 35 --channel-fee-rate 0.08
python -m reaper portfolio serve --workspace /path/to/ivan-vhs-workspace --host 127.0.0.1 --port 8765
\`\`\`

Installed console entry point:

\`\`\`sh
reaper-portfolio report --workspace /path/to/ivan-vhs-workspace
\`\`\`

## HTTP API

Response schemas:
- `schemas/product-portfolio-report.v1.schema.json`
- `schemas/product-unit-economics.v1.schema.json`

The server binds only to a loopback address. It does not listen on LAN or public interfaces.

| Method | Path | Purpose |
|---|---|---|
| GET | \`/health\` | Process health |
| GET | \`/v1/health\` | Versioned process health |
| GET | \`/v1/portfolio\` | Complete evidence-based portfolio report |
| GET | \`/v1/projects\` | Project summaries and portfolio summary |
| GET | \`/v1/projects/{id}\` | One project's assessment |
| POST | \`/v1/economics/target-price\` | Cost floor from supplied unit cost and target gross margin |

The target-price endpoint accepts a JSON object:

\`\`\`json
{
  "unit_cost": 12.5,
  "target_gross_margin": 0.6
}
\`\`\`



The unit-economics endpoint accepts a one-period scenario:

```json
{
  "unit_cost": 12.5,
  "fixed_costs": 800,
  "quantity": 100,
  "selling_price": 35,
  "channel_fee_rate": 0.08
}
```

It calculates direct gross margin, channel-adjusted contribution margin, projected revenue, variable cost, channel fees, contribution before fixed costs, operating result before tax and the exact break-even quantity when contribution is positive. It does not round the break-even quantity to a whole saleable unit. This is scenario arithmetic, not verified demand or a forecast. Taxes, financing, refunds, inventory loss and unmodeled channel/support costs remain outside the model.

The computed amount is a cost-derived floor only. It is not a market-price recommendation. Taxes, payment fees, distribution costs, fixed costs, support costs, competitor prices, willingness to pay and local pricing rules must be evaluated independently.

## Maturity model

Three independent evidence dimensions are scored:

- **Quality** — whether declared quality controls are implemented.
- **Execution** — whether controls have executable tests and repeatable verification.
- **Commercial controls** — whether product cohesion, distribution, support, licensing and customer-value controls have evidence.

Commercial readiness is assessed separately from engineering maturity using the gates in the market profile.

Status mapping in v1:

| Status | Score |
|---|---:|
| \`implemented\`, \`validated\`, \`available\` | 1.00 |
| \`planned\`, \`manual_required\`, \`manual_review_required\` | 0.25 |
| \`not_assessed\`, \`not_set\`, unknown | 0.00 |
| \`not_applicable\` | excluded from that dimension's denominator |

The overall maturity score is the arithmetic mean of quality, execution and commercial-control scores. Market readiness is reported separately. Scores are workflow indicators—not certifications, scientific measurements, sales forecasts or valuations.

Stages:

- \`profile-incomplete\` — the quality profile is missing.
- \`engineering-expansion\` — core quality or execution evidence is below the packaging gate.
- \`product-packaging\` — quality and execution reach the v1 packaging threshold; productization and market evidence remain to be completed.
- \`commercial-release-candidate\` — all engineering and commercial gates score at least 0.90. This is a candidate status, not an authorization to claim customer validation, legal clearance or profit.

## Gap and offer model

Each incomplete criterion or commercial gate creates a structured gap with an action. The backend preserves the supplied intent and evidence status; it does not silently promote a roadmap item to implementation.

The proposed offer catalog contains:

- **Core** — the baseline verified product surface.
- **Professional** — a candidate package for advanced workflows, automation, integration and reporting.
- **Enterprise** — a candidate package for policy controls, managed deployment, audit and support.

Offer eligibility is a packaging suggestion, not an implemented entitlement system or a promise that a tier is available for sale.

## Project decomposition and segments

When present, \`project-hierarchy.v1.json\` contributes numbered directory sections and their declared purposes. Market profiles contribute audience segments, needs, value propositions, proof points and non-claims.

This is a structured view of declared project architecture; it is not represented as a complete source-code inventory.

## Trust, security and operational boundaries

- Local filesystem reads are bounded by a 2 MiB per-manifest limit and a 256 candidate-directory limit.
- Symlinked manifests and paths escaping the candidate project root are rejected.
- Build directories, package caches, vendored trees and other generated/dependency directories are excluded from discovery.
- The adapter reads JSON manifests only. It does not import or execute project code, install dependencies, invoke builds, connect to GitHub, or upload source data.
- The HTTP server binds only to IPv4/IPv6 loopback addresses.
- Request bodies for the cost endpoint are limited to 16 KiB.
- The server uses \`Cache-Control: no-store\`.
- No analytics, machine fingerprinting, background telemetry or remote calls are introduced.
- Prices, revenue, demand, profitability and company valuation are not inferred from maturity scores.

## Extension contract

The domain engine consumes normalized project rows with stable identity, description, quality criteria, commercial gates, numbered sections, audiences, proof points, non-claims and profile-presence flags.

The host adapter can later gain explicit, separately reviewed adapters for signed releases, customer feedback, support cases, deployment evidence or verified cost records. New sources must include provenance, timestamps, consent/authority where relevant, bounded parsing and a schema version. No external system is read implicitly.

## Verification

The automated tests use temporary local fixtures and verify schema normalization, score calculations, gap generation, project lookup, cost-boundary validation and loopback restrictions.

A successful unit test proves only the exercised fixture and code path. It does not certify a project's market demand, legal rights, hardware compatibility or profitability.
