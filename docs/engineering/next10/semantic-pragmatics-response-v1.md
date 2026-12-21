# NEXT-10 — Semantic pragmatics response analysis v1

**Task:** `semantic-pragmatics-response-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Primary workstream:** Domain & Integration Engineering  
**Primary language:** Reaper; C17 is the bounded native implementation anchor.  
**Branch:** `feature/semantic-pragmatics-response-v1`

## Outcome

Add an evidence-limited interpretation path for the Russian utterance pattern `спасибо, но (я) надеюсь, что нет`. The analyzer must report gratitude, contrast, hope and elliptical negation as lexical evidence, while leaving the antecedent of `нет` unresolved. It must not infer an actual refusal, explicit consent, emotion, motive or host command.

The signal is consumed by three deterministic application foundations:
- **LoLo:** do not treat the utterance as consent to send; request clarification.
- **Pomni:** do not create a task or reminder from a negative hope alone.
- **Omni:** do not dispatch a host action from a non-command utterance.

The native analyzer is a bounded recognizer. A production host/FFI adapter, conversation-history resolver, UI, persistence, network transport and live integration remain out of scope until their own contracts and evidence exist.

## Known / Inferred / Unknown

**Known**
- Reaper owns general application policy and Reaper-language product logic.
- The six application directories are foundations with deterministic domain functions and local demonstrations, not completed installable products.
- LoLo already has an explicit consent gate; Pomni has reminder/task rules; Omni has an explicit host-launch gate.
- The current Reaper build groups linguistic C services in `reaper_language_services_objects`.

**Inferred**
- The phrase is suitable as a negative-preference signal in a conversation workflow because it combines a gratitude marker, contrast marker, desiderative predicate and elliptical negative answer.
- The phrase alone cannot determine what proposition is being negated.

**Unknown**
- The preceding conversational proposition, tone, speaker intention, quotation status and whether the message is literal or ironic.
- Whether a native C-to-Reaper host adapter is enabled in a target application runtime. FFI remains opt-in and is not assumed here.
- Whether the current application smoke checks have been executed in the Reaper runtime.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm ownership, app maturity and current contracts | Read router, local workstream map, app contracts, source, tests and CMake ownership | Ambiguous app target; use the three directly relevant foundations only | High | Verified by repository inspection |
| 2 | Add a bounded C17 UTF-8 recognizer | Versioned header/source; input limit, UTF-8 validation, Cyrillic case folding, token boundaries; C regression tests | Overmatching; require the complete lexical sequence and test near-misses | High | Source compiled in the Native C build; dedicated regression executable now isolated from the legacy core dependency, test execution pending |
| 3 | Register native source and CTest target | Add source to core object group and a dedicated test target; CMake configure/build and CTest pass | Existing core has unrelated compile failures; make the focused test executable independent of the full core link | High | Implemented; CMake configure succeeds; overall core build is blocked by unchanged legacy sources; focused test rerun pending |
| 4 | Add LoLo reply-permission decision | Negative hope maps to clarification, never implicit consent; explicit consent path preserves existing queue policy | False consent inference; fail closed and test explicit/implicit paths separately | High | Implemented; Reaper runtime checks pending |
| 5 | Add Pomni task-candidate decision | Negative hope alone does not create a task/reminder; explicit commitment may proceed to review | Overblocking legitimate tasks; retain explicit user confirmation path | High | Implemented; Reaper runtime checks pending |
| 6 | Add Omni message-action gate | No host action without an explicit command and capability grant | A semantic label could be mistaken for an action; keep command and capability inputs independent | High | Implemented; Reaper runtime checks pending |
| 7 | Verify malformed input, lexical boundaries and domain regressions | Run native pragmatics tests, full native suite and Reaper app smoke scenarios | Current full core build and baseline project gates fail before CTest; focused test target was decoupled and needs a fresh run | Medium | Partially verified: structure gate PASS; new C translation unit compiled; full C build blocked by unchanged IR/lexer/harw sources; focused CTest and Reaper app smoke scenarios pending |
| 8 | Add contextual resolution for quoted speech and the antecedent of `нет` | Versioned conversation-context contract and positive/negative/ambiguous fixtures | Context may be incomplete or private; retain unresolved state if evidence is absent | Medium | Predicted |
| 9 | Add multilingual and pragmatic variants | Separate language-specific recognizers/lexicons, preserve canonical Reaper policy, test paraphrase and negation scope | Translation drift and sarcasm; keep per-language confidence and no hidden-state claims | Medium | Predicted |
| 10 | Review adapter/UI integration and close evidence gaps | Explicit adapter contract, consent UX, source maps, audit and final CI evidence | FFI or host integration may remain disabled; deliver an adapter contract, not a fake runtime claim | Medium | Predicted |

## Execution notes

This forecast is a rolling plan, not a claim that all ten stages are complete. The current branch delivers stages 1–6 as source changes and adds a separate strict Reaper contract-engine workstream. The Russian research note is available at `docs/linguistics/semantic-pragmatics-thanks-but-hope-not.ru.md` (61,698 characters). The new strict layer lives in `selfhost/strict_contracts.rpr` with Reaper-native fixtures in `selfhost/strict_contracts_tests.rpr`; the C17 fixed-width boundary is implemented in `include/reaper/strict_types_v1.h`, `src/strict_types_v1.c` and `tests/test_strict_types_v1.c`. Stage 7 is in progress: the C17 translation unit and standalone regression executable both compiled in the Native C workflow; the first test invocation was blocked by malformed workflow YAML, which has been corrected. A fresh PR run is needed to establish the CTest result. Stages 8–10 require later adapter/context work. No network send, persistent write, host action or background task is enabled by this change.

## Verification record

- Source inspection: complete for touched functions, CMake ownership and PR diff.
- Repository structure workflow: PASS.
- Russian semantic/pragmatic analysis: added as a 61,698-character research note, exceeding the requested 50,000-character scale.
- Native C workflow: the new C translation unit and standalone test executable both compiled and linked. The first focused step failed after compilation because the generated shell command had a malformed quote; the workflow YAML was rewritten and the fresh PR run is pending.
- Native C build: CMake configure PASS. The new `src/linguistic_pragmatics.c` translation unit compiled in the full build, but the build stopped on errors in unchanged `src/ir.c`, `src/lower.c`, `src/lexer.c` and `src/harw.c`; CTest was skipped.
- The focused pragmatics test executable was then changed to compile the C source directly rather than depend on `reaper_core`; its fresh execution evidence is pending.
- Strict type workflow: `.github/workflows/strict-type-contracts.yml` was added to run Reaper strict/generic/signature fixtures, typed LoLo/Pomni/Omni gates, and the isolated C17 strict-types CTest target.
- Strict type workflow run for the latest branch head: queued at the time this record was written; no pass is claimed.
- New strict Reaper functions: recursive type equality/unification, effect-subset authorization, typed dispatch-plan construction, deterministic specialization keys, bounded specialization cache, Result/Option payload validation, fixed-width integer bounds, record-field validation and enum discriminator validation.
- New C17 fixed-width functions: `rpr_integer_type_bounds` and `rpr_integer_cast_checked`, with explicit signed/unsigned conversion failures.
- Reaper CI: existing GENREFLOW contract validation failed before application smoke checks.
- Repository quality: failed in repository-wide Taplo formatting checks on unchanged `pyproject.toml` and `kontexa/pyproject.toml`; changed-file lint did not run in that attempt.
- Native C17 compiler evidence: compilation stopped in unchanged lexer/compiler sources.
- Reaper parser/runtime application smoke scenarios: pending.
- Several other ecosystem gates failed independently; they do not establish a defect in the touched files.
- GitHub language inventory endpoint: not exposed by the connected repository fetch action in this run; manifest language selection follows changed source paths and repository ownership policy.

Do not fix or format unrelated baseline files as part of this change. Re-run focused tests and capture the exact result before promoting this foundation slice.
