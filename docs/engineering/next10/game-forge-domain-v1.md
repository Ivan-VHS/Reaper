# NEXT-10 — Game Forge domain v1

**Issue:** [Reaper #651](https://github.com/Ivan-VHS/Reaper/issues/651)  
**Branch:** feature/game-forge-domain-v1  
**Goal:** translate the submitted game-engine proposal into a bounded, testable Reaper-owned domain contract without claiming unsupported language or native-runtime features.

## Known / Inferred / Unknown

**Known**
- The implemented grammar uses craft, make/vary, lists, calls and the existing control-flow forms; module, struct, forge fn, bind fn and seal fn are not executable productions.
- Semantic Core and conformance fixtures are the language authority.
- Existing game-related evidence is limited to read-only performance recommendations and a declarative external launch task.
- Reaper owns language/domain contracts; Pytyliki owns bounded native mechanisms; trusted hosts own privileged process/device/storage/network operations.

**Inferred**
- A separate Reaper-authored registry and pure validators are the safest first increment.
- Fixed-tick policy, explicit bounds, monotonic event sequences and honest maturity labels provide useful value without introducing a game runtime.

**Unknown**
- Target-specific physics determinism, GPU/audio execution, host networking, durable-storage guarantees and production workload budgets require later target evidence.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit the proposal and current Reaper contracts | Read grammar, Semantic Core, backend ownership, existing game examples and tests | Avoid assuming pseudo-syntax is executable | High | Verified |
| 2 | Establish subsystem ownership and acceptance scope | Focused issue #651 and ADR-0004 created | Keep Semantic Core and ABI unchanged | High | Verified |
| 3 | Add Reaper-native 24-record Game Forge registry | Source module committed; parser and validator evidence still pending | Keep the source to implemented grammar only | High | In progress |
| 4 | Add bounded profile/tick/sequence validators | Reaper functions and boundary cases committed; execution still pending | Reject booleans, floats and malformed values | High | In progress |
| 5 | Add source-language conformance fixture | Manifest entry and explicit native-unsupported reason committed; execution pending | Verify module path and VM parity | High | In progress |
| 6 | Add graph/record negative tests | Focused tree-walk/VM tests committed for malformed graphs and records | Fix any divergence found by CI | High | In progress |
| 7 | Document ownership, effect, security and durability boundaries | Contract and ADR committed and indexed; prose checked against maturity model | Avoid implying engine mechanisms are implemented | High | In progress |
| 8 | Run focused and repository verification | PR checks are queued; local clone is blocked by DNS resolution failure in the execution container | Report only observed CI results; retry after checks progress | Medium | In progress |
| 9 | Review final diff and compatibility surface | PR diff inspected; Semantic Core/grammar/ABI remain untouched; repeat after CI | Drop any scope not backed by tests | High | In progress |
| 10 | Deliver reviewable branch/PR and refresh next horizon | PR includes issue link, check results and remaining gates | Do not merge or claim full engine parity | Medium | Predicted |

## Execution log

- Initial reconnaissance: completed against the current main tree and exact source contracts.
- Implementation stages 3–7 have been committed to `feature/game-forge-domain-v1`; PR #652 is open as a draft and linked to issue #651.
- GitHub Actions runs have been observed for the PR head; all relevant jobs were queued at the last check, so no test pass is claimed.
- Local `git clone` was attempted but blocked because the container could not resolve `github.com`; no local test command ran.
