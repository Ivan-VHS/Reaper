# NEXT-10 — VHS language/runtime fabric integration (Reaper)

**Outcome:** add a truthful cross-repository capability resolver while preserving Reaper as language-semantics/compiler owner and Pytyliki as native-mechanism owner. This increment is a routing/admission contract, not a claim that every alias has executable support.

## Known / Inferred / Unknown

- **Known:** Reaper already has lexer/parser, static type analysis, canonical IR, a stack VM and a bounded scalar C17 AOT slice. User-defined aggregate declarations exist in a separate Reaper-authored frontend; main compiler integration is still partial.
- **Known:** native memory and host primitives are owned by Pytyliki; OPlague is read-only; VentuSample owns offline DSP; DAK owns OS policy/integration; Kaskad owns exact mathematics and research evidence.
- **Inferred:** a central resolver can prevent callers from equating reserved tokens, external framework names or host-only APIs with implemented language features.
- **Unknown:** downstream consumers and external adapters have not yet been connected to this catalog.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit language profiles, grammar, compiler/runtime docs and all six repository roles | Source-of-truth profile and existing tests inspected | Repository drift; re-read profiles before merge | High | Verified |
| 2 | Freeze capability IDs, owners and maturity vocabulary | Every entry has one owner and an evidence-based state | Ambiguous aliases; reject ambiguous matches | High | Verified |
| 3 | Implement catalog lookup, admission modes and summary counts | Deterministic resolver; unknown and unverified entries fail closed | Reaper host syntax mismatch; run selfhost fixture | Medium | In progress |
| 4 | Add positive/negative routing and maturity conformance cases | VHS conformance script passes | Need Reaper runner in this checkout/CI | Medium | Ready |
| 5 | Connect type-declaration descriptors to the main compatibility AST/typechecker | Duplicate, unknown-field and enum-range tests pass | Large parser/typechecker compatibility surface; gate per construct | Medium | Predicted |
| 6 | Add bytecode schema and independent control-flow/stack verifier | Malformed opcodes, jumps and stack underflow rejected | Existing VM has AST fallback ops; preserve only documented ops | Low | Predicted |
| 7 | Finish typed IR to native register/stack-frame lowering | Golden ABI and object fixtures on each declared target | Target toolchain/ABI gaps; fail closed | Low | Predicted |
| 8 | Add package lockfile, dependency and source-provenance checks | Reproducible offline dependency graph | Path/symlink and version ambiguity | Medium | Predicted |
| 9 | Run cross-engine differential, fuzz and regression suites | Tree/VM/native outputs and diagnostics agree | Native target coverage may be unavailable | Low | Predicted |
| 10 | Publish capability maturity updates and reviewed integration PRs | Docs match code/tests; no unsupported capability advertised | Downstream rollout not owned by this PR | Medium | Predicted |

## Implementation boundary

The catalog is descriptive and admission-oriented. It does not compile external language syntax, run network/database protocols or load third-party frameworks by spelling their names. Partial compiler features require explicit opt-in; host async is not language-level async; external dependencies remain inspect-only until a verified adapter is supplied.
