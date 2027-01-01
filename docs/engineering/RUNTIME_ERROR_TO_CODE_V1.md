# Runtime Error-to-Code Amplification v1

**Owner:** Reaper / Reaper Studio  
**Status:** Initial implementation  
**Scope:** Runtime failures from the active Reaper source buffer

## Intent

Turn actionable runtime failures into concrete source repairs, then prove a complete
candidate by rerunning it under a bounded, capability-restricted reference runtime.
A diagnostic alone is not considered a completed repair.

## Runtime flow

1. Reaper Studio runs the active buffer in its normal background worker.
2. A structured Reaper runtime failure is passed to the repair engine.
3. The engine proposes a small, source-local edit from a deterministic rule.
4. The complete candidate is executed in a fresh Interpreter with native FFI disabled
   and strict step, call-depth, collection, heap, resource, source-size and output limits.
5. A candidate is marked verified only when that full execution exits successfully.
6. A verified candidate is applied only when the editor still contains the exact source
   snapshot that originally failed. Otherwise it is shown but never overwrites newer work.
7. An unsafe or failing candidate remains a clearly labelled suggestion. It is not
   applied and is never described as working code.

## Initial repair rules

| Rule | Trigger | Edit | Automatic verification |
|---|---|---|---|
| `unknown-name-typo` | One unresolved identifier with one sufficiently close declared name | Replace the one token | Only when the full source contains no call/grouping syntax or known external-effect operations |
| `immutable-binding` | Runtime reports that a `make` binding was changed and recommends `vary` | Change the unique declaration keyword | Same bounded replay gate |

Ambiguous name matches, repeated unresolved tokens, missing declarations, malformed
source locations and unknown failure classes produce no speculative edit.

## Safety boundary

- The repair engine never writes to files or invokes the shell.
- Candidate verification uses a new interpreter; it does not reuse failed runtime state.
- Native FFI is disabled.
- Calls, grouped expressions and implicit flow invocations (`~>`) are conservatively excluded from automatic replay.
- The replay is bounded by interpreter-step, heap, collection, open-resource, source-size and output limits; hitting a limit leaves the candidate unverified.
- A successful replay proves only that the candidate completed under this constrained
  reference-runtime profile. It does not prove correctness for every input or backend.
- The original source is immutable inside the repair engine.
- The editor applies a verified repair only if its source still matches the failed snapshot.
- No repair is silently merged into an active user edit.

## Evidence model

- **Proposed:** a deterministic edit was found.
- **Verified:** the entire candidate passed bounded isolated execution.
- **Applied:** the editor accepted that verified candidate against the unchanged source snapshot.
- **Unverified suggestion:** a candidate exists, but replay was unsafe or another failure remained.

These states are reported separately. A partial sequence of edits is never promoted to
verified code.

## Extending the engine

New rules must match a stable runtime diagnostic or a structured error contract, produce
a narrow source edit, and include positive, negative and ambiguity tests. A rule must not
silence an error with a placeholder, weaken validation, widen permissions, or claim that a
candidate works without a complete successful replay. Fixes that require user intent remain
suggestions.

## Verification

Run the focused tests:

```sh
python -m unittest tests.test_runtime_repair -v
```

Then run the full repository test suite and the exact-head CI workflows. The focused tests
cover a corrected unresolved name, a `make` to `vary` repair, an ambiguous match, an unsafe
candidate and a second runtime failure after the first correction.
