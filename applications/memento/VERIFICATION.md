# MEMENTO 1.0.0-FINAL — local verification record

**Release:** `MEMENTO-REL-1.0.0-FINAL`  
**Build:** `MEMENTO-BLD-20261205.001`  
**Policy:** `MEMENTO-RPR-CORE-1.0.0`  
**Date:** 2026-12-05

## Browser build

Command: `node applications/memento/scripts/build.mjs`  
Runtime: Node.js `v22.16.0`  
Result: `MEMENTO_BUILD:PASS` — repeatable static PWA output; no third-party JavaScript dependencies.

## Policy adapter tests

Command: `node --test applications/memento/tests/*.test.mjs`  
Result: **31 tests passed, 0 failed**. Coverage includes shared policy vectors, quiet-hour windows crossing midnight, digest throttling, multiple prerequisites, dependency-cycle rejection, repeated-deferral reframe, and explicit external-wait follow-up.

## Chromium interaction smoke test

The app source, CSS, browser policy adapter and DOM were executed together in Chromium through an in-memory local-storage harness. This verified application rendering and event flows; it was not a real installed Windows or Android package.

- Desktop viewport: `1600 × 1080`; document width `1600`; no horizontal overflow.
- Mobile viewport: `390 × 844`; document width `390`; no horizontal overflow.
- Two prerequisites: `blocked → blocked after first completion → active after both completions`.
- Three deferrals: card changes to `Нужен другой подход`, instead of receiving another notification.
- Daily ritual: completed instance remains in history; next instance is created and retains the prerequisite relation.
- External waiting: `waiting → active` when its explicit checkpoint is due.
- Cyclic backup import: rejected; existing workspace remains unchanged.
- Browser console / page errors: `0`.

## Not run / not claimed

- Reaper reference-runtime execution of `policy.rpr`: **NOT RUN in the local scratch workspace** because the Reaper package/runtime was not present there. The repository Python conformance test and CI commands are included for execution on the Reaper branch.
- Native C17 compilation, native Windows installer, Android APK, scheduled notifications while the browser is fully closed, and a production push delivery service: **NOT RUN / NOT INCLUDED** in this PWA release.

The build and browser evidence applies only to the source revision from which this record was produced. CI must confirm the same policy source on the pushed commit before the release is treated as Reaper-runtime verified.
