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
| 2 | Establish subsystem ownership and acceptance scope | Focused issue #651 and ADR-0004 | Keep Semantic Core and ABI unchanged | High | In progress |
| 3 | Add Reaper-native 24-record Game Forge registry | Module parses; catalog IDs/modules are unique; dependency order is stable | Keep the source to implemented grammar only | High | Predicted |
| 4 | Add bounded profile/tick/sequence validators | Positive, negative and exact boundary cases | Reject booleans, floats and malformed values | High | Predicted |
| 5 | Add source-language conformance fixture | Tree-walk and VM produce the same expected result | Mark native unsupported explicitly | High | Predicted |
| 6 | Add graph/record negative tests | Duplicate, unresolved, self-edge, cycle, invalid owner/status/effect/evidence cases fail closed | Exercise generic validator with synthetic records | High | Predicted |
| 7 | Document ownership, effect, security and durability boundaries | Contract and ADR linked from docs index | Avoid implying engine mechanisms are implemented | High | Predicted |
| 8 | Run focused and repository verification | Focused unittest, conformance, compile/format checks; CI results on PR | Connector cannot execute local repository commands; report only observed CI | Medium | Predicted |
| 9 | Review final diff and compatibility surface | No Semantic Core/grammar/ABI changes; docs accurately state maturity | Drop any scope not backed by tests | High | Predicted |
| 10 | Deliver reviewable branch/PR and refresh next horizon | PR includes issue link, check results and remaining gates | Do not merge or claim full engine parity | Medium | Predicted |

## Execution log

- Initial reconnaissance: completed against the current main tree and exact source contracts.
- First ready implementation stage: Game Forge registry, validators, tests and documentation are staged on the feature branch.
- Verification status: pending; no local test command has yet been run.
