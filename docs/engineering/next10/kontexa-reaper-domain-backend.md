# NEXT-10 — Kontexa Reaper domain backend

**Goal:** execute translation request policy in Reaper, retain safe host boundaries, and expose a truthful 100-category application capability map.

## Known / Inferred / Unknown
- **Known:** Kontexa has a loopback service, provider adapter, SQLite cache, Markdown Structural Shield, glossary, cognitive review and browser UI.
- **Known:** Reaper has a bounded reference runtime; its linguistic catalogue is not a translation, ASR or TTS engine.
- **Inferred:** the full Reaper distribution imports `reaper.runtime`; the independent Kontexa wheel cannot assume that.
- **Unknown:** CI must prove the packaged .rpr fixture parses on supported versions; live provider credentials are not required.
- **Non-goals:** no claims of speech, camera/AR, OCR, cross-device sync or embedded offline MT.

## Dependency graph
`Reaper .rpr policy → host adapter → API admission/preflight → capability registry → UI → tests/package/docs`.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Read app, runtime, standards, tests and packaging | None | Sources inspected | Scope large; constrain to Kontexa | High | Verified |
| 2 | Add Reaper request policy and bounded adapter | 1 | positive/negative tests | DSL syntax risk; simplify policy | Medium | In progress — runtime CI pending |
| 3 | Enforce policy before enqueue; expose preflight | 2 | rejected requests never queue | preserve current API behavior | High | In progress — route + admission hook added |
| 4 | Expose actual runtime mode in health/API | 2 | no secret/path leakage | standalone mode reported | High | In progress — health + backend route added |
| 5 | Add exact ordered 100-category registry | 1 | count/order + conservative statuses | no inflated support claims | High | In progress — data generated; API gate pending |
| 6 | Add searchable responsive capability view | 5 | JS syntax + safe escaping | bounded local registry | High | In progress — view + mobile navigation added |
| 7 | Add boundary, runtime and API tests | 2–6 | focussed CI suite passes | hosted CI unavailable here | Medium | In progress — tests added; CI queued |
| 8 | Update both package-data manifests and docs | 2–7 | .rpr + registry in both builds | preserve standalone wheel | High | In progress — package smoke assertion added |
| 9 | Run checks and review final diff | 2–8 | tests, compile, JS syntax, wheel smoke | report unavailable checks | Medium | In progress — Actions runs queued |
| 10 | Publish reviewable branch and PR | 9 | PR head contains all changes | branch policy remains authoritative | High | In progress — draft PR #615 opened |

**Initial evidence:** main HEAD `b95bb7a3c04a6decec7e22de6465bdf851cac0fc`; branch `feat/kontexa-reaper-domain-backend`.


## Receding-horizon update — 2026-12-04

- Implemented: Reaper policy module, bounded adapter, preflight endpoint, job-admission enforcement, backend-mode endpoint, feature registry, searchable UI view, package-data declarations and manifest formula alignment.
- Added: direct policy tests, feature API tests, preflight positive/negative tests, and standalone wheel assertions for the `.rpr` policy and 100-feature registry.
- Evidence: feature registry serialized with 100 ordered entries and status totals **1 implemented / 56 partial / 43 planned**. Manifest formula and component list now both include the Reaper policy. Draft PR #615 contains the implementation; head commit is currently `7b90622841e8aa880253e4a4b5dc435a0344c3c3`.
- Not yet verified: Reaper parser/runtime execution, Python matrix, browser syntax, wheel installation and security workflows. GitHub Actions reported these runs as **queued**, not passed.
- Scope note: mobile navigation was previously hidden below 800px; it is now exposed as a horizontally scrollable nav so the new and existing views remain reachable on narrow screens.
