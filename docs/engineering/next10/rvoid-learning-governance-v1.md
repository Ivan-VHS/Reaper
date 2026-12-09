# NEXT-10: RVoid learning governance v1

**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Language Engineering  
**Task ID:** `rvoid-learning-governance-v1`  
**Baseline:** RVoid routing and Transformer descriptor contracts on `feat/rvoid-control-plane-v1`  
**State:** initial implementation and local C verification completed; remote Reaper fixtures and GitHub CI pending

## Known / Inferred / Unknown

### Known
- RVoid PR #698 already owns Reaper-native provider routing and Transformer metadata contracts.
- The supplied self-learning pseudocode contains incorrect sigmoid/softmax/loss approximations, unchecked fixed-point arithmetic, incomplete numerical gradients, per-epoch Adam reset, a weak split and unconditional weight blending.
- Reaper policy assigns language semantics and domain orchestration to `.rpr`, with C17 implementation anchors and regression tests for executable-code tasks.
- The new Q16.16 arithmetic implementation passes strict local C17 compilation, ASan/UBSan and 250,000 seeded randomized operation checks against Python integer arithmetic.

### Inferred
- Learning governance belongs in the existing RVoid domain PR rather than a parallel domain or duplicate routing core.
- The first safe, useful milestone is dataset/candidate admission and verified arithmetic, not a fake trainer.

### Unknown
- Whether the Reaper tree-walk and VM accept the new learning fixture exactly as written; remote CI is the authoritative syntax/runtime gate.
- Whether a future host trainer, secure artifact store, tokenizer, tensor runtime or trusted native adapter already exists outside this PR; no such component is claimed here.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Reaper, RVoid PR and supplied learning pseudocode | Source tree, branch, contracts and defect analysis recorded | Missing local clone; use exact GitHub source and narrow API operations | High | Verified |
| 2 | Add checked portable C17 Q16.16 arithmetic | Public API plus overflow/domain/divide-by-zero tests; strict compile and sanitizer pass | Wider integer extensions are non-portable; use explicit limb arithmetic | High | Verified locally |
| 3 | Add Reaper dataset/policy/evaluation admission contracts | Fixture covers consent, redaction, provenance flags, split isolation and human gates | Runtime syntax/semantic mismatch; repair after remote fixture execution | Medium | Implemented; remote verification pending |
| 4 | Integrate arithmetic into CMake and native test suite | `reaper_fixed_q16` library builds and CTest test passes | Link/target ordering; preserve existing aggregate target | High | Implemented; CI pending |
| 5 | Run learning fixture on tree-walk and VM in CI | Both executions produce exact PASS marker | Any mismatch must be fixed, never skip/soften gate | Medium | Implemented in workflow; CI pending |
| 6 | Publish learning governance contract and amend RVoid overview | Docs match executable boundaries and maturity claims | Avoid claiming trainer/inference exists | High | Ready |
| 7 | Verify dataset split builder and content-addressed manifest | Deterministic splits, hash binding, duplicate and leakage adversarial fixtures | Host-generated manifests may need separate repository owner | Medium | Predicted |
| 8 | Define trusted model artifact and tokenizer loader ABI | Digest/signature/baseline/tokenizer identity tests and explicit failure modes | Key custody and filesystem ownership must remain host-side | Medium | Predicted |
| 9 | Implement tensor/autodiff/optimizer host path | Kernel numerical tests, gradient checks, checkpoint/replay and resource limits | May require Pytyliki-owned native primitives; hand off through versioned ABI | Low | Predicted |
| 10 | Qualify end-to-end candidate canary and rollback | Independent validation/safety suite, signed candidate, rollback drill and operator approval | No automatic active-weight mutation before evidence | Low | Predicted |

## Execution record

- Strict C17 warnings: passed with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`.
- AddressSanitizer and UndefinedBehaviorSanitizer: passed for the arithmetic unit tests.
- Seeded randomized reference comparison: 50,000 iterations each for add/subtract/multiply/divide/square-root (250,000 checked operations), passed.
- Reaper tree-walk/VM fixture: not yet run in this local environment; added to the existing PR workflow and awaiting the remote result.
- Full repository build and full test suite: not run in this environment.
