## Reaper compiler-change packet

**Branch family:** `lang/<grammar-change>` / `compiler/<pass>` / `ir/<invariant>` / `vm/<feature>` / `abi/<contract>` / `editor/<surface>`

**Earliest changed stage:** grammar / lexer / parser / name-resolution / typing-effects / Typed AST / G_core / verifier / optimizer / VM / backend / ABI / stdlib / editor  
**Semantic impact:** none / additive / breaking-versioned  
**Execution authority tested:** conformance-only / reference compatibility / bytecode VM / native backend

### 1. Language-level result
Explain the behavior change in source-language terms and provide a minimal valid example plus a rejected example.

### 2. Pipeline placement
- Source contract or semantic rule:
- Stage(s) changed:
- Canonical owner module:
- Downstream stages affected:
- Cross-repository Pytyliki contract and required merge order:

### 3. Representation invariants
- [ ] Token/AST/Typed-AST changes preserve source identity, Unicode offsets, spans and SourceMap.
- [ ] G_core changes are schema/versioned and deterministic.
- [ ] The IR verifier defines accepted and rejected invariants.
- [ ] Optimizations consume verified IR and re-verify their output.
- [ ] Effects, capabilities, resource limits and ownership are explicit.
- [ ] FFI is opt-in, version/size checked and lifetime safe.

### 4. Conformance packet
| Case | Input | Expected semantic/IR result | Test/fixture |
|---|---|---|---|
| Positive | | | |
| Negative | | | |
| Boundary/resource | | | |
| Deterministic replay | | | |
| Source-span regression | | | |

### 5. Backend truth table
| Backend | Tested? | Evidence | Known divergence |
|---|---|---|---|
| Normative conformance | | | |
| Bytecode VM | | | |
| Native/experimental | | | |
| Pytyliki ABI | | | |

Do not claim self-hosting or backend parity from reference-runtime success alone. The VM remains the execution authority until a native backend passes the same conformance suite.

### 6. Migration and delivery
- Compatibility/schema transition:
- Stacked PRs and merge order:
- Rollback or feature-gating behavior:
- [ ] No semantic authority is transferred to bootstrap code.
- [ ] Exact head-SHA CI and independent review pass before merge.

### 7. Documentation synchronization
- Normative source/spec/grammar pages affected:
- Reference docs, examples, diagnostics, schemas and migration notes updated:
- README locale(s) affected, if any:
- Documentation index/topic hub updated for new, renamed or retired pages:
- [ ] Documented commands and examples were checked against the current implementation.
- [ ] The relevant maturity label is accurate: specified / planned / partial / implemented / verified.
- [ ] No documentation update is required; reason:
