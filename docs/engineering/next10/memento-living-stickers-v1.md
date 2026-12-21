# MEMENTO living-sticker experience — NEXT-10 forecast

**Branch:** `feat/memento-living-stickers-v1`  
**Product release scope:** MEMENTO responsive PWA shell `1.0.0-FINAL`  
**Policy contract:** `MEMENTO-RPR-CORE-1.0.0`

## Known / Inferred / Unknown

- **Known:** Reaper owns application/domain policy; Pomni owns the general notes, tasks and personal-knowledge foundation. Its contract currently lists a native DAK shell, persistent adapters, localization and accessibility as pending.
- **Known:** Reaper's Python reference runtime is repository-local; the browser UI is a separate host surface. Native C17 source/runtime parity is partial and is not claimed for this product.
- **Inferred:** MEMENTO should be a focused living-sticker experience over Pomni, not a competing general note database. It therefore owns its interaction model and a versioned Reaper policy profile.
- **Unknown:** Real mobile OS notification timing and installed native packaging need device-target evidence; browser scheduling cannot be guaranteed while the browser is fully closed.
- **Unknown:** Reaper `.rpr` conformance on this exact branch requires the repository runtime and CI; it is not locally verified in this environment.

## Ten-stage rolling forecast

| # | Outcome and acceptance gate | Dependency / risk | Confidence | Status |
|---:|---|---|---|---|
| 1 | Audit Reaper/Pomni ownership and supported browser/native boundaries; record decisions | Root `AGENTS.md`, Pomni contract and architecture docs | High | Verified |
| 2 | Define stable MEMENTO lifecycle, dependency, follow-up, recurrence and attention policy | Stage 1; avoid duplicate Pomni domain | High | Verified |
| 3 | Implement responsive offline-first PWA shell and browser host adapter | Stage 2; native DAK surface unavailable | High | Implemented |
| 4 | Implement multi-prerequisite DAG validation, safe import/migration and history | Stage 2; corrupted backup must not overwrite live workspace | High | Verified in Chromium: multi-prerequisite release, cyclic import rejected transactionally |
| 5 | Implement timed external-wait follow-up and recurrence semantics in JS + Reaper policy | Stage 2; quiet-hours and permission must remain distinct | High | Browser adapter verified; Reaper runtime pending |
| 6 | Run shared policy vectors and UI interaction tests; verify desktop/mobile rendering | Stages 3–5; CI runtime availability | High | Verified: 31/31 Node tests; Chromium no-overflow and zero JS errors; Reaper CI pending |
| 7 | Build repeatable PWA package, include screenshot evidence and release metadata | Stage 6; artifacts must match this revision | High | Local build PASS; seven screenshots and verification report bundled |
| 8 | Review security/privacy/accessibility and offline recovery claims | Stages 3–7; browser storage is not encryption | Medium | Privacy and notification claims reconciled; formal accessibility audit remains pending |
| 9 | Integrate with existing Reaper application catalogue and Pomni ownership docs | Stages 1–8; keep one source of domain ownership | High | MEMENTO/Pomni relationship documented; catalogue PR update pending |
| 10 | Commit on feature branch, run CI, create reviewable PR and report exact evidence | Stages 1–9; Actions permission and CI outcomes | Medium | Pending |

## Executed verification (working tree)

- `node --check applications/memento/app.js` — PASS.
- `node --check applications/memento/policy.js` — PASS.
- `node --test applications/memento/tests/*.test.mjs` — PASS (31 tests, 0 failures).
- Chromium `page.set_content()` smoke run — PASS for desktop/mobile rendering, no horizontal overflow, multi-dependency release, three-deferral reframe, recurring dependency retention, external-wait checkpoint and transactional cyclic-import rejection; 0 JS errors.
- `node applications/memento/scripts/build.mjs` — PASS; PWA distribution includes seven screenshots and verification report.
- Reaper `python -m reaper` checks — NOT RUN locally because this workspace does not contain the Reaper package; require repository CI.
- Native C17 / Windows package / Android package / background push delivery — NOT RUN and not part of this PWA build claim.

## Next ten after this delivery

1. Confirm exact commit and branch CI including Reaper interpreter conformance.
2. Resolve any CI parser/runtime defects in the `.rpr` policy.
3. Validate import rejection/legacy repair using browser-driven corrupted fixtures.
4. Run accessibility checks (keyboard, dialog focus, reduced motion, contrast) against rendered pages.
5. Validate service-worker upgrade, offline reload and cache recovery.
6. Measure storage quota behavior and test export/import on desktop and mobile browsers.
7. Wire the MEMENTO intent adapter to Pomni's canonical note/task contract.
8. Specify an explicit notification provider contract for native hosts; do not imply browser push scheduling.
9. Add device-backed install/notification evidence before claiming native mobile readiness.
10. Reassess release maturity and split the next native-shell milestone from the PWA release.
