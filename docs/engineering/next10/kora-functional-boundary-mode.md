# NEXT-10: KORA Functional Boundary Mode

## Outcome

Add an opt-in KORA functional mode to Reaper's existing Kora utility package,
without changing the established 66-function plugin manifest. Supply bounded
function registration, pipeline composition, a prewarmed pool allocator,
dependency-aware system execution, exact-type conversion, parser combinators
and two-word boundary dispatch.

## Known / Inferred / Unknown

- **Known:** `reaper.kora` already owns a Python standard-library utility runtime
  and a manifest-backed 66-function plugin manager.
- **Known:** Reaper is the owner of language policy and orchestration; the
  repository keeps a C17 implementation anchor for executable changes.
- **Inferred:** The new KORA boundary mode is an opt-in runtime extension, not a
  change to Reaper's source grammar.
- **Unknown:** Native acceleration of Unicode boundary recognition is not part
  of this increment; the C helper is an ASCII-only, independently tested path.

## Ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define public contracts and word-boundary rule | Existing Kora API inspected; signatures use two letters from each adjacent word | Preserve existing 66-function manifest | High | Verified |
| 2 | Implement FunctionalSet and CreativeModule | Capability and pipeline unit tests pass | Reject implicit imports and arbitrary callables | High | In progress |
| 3 | Implement prewarmed FastAllocator | Pool capacity, reuse, release, zeroing and exhaustion tests pass | Keep Python bytearray semantics explicit | High | Predicted |
| 4 | Implement Systemator dependency execution | Ordering, missing-node, disabled-node and cycle tests pass | Deterministic DFS order | High | Predicted |
| 5 | Implement Convertizer and Parsecor | Exact-type and parser-combinator boundary tests pass | Bound source length and repetition count | High | Predicted |
| 6 | Implement KORA boundary resolver and dispatcher | ASCII/Cyrillic signatures, statuses, capabilities and invocation tests pass | NFC/case-fold expansion becomes insufficient-letter status | High | Predicted |
| 7 | Add C17 ASCII signature fast-path anchor | CMake target and native regression test pass | Reject non-ASCII rather than misdecode UTF-8 | High | Predicted |
| 8 | Export package API and document compatibility | Existing Kora tests remain unchanged; new API examples match code | Do not increase or rewrite old manifest counts | High | Predicted |
| 9 | Run focused Python and C17 verification | New and existing Kora suites plus CTest target pass | Report unavailable build tools as NOT RUN | Medium | Predicted |
| 10 | Review branch diff and publish pull request | No unrelated changes; PR targets main | Do not merge or bypass branch protection | High | Predicted |

## Implementation boundary

The Python mode is the reference implementation. The C17 helper builds a stable
ASCII boundary key only; it does not claim Unicode parity or native runtime
integration. The allocator is a bounded host-side pool and does not claim
physical memory, DMA or kernel heap support.
