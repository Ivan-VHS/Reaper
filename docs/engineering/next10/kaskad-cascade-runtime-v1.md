# NEXT-10: Kaskad cascade runtime v1

**Task:** Implement a bounded Reaper-owned cascade graph kernel aligned with the supplied Reaper + Kaskad monograph.
**Branch:** \`feat/kaskad-cascade-runtime-v1\`
**Primary workstream:** language engineering
**Languages:** Reaper and C17
**As-of:** 2026-12-25

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect ownership, source, build, CI and Kaskad contracts | Read both \`AGENTS.md\`, Reaper workstream map, current Kaskad adapters and native K3 boundary | Existing Python is compatibility/reference only | High | Verified |
| 2 | Freeze bounded graph/domain API and non-goals | Public header defines edge/domain enums, fixed limits, workspace and typed errors | Keep GF extensions and user evaluators explicitly unsupported | High | Verified |
| 3 | Implement exact modular domain validation | Ring arithmetic, prime-field degree-one validation, overflow-safe addition, lift/project checks | Use modular doubling rather than compiler-specific 128-bit integers | High | In progress |
| 4 | Implement SCC analysis and deterministic condensation order | Tarjan traversal over canonical node order; stable \`(strata, node_uid)\` order | Bound recursion by 256 nodes | High | In progress |
| 5 | Enforce cycle budgets and modular convergence descriptors | Cyclic SCC rejected unless every member meets its domain's bounded contract | Metadata validation is not a proof of semantic convergence | High | In progress |
| 6 | Implement invalidation closure and state fingerprint | Epoch monotonicity, stable invalidation order, replay fingerprint test | Fingerprint is not cryptographic | High | In progress |
| 7 | Add positive, malformed, negative and boundary tests | CTest target covers DAG/SCC, modular overflow, invalidation, epoch and deterministic replay | Run sanitizers / full build through repository CI | High | Ready |
| 8 | Integrate C17 library and \`.rpr\` vocabulary into Reaper | \`reaper_core\` links the target; differential workflow syntax-checks the source contract | Existing VM does not yet expose an FFI call to this API | Medium | Ready |
| 9 | Document ownership and unsupported boundaries | Kaskad source and Python compatibility surfaces remain unchanged | Do not imply proof or complete VM parity | High | Ready |
| 10 | Review PR and CI evidence; refresh NEXT-10 | Native C17 workflow and Kaskad differential workflow pass on this branch | Repair failures before claiming completion | Medium | Predicted |

## Known / inferred / unknown

- **Known:** Reaper's top-level native build uses C17; Reaper owns language/compiler/graph semantics; Kaskad is mathematics-first and already has its own exact K3 reference/native surfaces.
- **Inferred:** A fixed-capacity graph analyzer is the safest first executable slice for the supplied SCC, residue and invalidation requirements.
- **Unknown:** Whether the existing Reaper VM/FFI can expose this C API without expanding its capability model. This task does not assume that it can.
