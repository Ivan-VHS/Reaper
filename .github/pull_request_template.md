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


## Design & UX review (required when a user-facing surface changes)

**Design impact:** (choose `UI` or `None`)  
**Surface(s) / affected screen(s):**  
**Evidence (screenshots, recording, test output, or justified N/A):**  

<!-- DESIGN_REVIEW_CHECKLIST:START -->
- [ ] **DR-01 Contrast and semantic color:** text, controls, overlays and status cues remain legible.
- [ ] **DR-02 Visual hierarchy and noise:** composition is clear; palette, tags and translucency stay controlled.
- [ ] **DR-03 Typography and localization:** glyphs, wrapping, numeric alignment, long content and 200% zoom are checked.
- [ ] **DR-04 Interaction and accessibility:** real controls, visible focus, keyboard order/shortcuts and 44×44 pt touch targets are checked where applicable.
- [ ] **DR-05 Product states and recovery:** loading, empty, error, disabled and success states plus safe retry/undo are covered.
- [ ] **DR-06 Motion:** Reduce Motion is respected and animation never blocks input.
- [ ] **DR-07 Responsive and performance:** supported compact/wide layouts, 16:9 4K/1080p, DPI scaling and long-content behavior are checked.
- [ ] **DR-08 Evidence and trust:** screenshots/tests or justified N/A are supplied; privacy, fallback and content provenance are checked.
<!-- DESIGN_REVIEW_CHECKLIST:END -->

See [DESIGN_REVIEW.md](../DESIGN_REVIEW.md) for the complete criteria, matrix and review protocol. For non-UI changes, set Design impact to `None` and explain briefly if the changed paths look like UI sources.


**Required running-app screenshot:** For visible UI changes, attach an actual screenshot of the built/running application showing the changed screen and state. A Figma frame or SVG concept alone is not evidence.

**Independent reviewer:** for visible UI changes, require an APPROVED review from someone other than the PR author on the current PR head commit. Approvals on earlier commits do not count.

## Ivan-VHS / Infernal Systems review

- [ ] The shared IVAN_VHS_STYLE_MANIFESTO.md and repository SYSTEM_CONTEXT.prompt were followed.
- [ ] Existing subsystem owners and contracts were reused before proposing new modules or parallel implementations.
- [ ] Local architecture, safety, security, license, API/ABI and resource-bound contracts remain intact.
- [ ] Side effects, failure paths, determinism and maturity claims are explicit and supported by evidence.
- [ ] Tests and documentation are synchronized with the affected behavior.
- [ ] User-facing changes preserve hierarchy, contrast, accessibility and the repository's design tokens.
- [ ] No secrets, biometric details or unrelated personal data were added.
