# Reaper File Operation Policy — NEXT-10

## Outcome
Provide canonical Reaper-side planning and admission policy for local file work: inspection, hashes, duplicate groups, folder comparison and user-confirmed rename/move/archive operations. Pytyliki remains the owner of bounded native filesystem mechanisms.

## Known / Inferred / Unknown
- **Known:** Reaper exposes filesystem operations through explicit system-operation identifiers and FS_HANDLE / FS_READ / FS_WRITE capabilities; applications may not use ambient filesystem access.
- **Inferred:** A typed plan/evidence contract can standardize dry-run, conflicts, user confirmation and journal state across ecosystem consumers.
- **Unknown:** The complete host adapter behavior, crash-durable flush guarantees and cross-platform rename semantics require separate conformance work.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define versioned file-operation plan and result records | Existing system capability ABI; schema and malformed-record fixtures | Avoid changing existing ABI | High | Ready |
| 2 | Implement deterministic dry-run validation | Stage 1; repeatable plans and collision rejection | Host must revalidate at execution | High | Ready |
| 3 | Define path scope and symlink admission policy | Host path resolver; traversal and link fixtures | Deny ambiguous paths by default | Medium | Predicted |
| 4 | Define bounded hash and duplicate workflow | Pytyliki hash adapter; reference digests | Hashing is not authenticity | High | Predicted |
| 5 | Define two-root compare semantics | Stable metadata schema; add/remove/change fixtures | No implicit synchronization | Medium | Predicted |
| 6 | Define confirmed rename/move transaction and journal contract | Stage 2; preflight and rollback scenarios | Rollback can be partial | Medium | Predicted |
| 7 | Define archive inspection/extraction limits | Archive adapter; traversal/size/count fixtures | Untrusted archive contents | Medium | Predicted |
| 8 | Wire versioned contracts to DAK, OPlague and VentuSample | Consumer-owned adapters; cross-repo conformance | Keep dependencies acyclic | Medium | Predicted |
| 9 | Add CI on reference runtime and target VM | Stable source/test fixture; matching pass markers | Reference runtime is not native host proof | High | Predicted |
| 10 | Publish API status and migration/compatibility gates | Stages 1–9; API inventory and exact tests | Do not overclaim filesystem execution | High | Predicted |
