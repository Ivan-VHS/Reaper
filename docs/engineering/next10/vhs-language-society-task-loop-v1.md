# NEXT-10 — VHS Language Society task loop v1

**Repository:** Ivan-VHS/Reaper  
**Branch:** feat/vhs-language-society-task-loop-v1  
**Primary stream:** Language Engineering  
**Goal:** connect task outcomes to a durable, review-only evolution memory for the four-language federation.

## Rolling horizon

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconcile federation ownership | Existing VLF and 4X federation must remain authoritative | Read language fabric, federation, profiles and evolution modules | Avoid a parallel registry | High | Verified |
| 2 | Specify task result and journal invariants | Persistence needs stable task identities, check statuses and tamper detection | Versioned result/journal schemas; no source mutation; append-only history | Do not include secrets or infer unrun checks | High | Verified |
| 3 | Add native rolling-history assessment | C17 anchor makes Reaper review policy usable natively | Strict C17 compile; invalid counts, stable trend, repeated failure and regression tests | Stable trend must not imply promotion | High | Verified locally |
| 4 | Implement journal CLI | Each substantial task needs durable memory between executions | Seven Python tests for append, tamper detection, invalid plans/results and path safety | Windows lock behavior still needs CI | Medium | Verified locally |
| 5 | Add schemas and canonical initial journal | Downstream peers and CI need exact, versioned data contracts | JSON parses; initial head hash and empty chain verify | Never mutate v1 in place | High | Verified locally |
| 6 | Wire packaging and verification pipeline | CLI must install normally and journal must be checked on verify-all | Console entry point and verify-all journal check are wired; wheel test remains | Full repo toolchain required | High | Implemented; CI pending |
| 7 | Make post-task recording mandatory and document Society | A memory loop is not useful if future tasks omit it | AGENTS workflow and operating guide include exact commands | Existing manifest/C-anchor rules remain intact | High | Implemented |
| 8 | Run full repository tests and CTest | Focused local tests do not prove package/build integration | make verify-all, native CTest, wheel test | Full repo toolchain is not mounted in this session; rely on CI if unavailable | Medium | Predicted |
| 9 | Review diff and open a draft PR | Keep protected main unchanged and collect CI evidence | GitHub PR diff, check statuses, no direct main write | CI may reveal strict-format/test discovery issues | High | Predicted |
| 10 | Roll the central contract to peer repositories | Federation memory needs mirrors and actual peer evidence | Small owner-specific PRs in Pytyliki, VentuSample and OPlague | Do not claim full federation integration before peer CI | Medium | Predicted |

## Known / Inferred / Unknown

**Known:** Reaper already owns the language-work router, VHS Language Fabric, four-language federation registry, OmniCore proposal engine, C17 evolution gate and lineage API. Reaper coordinates; Pytyliki, VENTU and OPLAG retain their domains. Focused Python tests and an isolated strict C17 test compile pass for the new policy slice.

**Inferred:** A canonical tracked journal under .vhs/language-society is the lowest-friction shared memory for Reaper's coordination layer. The hash chain detects accidental edits and supports reviewer provenance; it is not a cryptographic signer identity or adversarial non-repudiation system.

**Unknown:** Whether all peer repositories can emit the same result envelope without owner-specific adapters; whether GitHub Actions can safely publish a central journal update without merge races; and whether Windows file-lock behavior matches POSIX under all supported CI environments. These require CI and peer-repository evidence.

## Verification snapshot

- PYTHONPATH=/tmp/reaper-society python -m unittest tests.test_task_evolution -v — 7 tests passed.
- Strict C17 compile and native evolution test binary — 9 groups passed using a local stub for the existing framework-catalog count dependency. This is a targeted API test, not a full Reaper build.
- Module CLI record → verify → summary — passed against a temporary sample journal; no synthetic event was added to the tracked project journal.
- JSON Schema Draft 2020-12 validation — both schemas passed schema checks; the empty journal and sample result validated.
- Full make verify-all, actual repository CMake/CTest, wheel packaging and GitHub Actions are not yet run for this branch.
