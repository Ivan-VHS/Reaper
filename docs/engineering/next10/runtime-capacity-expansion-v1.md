# NEXT-10 — Reaper runtime and language capacity expansion

**Repository:** Ivan-VHS/Reaper  
**Status:** In progress; delivery is through a reviewable pull request.  
**Scope:** Remove arbitrary implementation ceilings where native representation and resource availability can safely define capacity. Preserve protocol, ABI, memory-safety and security boundaries.

| Stage | Outcome / dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Remove fixed collection and integer-width ceilings from pure arithmetic. | Regression tests exercise >100,000 items and integers wider than 4,096 bits. | Large eager results still consume memory; callers should stream or opt into explicit budgets. | High | Implemented; CI queued |
| 2 | Make composition budgets opt-in rather than default caps. | Tests cover >100,000 items/keys and >1M text characters. | Caller-supplied budgets remain supported. | High | Implemented; CI queued |
| 3 | Remove OCTA-8 implementation depth/size budgets. | Boundary tests cover nesting >64, >100k items and >1M text. | Wire-format integer and structural contracts remain. | High | Implemented; CI queued |
| 4 | Grow the HARW schema registry to allocator capacity. | Native test registers 300 schemas; allocation multiplication checked. | OOM and SIZE_MAX remain terminal boundaries. | High | Implemented; CI queued |
| 5 | Remove hard numeric maxima from Base Limits Framework. | Smoke/index fixture validates large positive values. | Four-field profile shape and positive integral semantics remain. | High | Implemented; CI queued |
| 6 | Reconcile compiler/parser and runtime limits by threat model. | Inventory each remaining limit and classify ABI, format, stack, DoS or user policy. | Recursive parser cannot safely become unbounded without iterative conversion. | Medium | Ready |
| 7 | Convert eligible recursive parsers to iterative/state-machine implementations. | Deep nesting tests pass without call-stack recursion. | Behavior and diagnostics parity required. | Medium | Predicted |
| 8 | Add streaming APIs for eager large collections and serialization. | Memory-usage tests demonstrate bounded working set independent of total input. | API changes require migration compatibility. | Medium | Predicted |
| 9 | Add user-supplied resource budgets to all untrusted execution boundaries. | Tests verify budget enforcement, cancellation and telemetry. | Avoid making service protection invisible or bypassable. | Medium | Predicted |
| 10 | Run full conformance, native and cross-repository contract gates; refresh capacity matrix. | Reproducible green changed-target CI and reviewed remaining-bound rationale. | Current mainline has pre-existing CI failures; isolate regressions. | Medium | Predicted |

## Known / Inferred / Unknown

- Known: Reaper code contains fixed arithmetic/composition limits, OCTA-8 implementation caps, a 256-schema HARW cap, and Base Limits Framework numeric maxima.
- Inferred: those specific maxima were implementation defaults rather than a wire-format or target-hardware requirement.
- Unknown: the full remaining parser, module, service and product-input cap inventory; each requires a path-specific security review before removal.

## Safety boundary

Capacity grows only up to the representable range of the owning ABI or data structure and successful allocation. Checked arithmetic, allocator failure handling, ownership, stale-handle validation, address-width checks, input-validation budgets and protocol/version constraints remain. A removed arbitrary ceiling is not a promise of infinite memory or hardware capacity.
