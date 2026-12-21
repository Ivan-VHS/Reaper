# NEXT-10 — Reaper PolyStyle / Style Fabric v1

**Task:** reaper-poly-style-fabric-v1
**Primary workstream:** language-engineering
**Primary language:** reaper
**Implementation anchor:** C17
**Base revision:** 76a8f0a9de321790546bca47cc335a4c846586f6

## Known / Inferred / Unknown

- Known: Reaper owns grammar, semantics, type/effect model, IR, compiler and toolchain. FlowIR is the canonical intermediate representation.
- Known: syntax profiles already exist, but they primarily select aliases and source extensions; they do not establish executable new semantics.
- Known: executable language tasks require a meaningful C17 implementation anchor and tests.
- Inferred: a single registry and structural selection pass is the safest first vertical slice before adding eleven full parsers.
- Unknown: which existing FlowIR nodes can represent each future style without schema changes; establish this per adapter.

## Ten-stage horizon

| # | Outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Confirm repository ownership and compiler boundary | AGENTS, architecture, language profile, workstream map and frontend inspected | Re-check on main movement | High | Verified |
| 2 | Fix RSF contract and maturity boundary | One FlowIR; no parallel type/effect/runtime model | Keep first slice reviewable | High | Verified |
| 3 | Add versioned 11-style manifest and schema | Unique IDs, canonical FlowIR targets, explicit status and bounded limits | Manifest/schema drift; regression test | High | In progress |
| 4 | Add registry, selection validator and nested scope analyzer | Implementation and Python tests added; CI evidence pending | Structural scan is not full grammar parsing | High | In progress |
| 5 | Add C17 immutable catalogue and selector | Implementation and native test target added; CI evidence pending | Compare IDs against manifest | High | In progress |
| 6 | Integrate CLI and package data | Entry point and packaged manifest added; install-level evidence pending | Build wheel/sdist when environment allows | Medium | In progress |
| 7 | Specify FlowIR adapter protocol | Effects, ownership, source spans and verifier invariants | Existing IR may not express all shapes | Medium | Predicted |
| 8 | Implement first executable adapter | RAIL reuses existing parser and lowers into verified CanonicalIR; regression tests cover legacy and explicit scopes | Preserve legacy :: semantics; test CI pending | Medium | In progress |
| 9 | Implement THEATRE, PULSE and FORGE adapter families | State, reactive and machine-operation verifier suites | Cycles, scheduling, unsafe effects and target rules | Medium | Predicted |
| 10 | Implement remaining styles and Studio/LSP integration | CONTRACT, QUERY, PARALLEL, PROOF, LENS, CANVAS; shared diagnostics | Keep pending styles non-executable | Low | Predicted |

## Verification record

- Manifest, schema and task-manifest JSON parsed successfully from the branch; all eleven unique built-in IDs and FlowIR target labels were inspected.
- Confirmed CMake registration of the C17 catalogue and native test target, the Python console entry point and packaged manifest.
- The README screenshot workflow completed Python syntax validation on an earlier PR revision, before the final RAIL lowering/source-map edits. It is not evidence for the current head's unit tests.
- GitHub marked many checks on intermediate PR head 2f96028 as action_required; the latest head has not yet returned a runnable test matrix. No current-head Python test or native C17 build/test result is marked PASS.
